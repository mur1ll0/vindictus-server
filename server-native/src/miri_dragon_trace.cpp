// Spineslash of the Miri (skill_miri_dragon_mark; NA 1805dbbd0 to 1805dda00). While SET_DRAGON_TRACE_ATTACK is on, the first
// blow that lands leaves a mark on her (status effect dragon_trace, three at most). A guarded blow releases them all: two
// explosions more than the marks, one every 0.1 s, that hurt who is near and give stamina back.
#include "../../client-native/include/anim_events.h"
#include "../include/blast.h"

namespace {
using namespace npc;

SERVER(402caed0, void*, __fastcall, (void* damage, void*, void* by, void* from, const Vector* force, const Vector* at, float amount, int type,
                                     float push, float other, int, const char* attack, int));
SERVER(40532a00, int, __fastcall, (void* player, void*, const char* skill));                                 // Rank, 0 without it
SERVER(404fdf40, int, __fastcall, (void* effects, void*, int at));                                           // Level of a status effect
SERVER(400eda60, int, __fastcall, (void* player, void*));                                                    // Stamina
SERVER(4073e210, void*, __cdecl, (void** made, const char* effect, void* on, bool everybody));               // On the player
SERVER(4073da50, void*, __cdecl, (void** made, const char* effect, void* on, const Vector* at, const Vector* angles, bool everybody));
SERVER(40739dd0, void, __fastcall, (void* effect, void*));                                                   // Lets it go
SERVER(40758f60, void, __fastcall, (void* entity, void*, const char* sound, float, float*));
SERVER(408ef790, void, __cdecl, (const Vector* angles, Vector* forward));
SERVER(408ef820, void, __cdecl, (const Vector* angles, Vector* forward, Vector* right, Vector* up));
SERVER(408f0fc0, void, __cdecl, (const Vector* axis, float angle, float* quaternion));
SERVER(408f5220, void, __cdecl, (const float* quaternion, Vector* angles));
SERVER_DATA(40d6ee68, void*);                                                                                // Random numbers

constexpr int MIRI = 11, PLACE = 18, ANGLES = 19, ADD_STATUS = 224, FIND_STATUS = 226, REMOVE_STATUS = 228, SET_STAMINA = 402, MOST_STAMINA = 617, RANDOM = 1;
constexpr unsigned CLASS = 0x1400, EFFECTS = 0x2878, GAUGE_TYPE = 0x3ac8;  // The last one: bit 0, Dragon Knight (patch_class_routing FLAMEBREATH)

constexpr const char *TRACE = "dragon_trace", *SKILL = "skill_miri_dragon_mark", *GUARDED = "resound_stamina", *COMMAND = "SET_DRAGON_TRACE_ATTACK";
constexpr int MOST_MARKS = 3, MORE_EXPLOSIONS = 2, EXPLOSIONS = MOST_MARKS + MORE_EXPLOSIONS;
constexpr float BETWEEN = 0.1f, EARLY = 0.001f, RADIUS = 160.0f;
// DragonTrace.StaminaAdder of the NA's expression_table_miri_common.txt. Her _ex table, the one ExtremeMode reads, does not include it.
constexpr float STAMINA = 30.0f;

struct Explosion {
    bool waiting;
    float when, angle;
    Vector at;
};
struct Miri {
    void* player;
    unsigned handle;  // Each stage makes another player, maybe at the same place
    bool armed;
    Explosion explosions[EXPLOSIONS];
} miris[32];
int next_miri;

bool is_miri(void* player) { return player && field<int>(player, CLASS) == MIRI; }
bool is_knight(void* player) { return (field<int>(player, GAUGE_TYPE) & 1) != 0; }

Miri* known(void* player) {
    for (Miri& m : miris)
        if (m.player == player && m.handle == rope::handle_of(player)) return &m;
    return nullptr;
}
Miri& state_of(void* player) {
    if (Miri* m = known(player)) return *m;
    Miri* free = nullptr;
    for (Miri& m : miris)
        if (m.player == player) free = &m;
    if (!free) {
        free = &miris[next_miri];
        next_miri = (next_miri + 1) % 32;
    }
    free->player = player, free->handle = rope::handle_of(player), free->armed = false;
    for (Explosion& e : free->explosions) e.waiting = false;
    return *free;
}

float random(float least, float most) {
    return static_cast<float>(method<double(__fastcall*)(void*, void*, float, float)>(data_40d6ee68, RANDOM)(data_40d6ee68, nullptr, least, most));
}

int marks_at(void* player) { return ask<int>(player, FIND_STATUS, TRACE, -1); }
int marks_of(void* player, int at) { return server_404fdf40(field<void*>(player, EFFECTS), nullptr, at); }

void let_go(void* effect) {
    if (effect) server_40739dd0(effect, nullptr);
}

// 1805dcca0
void mark(void* player, void* target) {
    Miri* m = known(player);
    if (!m || !m->armed || !target || is_dead(target) || !(ask<bool>(target, IS_NPC) || rope::is_player(target))) return;
    m->armed = false;
    if (server_40532a00(player, nullptr, SKILL) <= 0) return;
    const int at = marks_at(player), before = at < 0 ? 0 : marks_of(player, at);
    if (before < MOST_MARKS) ask<int>(player, ADD_STATUS, TRACE, (before < 0 ? 0 : before) + 1, player, 0, 0);
    void* effect = nullptr;
    server_4073e210(&effect, is_knight(player) ? "effects/player/miri/gain_dragon_trace_knight.efx" : "effects/player/miri/gain_dragon_trace.efx", player, true);
    let_go(effect);
}

// 1805dbbd0: the places are in front of her, on both sides, and the angles go around half a turn, in any order.
void release(void* player) {
    const int at = marks_at(player);
    if (at < 0) return;
    const int marks = marks_of(player, at);
    if (marks < 1) return;
    const int count = marks + MORE_EXPLOSIONS < EXPLOSIONS ? marks + MORE_EXPLOSIONS : EXPLOSIONS;
    const float step = 180.0f / static_cast<float>(count);
    float angles[EXPLOSIONS], angle = random(0.0f, step);
    for (int i = 0; i < count; ++i) angles[i] = angle, angle += random(step - 5.0f, step);
    for (int i = count - 1; i > 0; --i) {
        const int other = any_of(i + 1);
        const float kept = angles[i];
        angles[i] = angles[other], angles[other] = kept;
    }
    Vector forward, right, up;
    server_408ef820(ask<const Vector*>(player, ANGLES), &forward, &right, &up);
    const Vector from = *ask<const Vector*>(player, PLACE);
    Miri& m = state_of(player);
    for (int i = 0; i < count; ++i) {
        const float high = random(-25.0f, 50.0f), aside = random(-60.0f, 60.0f);
        m.explosions[i] = {true, now() + static_cast<float>(i + 1) * BETWEEN, angles[i], from + forward * 20.0f + right * aside + up * high + Vector{0, 0, 50.0f}};
    }
    ask(player, REMOVE_STATUS, at, 1);
}

// 1805dda00
void explode(void* player, const Explosion& e) {
    alignas(8) unsigned char damage[blast::DAMAGE_SIZE], rules[0x40];
    server_402caed0(damage, nullptr, player, player, &blast::data_40f85c68, &e.at, 1.0f, 2, 1.0f, 1.0f, 0, "miri_dragon_trace_attack", 0);
    blast::server_400f61a0(rules, nullptr);
    constexpr bool WHO[] = {false, false, true, true, false, false, false, false, false, false, true, true};
    for (unsigned i = 0; i < sizeof(WHO); ++i) field<bool>(rules, i) = WHO[i];
    field<bool>(rules, 0x28) = false, field<bool>(rules, 0x29) = true;
    int counts[5];
    blast::server_40767820(counts, damage, &e.at, RADIUS, player, rules, nullptr, 0);
    blast::server_4003d580(damage, nullptr);
    blast::server_400f6270(rules, nullptr);

    Vector forward, angles;
    float turned[4];
    server_408ef790(ask<const Vector*>(player, ANGLES), &forward);
    server_408f0fc0(&forward, e.angle, turned);
    server_408f5220(turned, &angles);
    angles.x += 90.0f;  // The function takes it off again
    void* effect = nullptr;
    server_4073da50(&effect, is_knight(player) ? "effects/player/miri/dragon_trace_explosion_knight.efx" : "effects/player/miri/dragon_trace_explosion.efx", player, &e.at, &angles, true);
    let_go(effect);
    server_40758f60(player, nullptr, "Player.miri.resound.attack", 0.0f, nullptr);

    const float most = static_cast<float>(ask<int>(player, MOST_STAMINA)), stamina = static_cast<float>(server_400eda60(player, nullptr)) + STAMINA;
    ask(player, SET_STAMINA, server::whole(stamina < most ? stamina : most));
}

bool same(const char* a, const char* b) {
    while (*a && *a == *b) ++a, ++b;
    return *a == *b;
}
}  // namespace

