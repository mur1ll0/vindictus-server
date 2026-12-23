// CNPC_DeathFreeze of the NA server (180d551d0 to 180d56380): the ice of the common ones breaks into pieces a second after they
// die, the valiant carries on the shoulder the weapon not in use, and the warrior guards again after each blow.
#include "../include/death_freeze.h"
#include "../../client-native/include/anim_events.h"
#include "../include/strong_guard.h"

namespace {
using namespace entity;
using namespace npc;
using death_freeze::DeathFreeze;

SERVER(403d2de0, void, __fastcall, (void* self, void*));                             // CHeroes_AI_BaseActor: 27, after the spawn
SERVER(403e0680, void, __fastcall, (void* self, void*, void* damage));               // 75: killed
SERVER(403d5550, void, __fastcall, (void* self, void*));                             // 788
SERVER(403a57d0, void*, __fastcall, (void* self, void*, const char* name));          // 759: its behaviour
SERVER(400243a0, void, __fastcall, (void* self, void*, int capabilities));           // Adds
SERVER(404b93f0, void, __fastcall, (void* pieces, void*));                           // Constructor
SERVER(404b9410, void, __fastcall, (void* pieces, void*, void* owner));
SERVER(404b9420, void, __fastcall, (void* pieces, void*));                           // Loads their models
SERVER(404b9be0, void, __fastcall, (void* pieces, void*, bool push, const char* only));
SERVER(401180a0, void, __fastcall, (void* entity, void*, const char* context));
SERVER(40118100, void*, __fastcall, (void* entity, void*, void* think, float when, const char* context));
SERVER(40118320, void, __fastcall, (void* entity, void*, void* owner));
SERVER(40117a30, void, __fastcall, (void* entity, void*, unsigned effects));         // Adds
SERVER(402f9b60, void, __cdecl, (void* entity));                                     // Removes it
SERVER(400d44a0, int, __fastcall, (void* self, void*, const char* attachment));
SERVER(400d00a0, void, __fastcall, (void* self, void*));
SERVER(40114ff0, bool, __cdecl, (void));                                             // Models can be loaded late
SERVER(40115000, void, __cdecl, (bool));
SERVER(40114940, int, __cdecl, (const char* model, bool));
SERVER(406a5920, void*, __cdecl, (const char* entity, int index));                   // Creates one of the map
SERVER(402fac60, int, __cdecl, (void* entity));                                      // Spawns it
SERVER(40103050, int, __fastcall, (void* entity, void*));                            // Its place in the list of the game
SERVER(4010ceb0, void, __fastcall, (void* entity, void*, const Vector* position));
SERVER(4010cfe0, void, __fastcall, (void* entity, void*, const Vector* angles));
SERVER(4010d170, void, __fastcall, (void* entity, void*, const Vector* position));   // From its parent
SERVER(4010d210, void, __fastcall, (void* entity, void*, const Vector* angles));     // From its parent
SERVER(4010cb60, void, __fastcall, (void* entity, void*, int type, int collide));    // Way of moving
SERVER(40135f40, void, __fastcall, (void* collision, void*, int flags));
SERVER(40994755, int, __cdecl, (const char* a, const char* b));                      // Without case

constexpr const char *CLASS = "CNPC_DeathFreeze", *DIE_THINK = "DiePropThink";
constexpr int KIND = 58, DEATH_FREEZE = 0x75, POST_SPAWN = 27, KILLED = 75, JUMP_IS_LEGAL = 595, BEHAVIOUR = 759, DIED = 788, ALL_SET = 449,
              BEFORE_SPAWN = 27, SET_MODEL_INDEX = 8, ACTIVATE = 35, CAN_JUMP = 2, NOT_SOLID = 4;
constexpr unsigned VARIATION = 0x1764, IS_BOSS = 0x1b04, IS_NAMED = 0x1cca, IS_RAID_BOSS = 0x179d, COLLISION = 0x104, SOLID_FLAGS = 0x134, MODEL_NAME = 0x240,
                   NO_DRAW = 0x20, ATTACHED = 0x58, NOBODY = 0xffffffff;
constexpr float BREAKS_AFTER = 1.0f, PIECES_FADE = 1.0f, PUSH = 0.1f, LOWEST = 100.0f, DEEPEST = 500.0f, NEAREST = 200.0f, FARTHEST = 800.0f;
constexpr Vector ZERO = {};

int shoulder_bow, shoulder_sword;
constexpr Number EVENTS[] = {{"AE_DEATHFREEZE_SHOULDER_BOW", &shoulder_bow}, {"AE_DEATHFREEZE_SHOULDER_SWORD", &shoulder_sword}};

Mind mind(CLASS);
Table<SLOTS> table;
bool breaking;  // The pieces now made are of one of these

bool is(void* self, const char* variation) { return !server_40994755(&field<char>(self, VARIATION), variation); }
bool is_common(void* self) { return !field<char>(self, IS_BOSS) && !field<char>(self, IS_NAMED) && !field<char>(self, IS_RAID_BOSS); }

const char* __cdecl class_name() { return CLASS; }
int __cdecl kind() { return DEATH_FREEZE; }

void __fastcall spawn(DeathFreeze* self, void*) {
    server_403e1db0(self, nullptr);
    ask(self, ALL_SET);
    server_400243a0(self, nullptr, CAN_JUMP);
    self->pieces.keeps_body = true;
}

void __fastcall post_spawn(DeathFreeze* self, void*) {
    server_403d2de0(self, nullptr);
    if (!is_common(self)) return;
    server_404b9410(&self->pieces, nullptr, self);
    server_404b9420(&self->pieces, nullptr);
}

// --- The weapon on the shoulder ---

void take_off(DeathFreeze* self) {
    void* weapon = self->shoulder == NOBODY ? nullptr : rope::from_handle(self->shoulder);
    self->shoulder = NOBODY;
    if (weapon) server_402f9b60(weapon);
}

void put_on(DeathFreeze* self, const char* model, const char* attachment) {  // 180d56380
    take_off(self);
    const bool late = server_40114ff0();
    server_40115000(true);
    if (void* weapon = server_406a5920("ent_attach", -1)) {
        unsigned char* collision = static_cast<unsigned char*>(weapon) + COLLISION;
        server_4010ceb0(weapon, nullptr, &ZERO);
        server_4010cfe0(weapon, nullptr, &ZERO);
        const int index = server_40114940(model, false);
        const int at = server_400d44a0(self, nullptr, attachment);
        server_400d00a0(self, nullptr);
        field<const char*>(weapon, MODEL_NAME) = model;
        server_40103050(weapon, nullptr);
        ask(weapon, BEFORE_SPAWN);
        ask(weapon, SET_MODEL_INDEX, index);
        server_402fac60(weapon);
        ask(weapon, ACTIVATE);
        ask(weapon, SET_PARENT, static_cast<void*>(self), at, -1);
        server_4010d170(weapon, nullptr, &ZERO);
        server_4010d210(weapon, nullptr, &ZERO);
        server_40118100(weapon, nullptr, nullptr, 0.0f, nullptr);
        server_4010cb60(weapon, nullptr, 0, 0);
        server_40135f40(collision, nullptr, field<unsigned short>(weapon, SOLID_FLAGS) | NOT_SOLID);
        server_40117a30(weapon, nullptr, ATTACHED);
        server_40118320(weapon, nullptr, self);
        self->shoulder = rope::handle_of(weapon);
    }
    server_40115000(late);
}

void __fastcall on_event(DeathFreeze* self, void*, const anim_event::Event* event) {
    if (is(self, "valiant")) {
        if (event->id == shoulder_bow) return put_on(self, "models/weapon/_monster/bow/bow_deathfreeze_valiant.mdl", "weapon_bow");
        if (event->id == shoulder_sword) return put_on(self, "models/weapon/_monster/sword/sword_deathfreeze_valiant.mdl", "weapon_sword");
    }
    server_403d7a90(self, nullptr, event);
}

// --- Its death ---

void __fastcall break_apart(DeathFreeze* self, void*) {  // 180d55950
    breaking = true;
    server_404b9be0(&self->pieces, nullptr, true, nullptr);
    breaking = false;
    server_40118100(self, nullptr, nullptr, 0.0f, DIE_THINK);
    self->broken = true;
}

void __fastcall killed(DeathFreeze* self, void*, void* damage) {
    server_403e0680(self, nullptr, damage);
    take_off(self);
    if (!is_common(self)) return;
    server_401180a0(self, nullptr, DIE_THINK);
    server_40118100(self, nullptr, reinterpret_cast<void*>(break_apart), now() + BREAKS_AFTER, DIE_THINK);
}

void __fastcall died(DeathFreeze* self, void*) {
    server_403d5550(self, nullptr);
    if (is_common(self) && self->broken) server_40117a30(self, nullptr, NO_DRAW);
}

// --- What it does ---

bool __fastcall jump_is_legal(DeathFreeze*, void*, const Vector* from, const Vector*, const Vector* to) {  // Only down
    const Vector way = *to - *from;
    const float across = rope::length(rope::flat(way));
    return -way.z >= LOWEST && -way.z <= DEEPEST && across >= NEAREST && across <= FARTHEST;
}

void* __fastcall behaviour(DeathFreeze* self, void*, const char* name) {
    return is(self, "warrior") ? strong_guard::create(name) : server_403a57d0(self, nullptr, name);
}

void* __fastcall create(Factory*, void*, const char* name) {
    auto* self = static_cast<DeathFreeze*>(server_400ffe30(sizeof(DeathFreeze)));
    if (!self) return nullptr;
    server_40489760(self, nullptr);
    *reinterpret_cast<void**>(self) = table.pointer();
    mind.learn(EVENTS);
    server_404b93f0(&self->pieces, nullptr);
    self->shoulder = NOBODY;
    self->broken = false;
    return finish(self, name);
}
int __fastcall size(Factory*, void*) { return sizeof(DeathFreeze); }

void* const factory_table[] = {reinterpret_cast<void*>(create), reinterpret_cast<void*>(server_40271a10), reinterpret_cast<void*>(size)};
Factory factory = {factory_table};
}  // namespace

