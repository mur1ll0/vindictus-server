// The rubble that falls from the sky over the players of the Eochaid (CEochaidEnvArrow of the NA, a kind of siege arrow) and
// the two commands with which the map gives the launchers (env_ballista) to the managers that he switches on and off.
#include "../include/sky_arrow.h"
#include "../include/blast.h"
#include "../include/entity169.h"
#include "../include/eochaid.h"

namespace {
using namespace npc;
using rope::Vector;

SERVER(405b3030, void*, __fastcall, (void* self, void*));                                          // CSiegeArrow: constructor
SERVER(405b30b0, void, __fastcall, (void* self, void*));                                           // In every frame
SERVER(405b31a0, void, __fastcall, (void* self, void*));                                           // Spawn
SERVER(4010ceb0, void, __fastcall, (void* entity, void*, const Vector* position));
SERVER(4010cfe0, void, __fastcall, (void* entity, void*, const Vector* angles));
SERVER(40118100, void*, __fastcall, (void* entity, void*, void* think, float, const char*));
SERVER(401181b0, void, __fastcall, (void* entity, void*, float when, const char*));
SERVER(4010d500, void, __fastcall, (void* entity, void*));                                         // Fades and goes
SERVER(402f9b60, void, __cdecl, (void* entity));                                                   // Removes it
SERVER(402fde10, void, __cdecl, (const void* trace, int kind, const char*));                       // Mark on what it hits
SERVER(402fbc60, void, __cdecl, (const Vector* at, float force, float speed, float seconds, float radius, int, bool in_the_air));
SERVER(40758f60, void, __fastcall, (void* entity, void*, const char* sound, float, float*));
SERVER(4088cdb0, void*, __cdecl, (const char* attack, void* owner, const Vector* at));             // Attack that grows over the ground
SERVER(4071a700, bool, __cdecl, (int option));
SERVER(40027ec0, void, __cdecl, (const Vector* from, const Vector* to, unsigned mask, void* ignored, int group, void* trace));
SERVER(40993f57, void*, __cdecl, (void* object, int, const void* from, const void* to, int));      // dynamic_cast
SERVER(401523e0, void*, __fastcall, (void* list, void*, void* after, const char* name, void*, void*, void*, void*));
SERVER(408bc430, void*, __fastcall, (void* self, void*, const char* name, void* run, const char* help, int flags, void* complete));
SERVER(40994f61, double, __cdecl, (const char* text));
SERVER(40994755, int, __cdecl, (const char* a, const char* b));                                    // Without case
SERVER(40688ea0, int, __fastcall, (void* list, void*, int at, const unsigned* handle));            // Launchers of a manager
SERVER(40688f00, void, __fastcall, (void* launcher, void*));                                       // Launches
SERVER_DATA(40bae64c, void*);                                                                      // Table of CSiegeArrow
SERVER_DATA(40bae574, void*);                                                                      // The part env_ballista talks to
SERVER_DATA(40cb3740, void*);                                                                      // Entities
SERVER_DATA(40c99c20, unsigned char);                                                              // Types: CBaseEntity
SERVER_DATA(40c9a0e0, unsigned char);                                                              // CBaseCombatCharacter
SERVER_DATA(40e360f8, unsigned char*);                                                             // cc_env_ballista_manager_launch_delay

// Of the arrow
constexpr int SLOTS = 350, MODEL = 7, HIT_BY = 333, FLIES = 335, LANDS = 340, STOPS = 343, LAUNCH_SOUND = 345, LANDING_SOUND = 346, HOW_SOLID = 12, IMMUNE = 238,
              LAUNCH_SLOTS = 4, LAUNCHED = 1, INDEX = 20, ARGUMENT_COUNT = 52, ARGUMENT = 53;
constexpr unsigned LAUNCHABLE = 0x990, COLLISION = 0x104, EDICT = 0x178, SURFACE = 0x42, TRACE_END = 0x0c, SKY = 4, NOT_SOLID = 8;
constexpr int NO_FRIENDS = 8;
constexpr const char *CLASS = "CEochaidEnvArrow", *METEOR = "effects/monster/S3_eochaid/meteo_explosion.efx", *WAVE = "eochaid_wave_ground", *ROCK = "elahan_attack_rock_impact",
                     *MODELS[] = {"models/objects/misc/building_props_dbr_a.mdl", "models/objects/misc/building_props_dbr_b.mdl"};
constexpr blast::Kind FALLING_ROCK = {true, 1, 0x2080};

struct Arrow {
    unsigned char base[0x9c8];
    Vector spin;
};
entity::Table<SLOTS> table;
entity::Table<LAUNCH_SLOTS> launch_table;
bool lies_flat;  // The model just chosen falls lying down

const char** __fastcall model(void*, void*, const char** out) {
    const int which = any_of(2);
    if (!which) lies_flat = true;
    *out = MODELS[which];
    return out;
}

void __fastcall spawn(Arrow* self, void*) {
    server_405b31a0(self, nullptr);
    self->spin = {static_cast<float>(any_of(360)), static_cast<float>(any_of(360)), static_cast<float>(any_of(360))};
    if (lies_flat) self->spin.x = 0.0f, self->spin.z = static_cast<float>(80 + any_of(21));
    lies_flat = false;
    server_4010cfe0(self, nullptr, &self->spin);
}

void __fastcall flies(Arrow* self, void*) {  // An arrow points to where it goes; the rubble does not
    server_405b30b0(self, nullptr);
    server_4010cfe0(self, nullptr, &self->spin);
}

void __fastcall launched(unsigned char* part, void*, void*) { server_401181b0(part - LAUNCHABLE, nullptr, now(), nullptr); }  // No sound nor trail

void* thrower(void* self) {
    void* boss = eochaid::of_this_map();
    return boss ? boss : self;
}

void explode(void* self) { server_400d26d0(self, 1, METEOR, "", ""); }

void hit(Arrow* self, void* other) {  // 180526290
    if (!server_40993f57(other, 0, &data_40c99c20, &data_40c9a0e0, 0)) return;
    const Vector at = rope::origin(self);
    if (!eochaid::is_eochaid(other)) blast::around(thrower(self), &at, 200.0f, ROCK, FALLING_ROCK);
    server_402f9b60(self);
    explode(self);
}

void __fastcall touch(Arrow* self, void*, void* other, const unsigned char* trace) {  // 180526190
    if (ask<int>(static_cast<unsigned char*>(other) + COLLISION, HOW_SOLID) & NOT_SOLID) return;
    if (trace[SURFACE] & SKY || (ask<bool>(other, IMMUNE) && server_4071a700(NO_FRIENDS))) return server_402f9b60(self);
    if (ask<int>(data_40d6ee50, INDEX, field<void*>(other, EDICT))) return hit(self, other);
    ask(self, LANDS, other, trace, true);
}

void wave(void* self) {  // 180528700
    constexpr unsigned SOLID = 0x400b;
    struct {
        Vector from, to;
        unsigned char plane[20];
        float part;
        unsigned char rest[0x60];
    } trace{};
    Vector at = rope::origin(self);
    const Vector high = at + Vector{0, 0, 100}, low = at - Vector{0, 0, 100};
    server_40027ec0(&high, &low, SOLID, self, 0, &trace);
    if (trace.part < 1.0f) at = trace.to;
    server_4088cdb0(WAVE, thrower(self), &at);
}

void __fastcall lands(void* self, void*, void*, const unsigned char* trace, bool on_the_world) {  // 180526400
    if (!on_the_world) return;
    const Vector& at = *reinterpret_cast<const Vector*>(trace + TRACE_END);
    server_402fde10(trace, 0x2002, nullptr);
    server_4010ceb0(self, nullptr, &at);
    ask(self, STOPS);
    wave(self);
    server_40758f60(self, nullptr, ask<const char*>(self, LANDING_SOUND), 0.0f, nullptr);
    explode(self);
    server_40118100(self, nullptr, reinterpret_cast<void*>(server_4010d500), 0.0f, nullptr);
    server_401181b0(self, nullptr, now(), nullptr);
    server_402fbc60(&at, 800.0f, 50.0f, 1.0f, 4000.0f, 0, true);
}

const char* __cdecl class_name() { return CLASS; }
const char* __cdecl no_sound() { return ""; }
const char* __cdecl landing_sound() { return "explosion_lv6"; }

void* __fastcall create(entity::Factory*, void*, const char* name) {
    auto* self = static_cast<Arrow*>(entity::server_400ffe30(sizeof(Arrow)));
    if (!self) return nullptr;
    server_405b3030(self, nullptr);
    *reinterpret_cast<void**>(self) = table.pointer();
    field<void*>(self, LAUNCHABLE) = launch_table.pointer();
    self->spin = {};
    return entity::finish(self, name);
}
int __fastcall size(entity::Factory*, void*) { return sizeof(Arrow); }

void* const factory_table[] = {reinterpret_cast<void*>(create), reinterpret_cast<void*>(entity::server_40271a10), reinterpret_cast<void*>(size)};
entity::Factory factory = {factory_table};

// The managers: each one launches from one of its launchers, now and then. What the NA adds to them stays here.
constexpr unsigned LAUNCHERS = 0x3f0, LAUNCHER_COUNT = 0x3fc, KNOWN = 0x3d8, ACTIVE = 0x3dc, DELAY = 0x3e0, NEXT = 0x3e8, THROWN_BY = 0x468;
constexpr int THINKS = 52, MOST = 32;
struct Manager {
    unsigned handle;
    unsigned last;      // Launcher used when it stops, 0 if there is none
    bool each_once;
    unsigned left;      // Launchers that did not launch yet in the first round, one bit each
} managers[16];
int next_manager;

Manager* known(void* manager, bool add) {
    const unsigned handle = rope::handle_of(manager);
    for (Manager& one : managers)
        if (one.handle == handle) return &one;
    if (!add) return nullptr;
    Manager& one = managers[next_manager++ % 16];
    one = {handle, 0, false, 0};
    return &one;
}

void* named(const char* name, void* after = nullptr) { return server_401523e0(data_40cb3740, nullptr, after, name, nullptr, nullptr, nullptr, nullptr); }
bool is(void* what, const char* kind) { return what && !server_40994755(server::method<const char*(__cdecl*)()>(what, entity::CLASS_NAME)(), kind); }
void* named_as(const char* name, const char* kind) {
    void* found = named(name);
    return is(found, kind) ? found : nullptr;
}
constexpr const char *MANAGER = "CEnvBallistaManager", *LAUNCHER = "CEnvBallista";

void* launcher_at(void* manager, int index) {
    return index >= 0 && index < field<int>(manager, LAUNCHER_COUNT) ? rope::from_handle(field<unsigned*>(manager, LAUNCHERS)[index]) : nullptr;
}

void __fastcall thinks(void* manager, void*) { ask(manager, THINKS); }

const char* word(int index) { return ask<const char*>(data_40d6ee50, ARGUMENT, index); }

// cc_env_ballista_manager_regist_in_eochaid <manager> <launchers> [1: all with the name]. The manager stays off.
void __cdecl give_launchers() {
    void* manager = named_as(word(1), MANAGER);
    const bool all = ask<int>(data_40d6ee50, ARGUMENT_COUNT) > 3 && server_40994f61(word(3)) >= 1.0;
    for (void* one = named(word(2)); manager && one; one = all ? named(word(2), one) : nullptr) {
        if (!is(one, LAUNCHER)) continue;
        const unsigned handle = rope::handle_of(one);
        server_40688ea0(&field<unsigned char>(manager, LAUNCHERS), nullptr, field<int>(manager, LAUNCHER_COUNT), &handle);
        field<int>(manager, KNOWN) = field<int>(manager, LAUNCHER_COUNT);
        field<bool>(manager, ACTIVE) = false;
    }
}

// cc_env_ballista_manager_regist_in_eochaid_end <manager> <launcher>: the one that launches when the manager stops.
void __cdecl give_last_launcher() {
    void* manager = named_as(word(1), MANAGER);
    void* launcher = named_as(word(2), LAUNCHER);
    if (!manager || !launcher) return;
    Manager* one = known(manager, true);
    if (!one->last) one->last = rope::handle_of(launcher);
}

struct Command { unsigned char raw[0x40]; } commands[2];
}  // namespace

