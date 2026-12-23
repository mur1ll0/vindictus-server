// CNPC_Morbus of the NA server (180946410 to 180947aa0) and the capture of the giant, the "pestis" (180945910 to 180948180).
#include "../../client-native/include/anim_events.h"
#include "../include/blast.h"
#include "../include/morbus.h"
#include "../include/strong_guard.h"

namespace {
using namespace entity;
using namespace npc;
using morbus::Capture;
using morbus::Morbus;
using blast::DAMAGE_SIZE;
using blast::server_4003d580;

SERVER(403a4440, void, __fastcall, (void* self, void*, void* damage, void* target)); // 70: its blow lands
SERVER(40842200, void, __fastcall, (void* self, void*, void* model));                // 293: another sequence begins
SERVER(403deb40, int, __fastcall, (void* self, void*, void* damage));                // 347: takes damage
SERVER(403a57d0, void*, __fastcall, (void* self, void*, const char* name));          // 759: its behaviour
SERVER(403a43f0, void, __fastcall, (void* self, void*, int sequence));               // The sequence of the special activity
SERVER(403b32f0, void, __fastcall, (void* self, void*, bool on));                    // It cannot die
SERVER(40025810, const Vector*, __fastcall, (void* self, void*));                    // Where its enemy was seen
SERVER(40081160, void, __fastcall, (void* motor, void*, const Vector* to, float));   // Turns to it
SERVER(40088d00, void, __fastcall, (void* navigator, void*, int activity));          // Movement activity
SERVER(400d3430, int, __fastcall, (void* self, void*, const char* sequence));
SERVER(4065d8b0, void*, __fastcall, (void* self, void*, void* owner, bool, bool));   // SnatchControllerNPC: constructor
SERVER(4065c420, void, __fastcall, (void* self, void*, const char* attack));         // An attack that holds
SERVER(4065c440, bool, __fastcall, (void* self, void*, const char* attack));
SERVER(4065dae0, bool, __fastcall, (void* self, void*, void* player, const char* sequence, const char* attachment));
SERVER(4065d740, bool, __fastcall, (void* self, void*, void* player, bool last));
SERVER(4065c310, void, __fastcall, (void* self, void*));                             // Thinks
SERVER_DATA(40bd92ac, void*);                                                        // Its virtual table
SERVER(401d3890, void*, __cdecl, (unsigned bytes));
SERVER(402cacc0, void*, __fastcall, (void* damage, void*, void* by, void* from, float amount, int type, const char* attack, int));
SERVER(400383c0, void*, __fastcall, (void* damage, void*, const void* like));        // Copy
SERVER(402ca0b0, void, __fastcall, (void* damage, void*, void* player));             // Its amount, by the attack
SERVER(4010ff30, void, __fastcall, (void* entity, void*, void* damage));             // Applies it
SERVER(408bcca0, const char*, __fastcall, (void* text, void*));
SERVER(40994755, int, __cdecl, (const char* a, const char* b));                      // Without case
SERVER(408ef790, void, __cdecl, (const Vector* angles, Vector* forward));
SERVER_DATA(40d6ee78, void*);                                                        // Traces of the engine
SERVER(4010ceb0, void, __fastcall, (void* entity, void*, const Vector* position));
SERVER(4010d210, void, __fastcall, (void* entity, void*, const Vector* angles));     // From its parent
SERVER(407214a0, void, __fastcall, (void* player, void*, const Vector* angles));     // Where the player looks
SERVER(405511d0, void, __fastcall, (void* player, void*, bool on));                  // The keys only count for the capture
SERVER(405380a0, void*, __fastcall, (void* player, void*));                          // State of the actions
SERVER(400f2b90, void, __fastcall, (void* player, void*, void* weapon));             // Puts this weapon, or the one in hand, away
SERVER(407e3cf0, void, __fastcall, (void* state, void*, void* keys, void* damage, bool strong));
SERVER(407ef540, bool, __fastcall, (void* state, void*, const char* action, void* keys, bool));
SERVER(408b4870, void*, __cdecl, (unsigned bytes));                                  // KeyValues
SERVER(408b4990, void*, __fastcall, (void* keys, void*, const char* name));
SERVER(408b5930, void, __fastcall, (void* keys, void*, const char* name, const char* value));
SERVER(408b5aa0, void, __fastcall, (void* keys, void*, const char* name, float value));
SERVER(408b5fb0, void, __fastcall, (void* keys, void*));                             // Frees it
SERVER(40467590, void, __cdecl, (void* player, const char* entity, const char* what)); // Tells the story of the map
SERVER(408b88c0, int, __cdecl, (char* out, int size, const char* format, ...));
SERVER(408bc430, void*, __fastcall, (void* self, void*, const char* name, void* run, const char* help, int flags, void* complete));

constexpr const char *CLASS = "CNPC_Morbus", *BEGIN = "morbus_pestis_attack_snatch_begin", *DURING = "morbus_pestis_attack_snatch_during",
                     *FAIL = "morbus_pestis_attack_snatch_fail", *SUCCESS = "morbus_pestis_attack_snatch_success", *STORY = "npc_idiot";
constexpr int KIND = 58, MORBUS = 0x6c, DEAL_DAMAGE = 70, NEW_SEQUENCE = 293, HARMED = 347, BEHAVIOUR = 759, PLAY_SEQUENCE = 770, ALL_SET = 449, ADD_STATUS = 224,
              PLACE = 18, ANGLES = 19, ENEMY = 114, INDEX = 20, SNATCH_SLOTS = 26, SNATCH_TAKE = 2, SNATCH_THINK = 5, SNATCH_CAPTURED = 16, SNATCH_END = 17, SNATCH_LET_GO = 21;
constexpr int SPECIAL = 0x461, WALKS = 0xb, KEYS = 10;
constexpr unsigned VARIATION = 0x1764, FACING_STOPS = 0x5c, MEMORY = 0xe7c, EDICT = 0x178, COLLISION = 0x104, HELD = 0x14, OWNER = 4, FORCE = 4, AT = 0x10, ATTACKER = 0x2c, AMOUNT = 0x30,
                   TYPE = 0x3c, MOST = 0x4c, ATTACK = 0x60, OWN_PLACE = 0x82, HOOKED = 0x8000000, NOBODY = 0xffffffff, GROUND = 0x200400b;
constexpr float LASTS = 3.0f, EACH = 1.0f, FAR = 450.0f, FRONT = 100.0f, HIGH = 30.0f, LOW = 100.0f, NEAR_KICK = 500.0f;

int prop_attack;
constexpr Number EVENTS[] = {{"AE_PESTIS_PROP_ATTACK", &prop_attack}};

Mind mind(CLASS);
Table<SLOTS> table;
Table<SNATCH_SLOTS> capture_table;
struct Command { unsigned char raw[0x40]; } command;
int keys;  // How many times whoever is held pressed the key

bool is(void* self, const char* variation) { return !server_40994755(&field<char>(self, VARIATION), variation); }
bool is_giant(void* self) { return is(self, "pestis") || is(self, "pestis_tower"); }
bool same(const char* a, const char* b) {
    while (*a && *a == *b) ++a, ++b;
    return *a == *b;
}
bool has(const char* text, const char* part) {
    for (; *text; ++text) {
        const char *a = text, *b = part;
        while (*b && *a == *b) ++a, ++b;
        if (!*b) return true;
    }
    return false;
}
const char* attack_of(void* damage) { return server_408bcca0(static_cast<unsigned char*>(damage) + ATTACK, nullptr); }
bool kills(void* damage, void* who) { return static_cast<float>(hidden(who, HEALTH)) - field<float>(damage, AMOUNT) <= 0; }
Capture* capture_of(void* self) {
    void* capture = field<void*>(self, SNATCH);
    return capture && *static_cast<void**>(capture) == capture_table.pointer() ? static_cast<Capture*>(capture) : nullptr;
}

const char* __cdecl class_name() { return CLASS; }
int __cdecl kind() { return MORBUS; }

// --- The capture ---

void* held_by(Capture* self) { return self->player == NOBODY ? nullptr : rope::from_handle(self->player); }

void end_minigame(void* player) {
    rope::command(player, "cc_pestis_disable_input_finish");
    rope::command(player, "cc_pestis_minigame_ui 0");
}

bool __fastcall captured(Capture* self, void*, void* player, const char* sequence, const char* attachment) {
    if (!server_4065dae0(self, nullptr, player, sequence, attachment)) return false;
    self->player = NOBODY;
    if (player) {
        self->player = rope::handle_of(player);
        rope::command(player, "cc_pestis_disable_input_start");
        rope::command(player, "cc_pestis_minigame_ui 1");
        if (rope::is_player(player)) server_405511d0(player, nullptr, true);
    }
    self->freed = false;
    self->hurts = true;
    self->since = self->last_hurt = now();
    return true;
}

void __fastcall capture_thinks(Capture* self, void*) {
    server_4065c310(self, nullptr);
    if (field<int>(self, HELD) < 1 || now() - self->since > LASTS) return;
    if (keys >= KEYS) self->freed = true;
    if (!self->hurts || self->freed || now() - self->last_hurt < EACH) return;
    self->last_hurt += EACH;
    void* player = held_by(self);
    if (!player) return;
    void* owner = rope::from_handle(field<unsigned>(self, OWNER));
    alignas(8) unsigned char damage[DAMAGE_SIZE];
    server_402cacc0(damage, nullptr, owner, owner, 0.0f, 0, DURING, 0);
    server_402ca0b0(damage, nullptr, player);
    if (kills(damage, player)) {
        self->hurts = false;
        set_health(player, 1);
        rope::command(player, "cc_pestis_disable_input_finish");
        self->freed = false;
        keys = 0;
    } else {
        field<Vector>(damage, AT) = rope::origin(player);
        field<bool>(damage, OWN_PLACE) = true;
        server_4010ff30(player, nullptr, damage);
    }
    server_4003d580(damage, nullptr);
}

// What is between two places for a box, or for a point if the box finds nothing (180947e40). Only the map counts.
struct Trace {
    Vector start, end;
    unsigned char plane[20];
    float fraction;
    int contents;
    unsigned short flags;
    bool all_solid, start_solid;
    unsigned char rest[64];
};
struct Ray {
    Vector start, delta, to_start, extents;
    bool is_point, moves;
};
static_assert(sizeof(Ray) == 52);

bool __fastcall no_entity(void*, void*, void*, int) { return false; }
int __cdecl everything() { return 0; }
void* const filter_table[] = {reinterpret_cast<void*>(no_entity), reinterpret_cast<void*>(everything)};

bool found_nothing(const Trace& t) { return t.start_solid || (t.fraction >= 1.0f && !t.all_solid); }

void trace_box(const Vector& from, const Vector& to, const Vector& least, const Vector& most, Trace* trace) {
    constexpr int TRACE_RAY = 4;
    void* const* filter = filter_table;
    const auto run = [&](const Ray& ray) {
        ask(data_40d6ee78, TRACE_RAY, &ray, GROUND, static_cast<void*>(&filter), trace);
    };
    const Vector middle = (least + most) * 0.5f, delta = to - from;
    run({from + middle, delta, middle * -1.0f, (most - least) * 0.5f, false, true});
    if (found_nothing(*trace)) run({from, delta, {}, {}, true, true});
}

// On the ground in front of it, or where it stands if there is none; the back to it.
void put_down(void* owner, void* player) {
    constexpr int LEAST = 1, MOST_OF_BOX = 2;
    void* collision = static_cast<unsigned char*>(player) + COLLISION;
    Vector forward;
    server_408ef790(ask<const Vector*>(owner, ANGLES), &forward);
    const Vector base = rope::origin(owner), front = base + forward * FRONT, from = front + Vector{0, 0, HIGH}, to = front - Vector{0, 0, LOW};
    Trace trace = {};
    trace_box(from, to, *ask<const Vector*>(collision, LEAST), *ask<const Vector*>(collision, MOST_OF_BOX), &trace);
    Vector place = found_nothing(trace) ? base : trace.end;
    const Vector away = place - base;
    place.z += 10.0f;
    server_4010ceb0(player, nullptr, &place);
    const Vector angles = {0, away.x || away.y ? server_402ff430(&away) : 0, 0};
    server_4010d210(player, nullptr, &angles);
    server_407214a0(player, nullptr, &angles);
}

void throw_down(void* owner, void* player) {
    put_down(owner, player);
    void* state = server_405380a0(player, nullptr);
    if (!state) return;
    server_400f2b90(player, nullptr, nullptr);
    alignas(8) unsigned char damage[DAMAGE_SIZE];
    server_402cacc0(damage, nullptr, owner, owner, 0.0f, 0, SUCCESS, 0);
    server_402ca0b0(damage, nullptr, player);
    constexpr unsigned KEYS_BYTES = 0x28;
    if (void* memory = server_408b4870(KEYS_BYTES)) {
        void* words = server_408b4990(memory, nullptr, "Args");
        server_408b5930(words, nullptr, "damage_type", "DamageStrong");
        server_408b5930(words, nullptr, "damage_direction", "DamageBack");
        server_407e3cf0(state, nullptr, words, damage, true);
        server_408b5aa0(words, nullptr, "OnTakeDamage", field<float>(damage, AMOUNT));
        server_407ef540(state, nullptr, "DamageDownBegin", words, false);
        field<bool>(damage, OWN_PLACE) = true;
        server_4010ff30(player, nullptr, damage);
        server_408b5fb0(words, nullptr);
    }
    server_4003d580(damage, nullptr);
}

bool __fastcall let_go(Capture* self, void*, void* player, bool) {
    if (!player || !server_4065d740(self, nullptr, player, false)) return false;
    void* owner = rope::from_handle(field<unsigned>(self, OWNER));
    if (held_by(self)) {
        end_minigame(player);
        if (rope::is_player(player)) {
            server_405511d0(player, nullptr, false);
            if (!is_dead(player) && owner && !is_dead(owner)) {
                if (self->freed) {
                    ask(player, ADD_STATUS, "status_weakness", 2, owner, 0, 0);
                    server_40467590(player, STORY, "pestis_snatch_fail");
                } else {
                    throw_down(owner, player);
                    server_40467590(player, STORY, "pestis_snatch_success");
                }
            }
        }
    }
    rope::command(player, "cc_camera_to_entity_attachment_off;");
    if (self->owner_dies && owner) server_403b32f0(owner, nullptr, false);
    self->player = NOBODY;
    return true;
}

void __cdecl key_pressed() { ++keys; }

// --- The monster ---

void __fastcall spawn(Morbus* self, void*) {
    server_403e1db0(self, nullptr);
    ask(self, ALL_SET);
    if (!is_giant(self)) return;
    if (auto* capture = static_cast<Capture*>(server_401d3890(sizeof(Capture)))) {
        server_4065d8b0(capture, nullptr, self, true, false);
        *reinterpret_cast<void**>(capture) = capture_table.pointer();
        capture->player = NOBODY;
        capture->freed = capture->owner_dies = false;
        capture->hurts = true;
        capture->since = capture->last_hurt = 0;
        const char* const ATTACKS[] = {BEGIN, DURING, FAIL, SUCCESS};
        for (const char* attack : ATTACKS) server_4065c420(capture, nullptr, attack);
        field<void*>(self, SNATCH) = capture;
    }
    self->during = server_400d3430(self, nullptr, DURING);
    self->fail = server_400d3430(self, nullptr, FAIL);
    self->success = server_400d3430(self, nullptr, SUCCESS);
    self->melee = server_400d3430(self, nullptr, "morbus_pestis_attack_prop_melee");
    self->range = server_400d3430(self, nullptr, "morbus_pestis_attack_prop_range");
}

void __fastcall deal_damage(Morbus* self, void*, void* damage, void* target) {
    server_403a4440(self, nullptr, damage, target);
    Capture* capture = capture_of(self);
    if (!capture || !target || !rope::is_player(target)) return;
    const char* attack = attack_of(damage);
    if (!attack || !same(attack, BEGIN) || !server_4065c440(capture, nullptr, attack)) return;
    if (is_dead(target) || kills(damage, target) || !ask<bool>(capture, SNATCH_TAKE, target, "ValveBiped.Bip01", "snatch")) return;
    char text[96];
    server_408b88c0(text, sizeof(text), "cc_camera_to_entity_attachment_on %d Attachment_CAM Attachment_CAM_TARGET;",
                    ask<int>(data_40d6ee50, INDEX, field<void*>(self, EDICT)));
    rope::command(target, text);
    complete_task(self);
}

void __fastcall new_sequence(Morbus* self, void*, void* model) {  // The blow with the pillar, of who is far, is another
    server_40842200(self, nullptr, model);
    if (self->melee == -1 || field<int>(self, SEQUENCE) != self->melee) return;
    void* enemy = ask<void*>(self, ENEMY);
    if (enemy && rope::length(rope::origin(self) - rope::origin(enemy)) >= FAR) ask(self, PLAY_SEQUENCE, self->range, 1);
}

// A small one that is kicked flies away and breaks, and who is near gets its protection.
int kicked(Morbus* self, void* player, void* damage) {
    for (int i = 1; i <= most_players(); ++i) {
        void* near_one = player_at(i);
        if (near_one && !is_dead(near_one) && rope::length(rope::origin(self) - rope::origin(near_one)) <= NEAR_KICK)
            ask(near_one, ADD_STATUS, "status_tabes_def", 1, static_cast<void*>(self), 0, 0);
    }
    alignas(8) unsigned char blow[DAMAGE_SIZE];
    server_400383c0(blow, nullptr, damage);
    server_408ef790(ask<const Vector*>(player, ANGLES), &field<Vector>(blow, FORCE));
    field<float>(blow, AMOUNT) = static_cast<float>(hidden(self, HEALTH));
    field<float>(blow, MOST) = 6.5f;
    const int taken = server_403deb40(self, nullptr, blow);
    server_4003d580(blow, nullptr);
    return taken;
}

int __fastcall harmed(Morbus* self, void*, void* damage) {
    if (is(self, "mini")) {
        void* by = rope::from_handle(field<unsigned>(damage, ATTACKER));
        const char* attack = attack_of(damage);
        if (by && attack && rope::is_player(by) && has(attack, "_kick_0")) return kicked(self, by, damage);
    }
    Capture* capture = capture_of(self);
    if (capture && field<int>(capture, HELD) > 0 && kills(damage, self) && field<unsigned>(damage, TYPE) & HOOKED) {
        server_403b32f0(self, nullptr, true);
        capture->owner_dies = true;
    }
    return server_403deb40(self, nullptr, damage);
}

void __fastcall start_task(Morbus* self, void*, const int* task) {
    if (*task != morbus::WALK_PATH || !is(self, "mini")) return server_403cc780(self, nullptr, task);
    server_40088d00(field<void*>(self, NAVIGATOR), nullptr, WALKS);
    field<unsigned>(self, MEMORY) &= ~2u;
    complete_task(self);
}

void __fastcall run_task(Morbus* self, void*, const int* task) {
    Capture* capture = capture_of(self);
    if (*task != morbus::SNATCH_SUCCESS || !capture) return server_403d43c0(self, nullptr, task);
    void* motor = field<void*>(self, MOTOR);
    if (!field<char>(motor, FACING_STOPS)) {
        const Vector to = *server_40025810(self, nullptr);
        server_40081160(motor, nullptr, &to, -1.0f);
    }
    if (ask<bool>(self, IS_ACTIVITY_FINISHED)) {
        if (now() - capture->since < LASTS) {
            field<int>(self, ACTIVITY) = 0;  // Once more
        } else if (field<int>(self, SEQUENCE) == self->during) {
            if (void* player = held_by(capture)) {
                end_minigame(player);
                rope::command(player, "cc_camera_to_entity_attachment_off;");
            }
            server_403a43f0(self, nullptr, capture->freed ? self->fail : self->success);
            server_40029f70(self, nullptr, SPECIAL);
        } else {
            ask(capture, SNATCH_END);
            keys = 0;
            complete_task(self);
        }
    }
    ask(self, AUTO_MOVEMENT, 0, 0);
}

void* __fastcall behaviour(Morbus* self, void*, const char* name) {
    return is(self, "strong") || is(self, "strong_ice") ? strong_guard::create(name) : server_403a57d0(self, nullptr, name);
}

void* __fastcall create(Factory*, void*, const char* name) {
    auto* self = static_cast<Morbus*>(server_400ffe30(sizeof(Morbus)));
    if (!self) return nullptr;
    server_40489760(self, nullptr);
    *reinterpret_cast<void**>(self) = table.pointer();
    mind.learn(EVENTS);
    self->during = self->fail = self->success = self->melee = self->range = -1;
    return finish(self, name);
}
int __fastcall size(Factory*, void*) { return sizeof(Morbus); }

void* const factory_table[] = {reinterpret_cast<void*>(create), reinterpret_cast<void*>(server_40271a10), reinterpret_cast<void*>(size)};
Factory factory = {factory_table};
}  // namespace

SERVER(40a04f90, void, __cdecl, (void));
SLOT(40a3a358, void, __cdecl, (void)) {
    server_40a04f90();
    table.copy(&data_40b63e7c);
    table.set(CLASS_NAME, class_name);
    table.set(SPAWN, spawn);
    table.set(KIND, kind);
    table.set(DEAL_DAMAGE, deal_damage);
    table.set(NEW_SEQUENCE, new_sequence);
    table.set(HARMED, harmed);
    table.set(START_TASK, start_task);
    table.set(RUN_TASK, run_task);
    table.set(BEHAVIOUR, behaviour);
    MindSlots<mind>::put(table);
    take_factory(&factory, "npc_morbus");

    capture_table.copy(&data_40bd92ac);
    capture_table.set(SNATCH_THINK, capture_thinks);
    capture_table.set(SNATCH_CAPTURED, captured);
    capture_table.set(SNATCH_LET_GO, let_go);
    server_408bc430(&command, nullptr, "pestis_key_input", reinterpret_cast<void*>(key_pressed), "", 0, nullptr);
}
