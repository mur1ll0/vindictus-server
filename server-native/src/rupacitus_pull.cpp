// Rupacitus sucks the players into his mouth (NA CEntBlackholeForRupacitus, 180c2af50 to 180c30180, and SnatchControllerRupacitus,
// 180c2e0c0): whoever is in front of him walks slower the nearer he is, floats when he gets there and can be swallowed.
#include "../include/rupacitus.h"

namespace {
using namespace entity;
using namespace npc;
using namespace rupacitus;

SERVER(400e8bb0, void*, __fastcall, (void* self, void*));                                    // CBaseAnimating: constructor
SERVER(400e9830, void*, __fastcall, (void* self, void*, int flags));                         // Destructor
SERVER(400e9d10, void, __fastcall, (void* self, void*));                                     // Spawn
SERVER(4010cb60, void, __fastcall, (void* self, void*, int type, int collide));              // Movement type
SERVER(40136190, void, __fastcall, (void* collision, void*, int solid));
SERVER(40135f40, void, __fastcall, (void* collision, void*, int flags));
SERVER(40117a30, void, __fastcall, (void* self, void*, unsigned effects));                   // Adds
SERVER(40118100, void*, __fastcall, (void* self, void*, void* think, float, const char*));
SERVER(401181b0, void, __fastcall, (void* self, void*, float when, const char*));
SERVER(4010ceb0, void, __fastcall, (void* self, void*, const Vector* position));
SERVER(40114ff0, bool, __cdecl, (void));                                                     // Models can be loaded now
SERVER(40115000, void, __cdecl, (bool));
SERVER(40114940, int, __cdecl, (const char* model, bool));
SERVER(402fac60, int, __cdecl, (void* entity));                                              // Spawns it
SERVER(402f9b60, void, __cdecl, (void* entity));                                             // Removes it
SERVER(406a5920, void*, __cdecl, (const char* entity, int index));                           // Creates one of the map
SERVER(400d44a0, int, __fastcall, (void* entity, void*, const char* attachment));
SERVER(400cfce0, bool, __fastcall, (void* entity, void*, int attachment, Vector* position, Vector* angles));
SERVER(408ef790, void, __cdecl, (const Vector* angles, Vector* forward));
SERVER(4010a270, void, __fastcall, (void* entity, void*, const Vector* velocity));
SERVER(40107430, void, __fastcall, (void* entity, void*));                                   // Works its velocity out
SERVER(40116850, void, __fastcall, (void* entity, void*, const Vector* speed));              // Pushes it
SERVER(40230f60, void*, __fastcall, (void* entity, void*));                                  // What it stands on
SERVER(408209f0, bool, __fastcall, (void* player, void*, unsigned flag));                    // Common state of the player
SERVER(40824ea0, void, __fastcall, (void* player, void*, unsigned flag));                    // Adds
SERVER(40824ef0, void, __fastcall, (void* player, void*, unsigned flag));                    // Removes
SERVER(403fd160, void, __cdecl, (void* player));                                             // Out of a hole of the 1.69
SERVER(4054aa80, bool*, __fastcall, (bool* sent, void*, const bool* value));
SERVER(403fd230, bool, __cdecl, (void* conditions));                                         // It is dodging
SERVER(403fdae0, float*, __fastcall, (float* sent, void*, const float* value));
SERVER(405380f0, void*, __fastcall, (void* player, void*));                                  // COND_*
SERVER(405380a0, void*, __fastcall, (void* player, void*));                                  // State of the actions
SERVER(407e3330, void*, __fastcall, (void* state, void*));                                   // Action now
SERVER(407e3240, const char*, __fastcall, (void* action, void*));                            // Its name
SERVER(407ec1d0, bool, __fastcall, (void* state, void*, const char* action));                // Changes it
SERVER(405511d0, void, __fastcall, (void* player, void*, bool on));                          // The player does not answer to the keys
SERVER_DATA(40a665ac, void*);                                                                // Virtual table of CBaseAnimating

// Capture
SERVER(401d3890, void*, __cdecl, (unsigned bytes));
SERVER(4065d8b0, void*, __fastcall, (void* self, void*, void* owner, bool, bool));           // SnatchControllerNPC: constructor
SERVER(4065c420, void, __fastcall, (void* self, void*, const char* action));                 // An action that captures
SERVER(4065d740, bool, __fastcall, (void* self, void*, void* player, bool last));            // Lets one go
SERVER(402c9e10, void, __cdecl, (void));                                                     // Begins and ends a blow
SERVER(402ca380, void, __cdecl, (void));
SERVER(402cac40, void*, __fastcall, (void* damage, void*, void* by, void* from, float amount, int type));
SERVER(402c98b0, void, __fastcall, (void* damage, void*, const char* attack));
SERVER(402ca0b0, void, __fastcall, (void* damage, void*, void* player));                     // Its amount, by the attack
SERVER(40115020, void, __fastcall, (void* target, void*, void* damage, const Vector* way, void* trace));
SERVER(4003d580, void, __fastcall, (void* damage, void*));                                   // Destructor
SERVER_DATA(40bd92ac, void*);                                                                // Virtual table of SnatchControllerNPC

constexpr const char *HOLE = "ent_rupacitus_pulling", *HOLE_CLASS = "CEntBlackholeForRupacitus", *HOLE_MODEL = "models/weapon/_subweapon/bolt_normal.mdl",
                     *MOUTH = "absorb_snatch", *HELD = "TakeSnatchSandStorm", *FLOATS = "TakeSnatchSandStormBreeze", *IDLE = "BattleIdle";
constexpr float WAITS = 0.1f, REACH = 1300.0f, SLOWER = 0.9f, PULL = 55.0f, PULL_STILL = 500.0f, MOUTH_REACH = 200.0f, AWAY = 55.0f, REACH_BESIDE = 800.0f,
                FROM_STILL = 100.0f, HALF_ANGLE = 57.0f, RADIAN = 0.017453292f;
constexpr unsigned OWNER = 0x210, MOVE_TYPE = 0xf4, STATE_FLAGS = 0xb8, OLD_VELOCITY = 0x1000, VELOCITY = 0x250, HAS_PACE = 0x3a31, PACE = 0x3a34, COLLISION = 0x104, SOLID_FLAGS = 0x30, IN_A_HOLE = 2;
constexpr int HOLE_SLOTS = 310, SET_MODEL = 28, SET_OWNER = 21, ACTIVATE = 35, ANGLES = 19, WALKING = 2, UNTOUCHABLE = 387, NOT_SOLID = 4, NO_ORDINARY_EFFECTS = 0x58;
constexpr int SNATCH_SLOTS = 26, SNATCH_ANIMATION = 18, SNATCH_LET_GO = 21, SNATCH_SIZE = 100, DAMAGE_SIZE = 0x140, SWALLOWS = 0x10000000;
constexpr unsigned SNATCH_OWNER = 4, FORCE = 4, OWN_FORCE = 0x82, FLAGS = 0x88;
constexpr unsigned short KILLS_FOR_SURE = 2;  // The chance of not dying ("dead_resist") does not count

struct Hole {
    unsigned char base[0x6dc];
    int state, next;  // 1: pulls; -1: nothing else
    float changes;
    int mouth;        // Attachment of the owner
};
Table<HOLE_SLOTS> table;
Table<SNATCH_SLOTS> capture_table;

Boss* owner_of(void* hole) { return static_cast<Boss*>(rope::from_handle(field<unsigned>(hole, OWNER))); }

// --- The player ---

const char* action_of(void* player) {
    void* state = server_405380a0(player, nullptr);
    void* now_in = state ? server_407e3330(state, nullptr) : nullptr;
    return now_in ? server_407e3240(now_in, nullptr) : nullptr;
}
void act(void* player, const char* action) { server_407ec1d0(server_405380a0(player, nullptr), nullptr, action); }

// The pace of a player in the NA is the product of two: its own (1806be870) and the one of the holes (1806bd020). The 1.69 only
// keeps the product, so the parts of who is in this hole are kept here, and what changes its own pace meanwhile goes through
// the two functions replaced below, which the 1.69 ignores for who is in a hole and the NA does not.
struct Paces { unsigned who; float own, of_hole; };  // who: 0 when free
Paces paces[PLAYERS];

Paces* paces_of(void* player) {
    for (Paces& one : paces)
        if (one.who && rope::from_handle(one.who) == player) return &one;
    return nullptr;
}
Paces* new_paces(void* player) {
    for (Paces& one : paces)
        if (!one.who || !rope::from_handle(one.who)) return one = {rope::handle_of(player), 1.0f, 1.0f}, &one;
    return nullptr;
}
void send(void* player, const Paces& of) {
    const float pace = of.own * of.of_hole;
    server_403fdae0(&field<float>(player, PACE), nullptr, &pace);
}
void has_pace(void* player, bool on) { server_4054aa80(&field<bool>(player, HAS_PACE), nullptr, &on); }

void hold_pace(void* player, float pace) {
    Paces* of = paces_of(player);
    if (!of) {
        const bool own = field<bool>(player, HAS_PACE) && !server_408209f0(player, nullptr, IN_A_HOLE);
        if (!(of = new_paces(player))) return;
        if (own) of->own = field<float>(player, PACE);
    }
    server_40824ea0(player, nullptr, IN_A_HOLE);
    if (!field<bool>(player, HAS_PACE)) {
        has_pace(player, true);
        of->own = 1.0f;
    }
    of->of_hole = pace;
    send(player, *of);
}
void release_pace(void* player) {  // 180c2f900
    Paces* of = paces_of(player);
    if (!of) return server_403fd160(player);
    if (server_408209f0(player, nullptr, IN_A_HOLE)) {
        server_40824ef0(player, nullptr, IN_A_HOLE);
        of->of_hole = 1.0f;
        const float pace = of->own;
        if (field<bool>(player, HAS_PACE) && (pace <= 0 || pace == 1.0f)) {
            has_pace(player, false);
            of->own = 0;
        }
        send(player, *of);
    }
    of->who = 0;
}
Vector velocity_of(void* entity) {
    if (field<unsigned>(entity, STATE_FLAGS) & OLD_VELOCITY) server_40107430(entity, nullptr);
    return field<Vector>(entity, VELOCITY);
}

// 180c2f600: out of the mouth again, if he was already floating.
void drop(Boss* self, void* player) {
    const int place = place_of(self, player);
    if (place == -1 || !same(action_of(player), FLOATS)) return;
    act(player, IDLE);
    let_go(player);
    forget(self, place);
}
// 180c2d1a0
void grab(Boss* self, void* player) {
    const char* action = action_of(player);
    const bool taken = same(action, HELD) || same(action, FLOATS);
    if (place_of(self, player) != -1) {
        if (action && !taken) act(player, FLOATS);
        return;
    }
    if (self->pulled_count == PLAYERS) return;
    server_405511d0(player, nullptr, true);
    rope::command(player, "cl_predict 0");
    if (action && !taken) act(player, HELD);
    self->pulled[self->pulled_count++] = rope::handle_of(player);
}

// --- The hole ---

struct Place { Vector center, forward; };
Place place_of_mouth(Boss* self, const Hole* hole) {
    Place place{};
    Vector unused;
    server_400cfce0(self, nullptr, hole->mouth, &place.center, &unused);
    server_408ef790(ask<const Vector*>(self, ANGLES), &place.forward);
    place.forward = rope::unit(place.forward);
    return place;
}
bool in_front(const Place& place, const Vector& way) { return rope::dot(way, place.forward) >= rope::cosine(HALF_ANGLE * RADIAN); }

// 180c2f9a0. The lines and circles of its programmers are left out: the switch is never turned on (181a30843), and the
// functions that draw them are empty in the 1.69 (4013e570 and 4013e690).
void pull(Hole* hole) {
    Boss* self = owner_of(hole);
    if (!self) return;
    const Place place = place_of_mouth(self, hole);
    for (int i = 1; i < past_players(); ++i) {
        void* player = player_at(i);
        if (!player || is_dead(player)) continue;
        if (ask<bool>(player, UNTOUCHABLE, 2) && !server_403fd230(server_405380f0(player, nullptr))) continue;
        if (field<unsigned char>(player, MOVE_TYPE) != WALKING || !server_40230f60(player, nullptr)) continue;
        const Vector apart = rope::flat(rope::origin(player) - place.center), way = rope::unit(apart);
        const float distance = rope::length(apart);
        const bool front = in_front(place, way);
        if (distance > (front ? REACH : REACH_BESIDE)) {
            release_pace(player);
            drop(self, player);
        } else if (!front) {
            hold_pace(player, SLOWER);
            const Vector push = way * AWAY;
            server_40116850(player, nullptr, &push);
            drop(self, player);
        } else if (distance > MOUTH_REACH) {
            hold_pace(player, SLOWER);
            const Vector before = velocity_of(player), slower = before * SLOWER;
            server_4010a270(player, nullptr, &slower);
            const bool moves = rope::length(velocity_of(player)) >= 1.0f;
            if (!moves) {
                const Vector starts = rope::unit(before) * FROM_STILL;
                server_4010a270(player, nullptr, &starts);
            }
            const Vector push = way * -(moves ? PULL : PULL_STILL);
            server_40116850(player, nullptr, &push);
            drop(self, player);
        } else {
            hold_pace(player, 0.0f);
            const Vector still{};
            server_4010a270(player, nullptr, &still);
            grab(self, player);
        }
    }
}

void release_paces() {  // 180c2aca0
    for (int i = 1; i < past_players(); ++i)
        if (void* player = player_at(i)) release_pace(player);
}

void __fastcall think(Hole* self, void*) {
    constexpr unsigned TICK = 0x1c;
    if (self->state == 1) {
        pull(self);
    } else if (self->next != -1 && self->changes <= now()) {
        self->state = self->next;
        self->next = -1;
    }
    server_401181b0(self, nullptr, now() + field<float>(data_40d6ee48, TICK), nullptr);
}

void __fastcall spawn(Hole* self, void*) {
    const bool allowed = server_40114ff0();
    server_40115000(true);
    server_40114940(HOLE_MODEL, false);
    server_40115000(allowed);
    ask(self, SET_MODEL, HOLE_MODEL);
    server_400e9d10(self, nullptr);
    server_4010cb60(self, nullptr, 0, 0);
    void* collision = self->base + COLLISION;
    server_40136190(collision, nullptr, 0);
    server_40135f40(collision, nullptr, field<unsigned short>(collision, SOLID_FLAGS) | NOT_SOLID);
    server_40117a30(self, nullptr, NO_ORDINARY_EFFECTS);
    self->state = 0;
    self->next = 1;
    self->changes = now() + WAITS;
    if (Boss* owner = owner_of(self)) {
        self->mouth = server_400d44a0(owner, nullptr, MOUTH);
        Vector at = place_of_mouth(owner, self).center;
        at.z = rope::origin(owner).z;
        server_4010ceb0(self, nullptr, &at);
    }
    server_40118100(self, nullptr, reinterpret_cast<void*>(think), 0.0f, nullptr);
    server_401181b0(self, nullptr, now(), nullptr);
}

const char* __cdecl class_name() { return HOLE_CLASS; }
void* __fastcall destroy(Hole* self, void*, int flags) {
    release_paces();
    server_40118100(self, nullptr, nullptr, 0.0f, nullptr);
    server_401181b0(self, nullptr, -1.0f, nullptr);
    return server_400e9830(self, nullptr, flags);
}
void* __fastcall create(Factory*, void*, const char* name) {
    auto* self = static_cast<Hole*>(server_400ffe30(sizeof(Hole)));
    if (!self) return nullptr;
    server_400e8bb0(self, nullptr);
    *reinterpret_cast<void**>(self) = table.pointer();
    self->state = 0;
    self->next = self->mouth = -1;
    self->changes = 0;
    return finish(self, name);
}
int __fastcall size(Factory*, void*) { return sizeof(Hole); }
void* const factory_table[] = {reinterpret_cast<void*>(create), reinterpret_cast<void*>(server_40271a10), reinterpret_cast<void*>(size)};
Factory factory = {factory_table};

// --- Capture ---

const char* __fastcall animation(void*, void*) { return "HangIdle"; }
bool __fastcall let_one_go(void* self, void*, void* player, bool last) {  // 180c2e0c0: spat out, with the harm of the attack
    const bool done = server_4065d740(self, nullptr, player, last);
    if (!player || !rope::is_player(player)) return done;
    void* owner = rope::from_handle(field<unsigned>(self, SNATCH_OWNER));
    alignas(8) unsigned char damage[DAMAGE_SIZE], trace[0x80] = {};
    const Vector down = {0, 0, -100};
    server_402c9e10();
    server_402cac40(damage, nullptr, owner, owner, 1.0f, SWALLOWS);
    field<Vector>(damage, FORCE) = down;
    field<bool>(damage, OWN_FORCE) = true;
    server_402c98b0(damage, nullptr, "rupacitus_attack_absorb_success");
    field<unsigned short>(damage, FLAGS) = KILLS_FOR_SURE;
    server_402ca0b0(damage, nullptr, player);
    field<void*>(trace, 0x4c) = player;  // The one hit
    server_40115020(player, nullptr, damage, &down, trace);
    server_402ca380();
    server_4003d580(damage, nullptr);
    let_go(player);
    return done;
}
}  // namespace