void sky::rain(const char* name, bool on, bool each_once) {  // 1805667d0
    void* manager = named_as(name, MANAGER);
    if (!manager) return;
    Manager* one = known(manager, true);
    field<bool>(manager, ACTIVE) = on;
    one->each_once = on && each_once;
    if (!on) {
        server_40118100(manager, nullptr, nullptr, 0.0f, nullptr);
        if (void* last = one->last ? rope::from_handle(one->last) : nullptr) {
            field<unsigned>(last, THROWN_BY) = one->handle;
            server_40688f00(last, nullptr);
        }
        return;
    }
    one->left = 0;
    for (int i = 0; i < field<int>(manager, LAUNCHER_COUNT) && i < MOST; ++i)
        if (launcher_at(manager, i)) one->left |= 1u << i;
    server_40118100(manager, nullptr, reinterpret_cast<void*>(thinks), 0.0f, nullptr);
    server_401181b0(manager, nullptr, now() + field<float>(data_40d6ee48, 0x1c), nullptr);
    const bool forced = field<int>(data_40e360f8, 0x2c) != 0;
    field<float>(manager, NEXT) = now() + (forced ? field<float>(data_40e360f8, 0x28) : field<float>(manager, DELAY));
}

// Which one launches now. In the first round of the Eochaid, one of those left.
REPLACE(40688d00, void*, __fastcall, (void* manager, void*)) {
    Manager* one = known(manager, false);
    if (one && one->each_once) {
        int left = 0;
        for (int i = 0; i < MOST; ++i) left += one->left >> i & 1;
        int chosen = left ? any_of(left) : 0;
        for (int i = 0; left && i < MOST; ++i)
            if (one->left >> i & 1 && !chosen--) {
                one->left &= ~(1u << i);
                return launcher_at(manager, i);
            }
        one->each_once = false;
    }
    const int count = field<int>(manager, KNOWN);
    return count > 0 ? launcher_at(manager, count == 1 ? 0 : any_of(count)) : nullptr;
}

SERVER(40a04f30, void, __cdecl, (void));
SLOT(40a3a34c, void, __cdecl, (void)) {
    server_40a04f30();
    table.copy(&data_40bae64c);
    table.set(entity::CLASS_NAME, class_name);
    table.set(MODEL, model);
    table.set(entity::SPAWN, spawn);
    table.set(HIT_BY, touch);
    table.set(FLIES, flies);
    table.set(LANDS, lands);
    table.set(LAUNCH_SOUND, no_sound);
    table.set(LANDING_SOUND, landing_sound);
    launch_table.copy(&data_40bae574);
    launch_table.set(LAUNCHED, launched);
    entity::add_factory(&factory, "eochaid_env_arrow");
    server_408bc430(&commands[0], nullptr, "cc_env_ballista_manager_regist_in_eochaid", reinterpret_cast<void*>(give_launchers), "", 0, nullptr);
    server_408bc430(&commands[1], nullptr, "cc_env_ballista_manager_regist_in_eochaid_end", reinterpret_cast<void*>(give_last_launcher), "", 0, nullptr);
}