// The NA pushes the pieces with the speed written in break_model and fades them in its time; the 1.69, ten times harder and in the
// time of the dropped weapons.
ORIGINAL(40116850, void, __fastcall, (void* entity, void*, const Vector* impulse));
REPLACE(40116850, void, __fastcall, (void* entity, void*, const Vector* impulse)) {
    if (!breaking) return original_40116850(entity, nullptr, impulse);
    const Vector softer = *impulse * PUSH;
    original_40116850(entity, nullptr, &softer);
}
ORIGINAL(406abb50, void, __fastcall, (void* prop, void*, float seconds));
REPLACE(406abb50, void, __fastcall, (void* prop, void*, float seconds)) { original_406abb50(prop, nullptr, breaking ? PIECES_FADE : seconds); }

SERVER(40a04f80, void, __cdecl, (void));
SLOT(40a3a354, void, __cdecl, (void)) {
    server_40a04f80();
    table.copy(&data_40b63e7c);
    table.set(CLASS_NAME, class_name);
    table.set(SPAWN, spawn);
    table.set(POST_SPAWN, post_spawn);
    table.set(KIND, kind);
    table.set(KILLED, killed);
    table.set(ANIM_EVENT, on_event);
    table.set(JUMP_IS_LEGAL, jump_is_legal);
    table.set(BEHAVIOUR, behaviour);
    table.set(DIED, died);
    MindSlots<mind>::put(table);
    take_factory(&factory, "npc_deathfreeze");
}