ORIGINAL(405525a0, void, __fastcall, (void* player, void*, float pace));  // CHeroesPlayer: its own pace
REPLACE(405525a0, void, __fastcall, (void* player, void*, float pace)) {
    Paces* of = paces_of(player);
    if (!of) return original_405525a0(player, nullptr, pace);
    of->own = pace;
    send(player, *of);
}
ORIGINAL(40552570, void, __fastcall, (void* player, void*, bool on));     // Whether it has one
REPLACE(40552570, void, __fastcall, (void* player, void*, bool on)) {
    if (paces_of(player)) has_pace(player, on);
    else original_40552570(player, nullptr, on);
}

// The NA also says which keys still work, always the one the client presses by itself when the player tries any other (1 << 38):
// the client of the 1.69 already lets only that one through (381edc20).
void rupacitus::let_go(void* player) {
    server_405511d0(player, nullptr, false);
    rope::command(player, "cl_predict 1");
}
int rupacitus::place_of(const Boss* self, void* player) {
    const unsigned handle = rope::handle_of(player);
    for (int i = 0; i < self->pulled_count; ++i)
        if (self->pulled[i] == handle) return i;
    return -1;
}
void rupacitus::forget(Boss* self, int place) {
    --self->pulled_count;
    for (int i = place; i < self->pulled_count; ++i) self->pulled[i] = self->pulled[i + 1];
}

