// The bubble of Rupacitus. Status effect `bubble_prison` of the NA (180ad40e0 to 180ad4d60): it takes the player up inside a
// prop_bubble (CPropBubble, 180ad3a40 to 180ad3fa0), which only a javelin breaks.
//   velocity       speed upwards; it starts at 35 and reaches this one as the time ends
//   max_height     above where the player was
//   limit_height   above the ground
#include "../include/entity169.h"
#include "../include/npc169.h"
#include "../include/linkrope.h"

namespace {
using namespace entity;
using namespace npc;
using rope::Vector;
using server::method;

SERVER(404f6290, void*, __fastcall, (void* effect, void*));                                  // Base of the status effects
SERVER(404f5930, void*, __fastcall, (void* effect, void*, int target));                      // Player that has it (1) or gave it (0)
SERVER(404f6ac0, double, __fastcall, (void* effect, void*, const char* name, float other));  // Number of the row
SERVER(404f6db0, void, __fastcall, (void* target, void*));                                   // Ends the effect
SERVER(404f7310, double, __fastcall, (void* target, void*));                                 // Seconds in all
SERVER(404f7420, double, __fastcall, (void* target, void*));                                 // Seconds left
SERVER(404fd6d0, void*, __fastcall, (void* memory, void*, const char* name, void*(__cdecl* make)()));  // A name of status_effect.txt
SERVER(401d3890, void*, __cdecl, (unsigned bytes));
SERVER(4050b3a0, bool, __cdecl, (void* player));                                             // Can be taken up (of "reverse_gravity")
SERVER(406a5920, void*, __cdecl, (const char* entity, int index));                           // Creates one of the map
SERVER(402fac60, int, __cdecl, (void* entity));                                              // Spawns it
SERVER(4010ceb0, void, __fastcall, (void* entity, void*, const Vector* position));
SERVER(40117b80, void, __fastcall, (void* entity, void*, void* followed, int merge));        // Goes with another one
SERVER(4010e620, void, __fastcall, (void* entity, void*));                                   // No longer
SERVER(4024c3c0, void, __cdecl, (void* one, void* other));                                   // Do not collide
SERVER(40532be0, Vector*, __fastcall, (void* player, void*, Vector* out));                   // Last good place
SERVER(405511d0, void, __fastcall, (void* player, void*, bool on));                          // Does not answer to the keys
SERVER(4010a270, void, __fastcall, (void* entity, void*, const Vector* velocity));
SERVER(4010cb60, void, __fastcall, (void* entity, void*, int type, int collide));
SERVER(40135f40, void, __fastcall, (void* collision, void*, int flags));
SERVER(40115b40, void, __fastcall, (void* entity, void*));                                   // Its collisions changed
SERVER(40537ed0, int, __fastcall, (void* player, void*));                                    // Number of the player in the battle
SERVER(4035faa0, void, __cdecl, (int player, const char* what));                             // Tells the mission something was done
SERVER(403005c0, void*, __fastcall, (void* filter, void*, void* ignored, int group));
SERVER(40027f40, void, __cdecl, (const Vector* from, const Vector* to, unsigned mask, void* filter, void* trace));
SERVER(40300850, void, __cdecl, (void* entity, const Vector* from, const Vector* to, unsigned mask, void* trace));  // With its own box
SERVER(4081e2d0, bool, __fastcall, (void* player, void*));                                   // Playing a reaction to a blow
SERVER(405380a0, void*, __fastcall, (void* player, void*));                                  // State of the actions
SERVER(407ef540, bool, __fastcall, (void* state, void*, const char* action, void* words, bool));
SERVER(408b4870, void*, __cdecl, (unsigned bytes));                                          // KeyValues
SERVER(408b6290, void*, __fastcall, (void* words, void*, const char* name, const char* key, const char* value));
SERVER(408b5fb0, void, __fastcall, (void* words, void*));
SERVER(408bccb0, const char*, __fastcall, (void* text, void*));
SERVER(40756c30, void, __fastcall, (void* entity, void*, const char* sound));                // Stops it
SERVER(402cabd0, void*, __fastcall, (void* damage, void*));
SERVER(400383c0, void*, __fastcall, (void* damage, void*, const void* other));
SERVER(4003d580, void, __fastcall, (void* damage, void*));                                   // Destructor
SERVER(408bcca0, const char*, __fastcall, (void* text, void*));
SERVER(401178b0, void, __fastcall, (void* entity, void*, unsigned flags));
SERVER(40114ff0, bool, __cdecl, (void));
SERVER(40115000, void, __cdecl, (bool allowed));                                             // Files can be loaded now
SERVER(40114940, int, __cdecl, (const char* model, bool));
SERVER(402767b0, void*, __fastcall, (void* self, void*));                                    // CPhysicsPropMultiplayer: constructor
SERVER(40281d50, void, __fastcall, (void* self, void*));                                     // Its spawn
SERVER(402823a0, void, __fastcall, (void* self, void*));                                     // CPhysicsProp: files
SERVER(4027cad0, int, __fastcall, (void* self, void*, void* damage));                        // CPhysicsProp: takes a blow
SERVER(40283950, void, __fastcall, (void* self, void*, void* breaker, void* damage));        // CBreakableProp: breaks
using Methods = void*[6];
SERVER_DATA(40b94394, Methods);        // Methods of the effect "statue"
SERVER_DATA(40acfeb4, void*);          // Virtual table of CPhysicsPropMultiplayer
SERVER_DATA(40e26a8c, void*);          // Prediction systems: what they hold back while a counter is not zero
SERVER_DATA(40f85c68, Vector);         // Zero

constexpr const char *CLASS = "CPropBubble", *NAME = "prop_bubble", *MODEL = "models/monster/rupacitus/bubble/rupacitus_bubble.mdl", *FLOATING = "reverse_gravity_falling",
                     *JAVELIN = "javelin";
constexpr unsigned NOBODY = 0xffffffff, COLLISION = 0x104, SOLID_FLAGS = 0x134, PHYSICS = 0x21c, NOT_SOLID = 4, FALLING_HEIGHT = 0x1b59, HEIGHT_CORRECTION = 0xb8d,
                   SUPER_ARMOR = 0x35a8, REACTION = 0xe98, DAMAGE_SIZE = 0x140, DAMAGE_ACTION = 0x60, DAMAGE_BY = 0x2c, DAMAGE_AMOUNT = 0x30;
constexpr int COLLIDEABLE = 3, ORIGIN = 18, PRECACHE = 27, SET_MODEL = 28, ACTIVATE = 35, IS_PLAYER = 99, TAKES_DAMAGE_CHANGED = 144, SOLID_MASK = 192, BREAKS_SOON = 311,
              BREAK = 312, ON_BREAK = 316;

struct Trace {
    Vector from, to;
    unsigned char plane[20];
    float fraction;
    int contents;
    short flags;
    bool all_solid, starts_solid;
    unsigned char rest[0x48];
};
static_assert(__builtin_offsetof(Trace, fraction) == 0x2c && __builtin_offsetof(Trace, all_solid) == 0x36);

bool same(const char* a, const char* b) {
    for (; *a && *a == *b; ++a, ++b) {}
    return *a == *b;
}
void solid_flags(void* self, int flags) { server_40135f40(static_cast<unsigned char*>(self) + COLLISION, nullptr, flags); }

struct Box {
    Vector low, high;
};
Box box_of(void* collideable) {
    constexpr int LOW = 1, HIGH = 2;
    return {*method<const Vector*(__fastcall*)(void*, void*)>(collideable, LOW)(collideable, nullptr), *method<const Vector*(__fastcall*)(void*, void*)>(collideable, HIGH)(collideable, nullptr)};
}

// --- prop_bubble ---

struct Bubble {
    unsigned char base[0x968];  // CPhysicsPropMultiplayer
    unsigned player;
};
constexpr int SLOTS = 320;
Table<SLOTS> table;

const char* __cdecl class_name() { return CLASS; }

void __fastcall precache(void* self, void*) {  // 180ad3ba0
    const bool allowed = server_40114ff0();
    server_40115000(true);
    server_40114940(MODEL, false);
    server_40115000(allowed);
    server_402823a0(self, nullptr);
}

void __fastcall spawn(void* self, void*) {  // 180ad3a50
    constexpr unsigned TAKES_DAMAGE = 0x9d, EVENTS_ONLY = 0x80000000, RENDER_MODE = 0x1d, SPAWN_FLAGS = 0xb4, OWN_FLAG = 0x800000;
    constexpr char YES = 2, SEE_THROUGH = 4;
    server_40281d50(self, nullptr);
    if (field<char>(self, TAKES_DAMAGE) != YES) {
        method<void(__fastcall*)(void*, void*, void*)>(self, TAKES_DAMAGE_CHANGED)(self, nullptr, &field<char>(self, TAKES_DAMAGE));
        field<char>(self, TAKES_DAMAGE) = YES;
    }
    server_401178b0(self, nullptr, EVENTS_ONLY);
    solid_flags(self, field<unsigned short>(self, SOLID_FLAGS) & ~NOT_SOLID);
    send(self, RENDER_MODE, SEE_THROUGH);
    set_health(self, 1);
    send(self, SPAWN_FLAGS, field<unsigned>(self, SPAWN_FLAGS) | OWN_FLAG);
}

bool __cdecl breaks_soon() { return true; }
unsigned __cdecl solid_mask() { return 0x202420b; }

int __fastcall hurt(void* self, void*, void* damage) {  // 180ad3c00
    alignas(8) unsigned char own[DAMAGE_SIZE];
    server_400383c0(own, nullptr, damage);
    const bool javelin = same(server_408bcca0(static_cast<unsigned char*>(damage) + DAMAGE_ACTION, nullptr), JAVELIN);
    field<float>(own, DAMAGE_AMOUNT) = javelin ? static_cast<float>(hidden(self, HEALTH) + 1) : 0;
    const int result = server_4027cad0(self, nullptr, own);
    server_4003d580(own, nullptr);
    return result;
}

void __fastcall breaks(void* self, void*, void* breaker, void* damage) {  // 180ad3da0
    server_40283950(self, nullptr, breaker, damage);
    void* by = rope::from_handle(field<unsigned>(damage, DAMAGE_BY));
    if (by && method<bool(__fastcall*)(void*, void*)>(by, IS_PLAYER)(by, nullptr)) server_4035faa0(server_40537ed0(by, nullptr), "rupacitus_bubble_pop");
}

void __fastcall on_break(Bubble* self, void*, void*, void*, void*) {  // 180ad3e10: the player goes to a place with room
    void* player = rope::from_handle(self->player);
    if (!player) return;
    server_4010e620(player, nullptr);
    const Box box = box_of(static_cast<unsigned char*>(player) + COLLISION);
    const Vector at = *method<const Vector*(__fastcall*)(void*, void*)>(self, ORIGIN)(self, nullptr), up = {0, 0, box.high.z - box.low.z}, from = at - up, to = at + up;
    Trace trace{};
    server_40300850(player, &from, &to, solid_mask(), &trace);
    if (trace.fraction >= 1 && !trace.all_solid && !trace.starts_solid) return;
    Vector place = trace.to;
    if (trace.all_solid || trace.starts_solid) server_40532be0(player, nullptr, &place);
    method<void(__fastcall*)(void*, void*, const Vector*, const Vector*, const Vector*)>(player, TELEPORT)(player, nullptr, &place, nullptr, nullptr);
}

void* __fastcall create(Factory*, void*, const char* name) {
    auto* self = static_cast<Bubble*>(server_400ffe30(sizeof(Bubble)));
    if (!self) return nullptr;
    server_402767b0(self, nullptr);
    *reinterpret_cast<void**>(self) = table.pointer();
    self->player = NOBODY;
    return finish(self, name);
}
int __fastcall size(Factory*, void*) { return sizeof(Bubble); }
void* const factory_table[] = {reinterpret_cast<void*>(create), reinterpret_cast<void*>(server_40271a10), reinterpret_cast<void*>(size)};
Factory factory = {factory_table};

// --- bubble_prison ---

struct Effect {
    void** methods;
    void* row;  // The effect as the player has it
    unsigned char base[0x90];
    unsigned player, bubble;
    float start, ground;
    Vector turning;
    float velocity, max_height, limit_height;
};
static_assert(__builtin_offsetof(Effect, player) == 0x98);

void* methods[6];

float number(Effect* self, const char* name, float other) { return static_cast<float>(server_404f6ac0(self, nullptr, name, other)); }
void finish(Effect* self) {
    if (self->row) server_404f6db0(self->row, nullptr);
}

unsigned wrap(void* player) {
    auto* bubble = static_cast<Bubble*>(server_406a5920(NAME, -1));
    if (!bubble || *reinterpret_cast<void**>(bubble) != table.pointer()) return NOBODY;
    method<void(__fastcall*)(void*, void*)>(bubble, PRECACHE)(bubble, nullptr);
    method<void(__fastcall*)(void*, void*, const char*)>(bubble, SET_MODEL)(bubble, nullptr, MODEL);
    Vector at = rope::origin(player);
    bool placed = true;
    if (field<bool>(player, FALLING_HEIGHT)) {
        const Box box = box_of(static_cast<unsigned char*>(player) + COLLISION);
        at.z += (box.low.z + box.high.z) * 0.5f;
    } else if (void* collideable = method<void*(__fastcall*)(void*, void*)>(bubble, COLLIDEABLE)(bubble, nullptr)) {
        const Box box = box_of(collideable);
        Vector last;
        at.z = (box.high.z - box.low.z) * 0.5f + server_40532be0(player, nullptr, &last)->z;
    } else {
        placed = false;
    }
    if (placed) server_4010ceb0(bubble, nullptr, &at);
    server_402fac60(bubble);
    method<void(__fastcall*)(void*, void*)>(bubble, ACTIVATE)(bubble, nullptr);
    server_40117b80(player, nullptr, bubble, 1);
    server_4024c3c0(bubble, player);
    bubble->player = rope::handle_of(player);
    return rope::handle_of(bubble);
}

// The beginning and the end receive one word, that nothing here needs.
void __fastcall begin(Effect* self, void*, int) {  // 180ad40e0
    self->velocity = number(self, "velocity", 50);
    self->max_height = number(self, "max_height", 200);
    self->limit_height = number(self, "limit_height", 500);
    void* player = server_404f5930(self, nullptr, 1);
    if (!server_4050b3a0(player)) return finish(self);
    self->player = rope::handle_of(player);
    self->bubble = wrap(player);
    send(player, HEIGHT_CORRECTION, false);
    send(player, SUPER_ARMOR, field<int>(player, SUPER_ARMOR) + 1);
    server_405511d0(player, nullptr, true);
    server_4010a270(player, nullptr, &data_40f85c68);
    solid_flags(player, field<unsigned short>(player, SOLID_FLAGS) | NOT_SOLID);
    server_40115b40(player, nullptr);
    server_4035faa0(server_40537ed0(player, nullptr), "rupacitus_bubble_prison");

    constexpr unsigned MASK = 0x2420b;
    constexpr int GROUP = 5;
    constexpr float DEPTH = 9999;
    const Vector from = rope::origin(player), to = from - Vector{0, 0, DEPTH};
    self->start = from.z;
    void* filter[4];
    server_403005c0(filter, nullptr, player, GROUP);
    Trace trace{};
    server_40027f40(&from, &to, MASK, filter, &trace);
    if (trace.fraction < 1 || trace.all_solid || trace.starts_solid) self->ground = trace.to.z;
}

void float_pose(void* player) {
    constexpr unsigned KEYS_BYTES = 0x28;
    const char* playing = field<int>(player, SEQUENCE) > 0 ? server_400d35f0(player, nullptr, field<int>(player, SEQUENCE)) : nullptr;
    if (!playing || same(playing, FLOATING)) return;
    void* memory = server_408b4870(KEYS_BYTES);
    void* words = memory ? server_408b6290(memory, nullptr, "args", "custom_play_sequence", FLOATING) : nullptr;
    server_407ef540(server_405380a0(player, nullptr), nullptr, "CustomPlaySequence", words, true);
    if (words) server_408b5fb0(words, nullptr);
}

void __fastcall think(Effect* self, void*) {  // 180ad4950
    constexpr int REACTIONS = 0x5d2, SET_VELOCITY = 41;
    constexpr float FIRST_SPEED = 35;
    void *player = rope::from_handle(self->player), *bubble = rope::from_handle(self->bubble);
    if (!player || !bubble || is_dead(player)) return finish(self);
    if (server_4081e2d0(player, nullptr) || field<unsigned>(player, REACTION) - REACTIONS < 3) return;
    float_pose(player);
    if (void* physics = field<void*>(bubble, PHYSICS)) {
        Vector speed = {0, 0, self->velocity};
        if (self->row) {
            const float left = static_cast<float>(server_404f7420(self->row, nullptr) / server_404f7310(self->row, nullptr));
            speed.z += (FIRST_SPEED - self->velocity) * (left < 0 ? 0 : left > 1 ? 1 : left);
        }
        method<void(__fastcall*)(void*, void*, const Vector*, const Vector*)>(physics, SET_VELOCITY)(physics, nullptr, &speed, &self->turning);
    }
    const float height = rope::origin(bubble).z;
    if (height > self->start + self->max_height || height > self->ground + self->limit_height) finish(self);
}

void hold_back(int by) {
    constexpr unsigned NEXT = 4, HELD_BACK = 0x10;
    for (void* one = data_40e26a8c; one; one = field<void*>(one, NEXT)) field<int>(one, HELD_BACK) += by;
}

void __fastcall end(Effect* self, void*, int) {  // 180ad46b0
    if (void* bubble = rope::from_handle(self->bubble)) {
        hold_back(1);
        alignas(8) unsigned char damage[DAMAGE_SIZE];
        server_402cabd0(damage, nullptr);
        method<void(__fastcall*)(void*, void*, void*, void*)>(bubble, BREAK)(bubble, nullptr, bubble, damage);
        server_4003d580(damage, nullptr);
        hold_back(-1);
    }
    void* player = rope::from_handle(self->player);
    if (!player) return;
    constexpr int WALKS = 2;
    constexpr unsigned EFFECT = 0x48, SOUND = 0x174;
    server_405511d0(player, nullptr, false);
    send(player, HEIGHT_CORRECTION, true);
    const int armor = field<int>(player, SUPER_ARMOR) - 1;
    send(player, SUPER_ARMOR, armor < 0 ? 0 : armor);
    server_4010cb60(player, nullptr, WALKS, 0);
    solid_flags(player, field<unsigned short>(player, SOLID_FLAGS) & ~NOT_SOLID);
    server_40115b40(player, nullptr);
    server_407ef540(server_405380a0(player, nullptr), nullptr, "BattleIdle", nullptr, false);
    if (unsigned char* effect = self->row ? field<unsigned char*>(self->row, EFFECT) : nullptr) server_40756c30(player, nullptr, server_408bccb0(effect + SOUND, nullptr));
}

void* __cdecl make() {  // 180ad4d60
    constexpr float TURNING = 50;
    const auto any = [] { return static_cast<float>(any_of(0x8000)) / 32767 * 2 - 1; };
    auto* self = static_cast<Effect*>(server_401d3890(sizeof(Effect)));
    if (!self) return nullptr;
    server_404f6290(self, nullptr);
    self->methods = methods;
    self->player = self->bubble = NOBODY;
    self->start = self->ground = 0;
    self->turning = rope::unit({any(), any(), any()}) * TURNING;
    self->velocity = 50, self->max_height = 200, self->limit_height = 500;
    return self;
}
}  // namespace

SERVER(40a05140, void, __cdecl, (void));
SLOT(40a3a38c, void, __cdecl, (void)) {
    server_40a05140();
    table.copy(&data_40acfeb4);
    table.set(CLASS_NAME, class_name);
    table.set(SPAWN, spawn);
    table.set(PRECACHE, precache);
    table.set(TAKE_DAMAGE, hurt);
    table.set(SOLID_MASK, solid_mask);
    table.set(BREAKS_SOON, breaks_soon);
    table.set(BREAK, breaks);
    table.set(ON_BREAK, on_break);
    add_factory(&factory, NAME);
}

// Entry of the global constructors after the one that registers "statue".
SERVER(40a088a0, void, __cdecl, (void));
SLOT(40a3a9d4, void, __cdecl, (void)) {
    constexpr int BEGIN = 1, THINK = 2, END = 3;
    server_40a088a0();
    for (int i = 0; i < 6; ++i) methods[i] = data_40b94394[i];
    methods[BEGIN] = reinterpret_cast<void*>(begin), methods[THINK] = reinterpret_cast<void*>(think), methods[END] = reinterpret_cast<void*>(end);
    static unsigned char memory[4];
    server_404fd6d0(memory, nullptr, "bubble_prison", make);
}