// CHeroesPlayer virtual 563: an event of the animation. Those of the weapon pass here before it, and she keeps this one (NA 1807391f0,
// 1805dc040).
SERVER(40560e10, int, __fastcall, (void* player, void*, const anim_event::Event* event));
SLOT(40b9af40, int, __fastcall, (void* player, void*, const anim_event::Event* event)) {
    constexpr int CUSTOM_WEAPON_EVENT = 0x39;  // AE_CUSTOM_WEAPON_EVENT (0x3f in the NA)
    if (event && event->id == CUSTOM_WEAPON_EVENT && is_miri(player)) {
        const anim_event::Words words(event->options);
        if (words.count() == 2 && same(words.text(0), COMMAND)) {
            state_of(player).armed = words.integer(1) == 1;
            return 1;
        }
    }
    return server_40560e10(player, nullptr, event);
}

// CHeroesPlayer virtual 70: a blow of the player landed (NA slot 73, 180739580)
ORIGINAL(40560a70, void, __fastcall, (void* player, void*, void* damage, void* target));
REPLACE(40560a70, void, __fastcall, (void* player, void*, void* damage, void* target)) {
    if (is_miri(player)) mark(player, target);
    original_40560a70(player, nullptr, damage, target);
}

// Virtual 293: another animation begins (NA 1805dcf10)
ORIGINAL(405397b0, void, __fastcall, (void* player, void*, int sequence));
REPLACE(405397b0, void, __fastcall, (void* player, void*, int sequence)) {
    original_405397b0(player, nullptr, sequence);
    if (!is_miri(player)) return;
    if (Miri* m = known(player)) m->armed = false;
}

// Virtual 224: adds a status effect. Her guard (patch_class_routing MIRI_GUARD, NA 1807395e0) gives resound_stamina for each blow
// it takes, the marks go right after it (1805dd050), and nothing else gives it.
ORIGINAL(40532f70, int, __fastcall, (void* player, void*, const char* name, int level, void* by, int, int));
REPLACE(40532f70, int, __fastcall, (void* player, void*, const char* name, int level, void* by, int a, int b)) {
    const int at = original_40532f70(player, nullptr, name, level, by, a, b);
    if (is_miri(player) && name && same(name, GUARDED)) release(player);
    return at;
}

// Virtual 460: the think (NA 1805dec30)
ORIGINAL(40554a70, void, __fastcall, (void* player, void*));
REPLACE(40554a70, void, __fastcall, (void* player, void*)) {
    original_40554a70(player, nullptr);
    if (!is_miri(player)) return;
    Miri* m = known(player);
    if (!m) return;
    for (Explosion& e : m->explosions) {
        if (!e.waiting || now() - e.when <= -EARLY) continue;
        e.waiting = false;
        explode(player, e);
    }
}