void rupacitus::open_hole(Boss* self) {
    self->pulled_count = 0;
    if (rope::from_handle(self->hole)) return;
    void* hole = server_406a5920(HOLE, -1);
    if (!hole) return;
    ask(hole, SET_OWNER, static_cast<void*>(self));
    server_402fac60(hole);
    ask(hole, ACTIVATE);
    self->hole = rope::handle_of(hole);
}

void rupacitus::close_hole(Boss* self) {
    release_paces();
    auto* hole = static_cast<Hole*>(rope::from_handle(self->hole));
    self->hole = NOBODY;
    if (!hole) return;
    const Place place = place_of_mouth(self, hole);
    for (int i = self->pulled_count - 1; i >= 0; --i) {
        void* player = rope::from_handle(self->pulled[i]);
        if (!player) continue;
        const Vector apart = rope::flat(rope::origin(player) - place.center);
        if (!in_front(place, rope::unit(apart)) || rope::length(apart) > MOUTH_REACH) drop(self, player);
    }
    hole->state = 2;
    server_402f9b60(hole);
}

void rupacitus::let_everybody_go(Boss* self) {
    for (int i = 0; i < self->pulled_count; ++i) {
        void* player = rope::from_handle(self->pulled[i]);
        if (!player) continue;
        if (same(action_of(player), FLOATS)) act(player, IDLE);
        let_go(player);
    }
    self->pulled_count = 0;
}

void* rupacitus::make_capture(Boss* self) {
    void* capture = server_401d3890(SNATCH_SIZE);
    if (!capture) return nullptr;
    server_4065d8b0(capture, nullptr, self, true, false);
    *static_cast<void**>(capture) = capture_table.pointer();
    server_4065c420(capture, nullptr, "rupacitus_attack_absorb");
    return capture;
}

SERVER(40a05120, void, __cdecl, (void));
SLOT(40a3a388, void, __cdecl, (void)) {
    server_40a05120();
    table.copy(&data_40a665ac);
    table.set(DESTRUCTOR, destroy);
    table.set(CLASS_NAME, class_name);
    table.set(SPAWN, spawn);
    capture_table.copy(&data_40bd92ac);
    capture_table.set(SNATCH_ANIMATION, animation);
    capture_table.set(SNATCH_LET_GO, let_one_go);
    take_factory(&factory, HOLE);
}
