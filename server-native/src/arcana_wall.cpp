// CNPC_SoulAbsorb of the NA server (180816160 to 1808171a0): the wall that npc_arcana raises around the player it absorbs.
// Each key of that player takes a part of its life; so does every `others` of damage by the rest of the players.
#include "../include/arcana.h"

namespace {
using namespace entity;
using namespace npc;
using namespace arcana;

SERVER(406a5920, void*, __cdecl, (const char* name, int index));                  // Creates an entity
SERVER(402fac60, int, __cdecl, (void* entity));                                   // Spawns it
SERVER(40851260, void*, __cdecl, (void));                                         // Rows of npc_variations.txt
SERVER(408522e0, bool, __fastcall, (void* rows, void*, void* entity, const char* name, const char* variation));
SERVER(40027ec0, void, __cdecl, (const Vector* from, const Vector* to, unsigned mask, void* ignored, int group, void* trace));
SERVER(4010ceb0, void, __fastcall, (void* entity, void*, const Vector* position));
SERVER(4010cb60, void, __fastcall, (void* entity, void*, int type, int collide));
SERVER(40114940, int, __cdecl, (const char* model, bool preload));
SERVER(40117a30, void, __fastcall, (void* entity, void*, int effects));
SERVER(40118370, void, __fastcall, (void* entity, void*, int collision_group));
SERVER(400380e0, void, __fastcall, (void* entity, void*, unsigned flag));
SERVER(403a6390, void, __fastcall, (void* self, void*, bool on));
SERVER(400383c0, void*, __fastcall, (void* damage, void*, const void* other));
SERVER(4003d580, void, __fastcall, (void* damage, void*));
SERVER(40843600, bool, __fastcall, (void* self, void*, void* other, int));        // CHeroes_AI_BaseActor virtual 390
SERVER(401523e0, void*, __fastcall, (void* list, void*, void* after, const char* name, void*, void*, void*, void*));
SERVER(40027e20, void*, __fastcall, (ServerClass* self, void*, const char* name, SendTable* table));
SERVER(40143ed0, void, __fastcall, (SendTable* self, void*, void* props, int count, const char* name));
SERVER(40144440, void, __cdecl, (void* prop, const char* name, int offset, void* table, void* proxy));
SERVER(40143c00, void, __cdecl, (void));  // Proxy of "baseclass"
SERVER_DATA(40e064f4, SendTable);         // DT_Heroes_AI_BaseActor
// Scars of Lynn
SERVER(4081ffa0, bool, __cdecl, (void* damage));       // Strong attack
SERVER(4081c950, int, __cdecl, (const char* action));  // The scar it leaves, or -1
SERVER(408bcca0, const char*, __fastcall, (void* text, void*));
SERVER_DATA(40e2de18, unsigned char*);                 // Setting that lets any strong attack leave one
SERVER_DATA(40cb3740, unsigned char*);  // List of entities

constexpr const char* CLASS = "CNPC_SoulAbsorb";
constexpr const char* NAME = "npc_soul_absorb";
constexpr const char* TRIGGER = "trig_shield_clip";  // Of the map: stops the players at the wall
constexpr int ID = 58, MODEL_NAME = 7, PRECACHE = 27, SET_MODEL = 28, ACTIVATE = 35, SET_BLOOD = 110, TOGGLE = 248, DEATH_ACTIVITY = 352, CAN_HIT = 390;
constexpr int CLASS_ID = 0x3c, ABSORB_STARTS = npc::FIRST_CONDITION;
constexpr unsigned GROUND = 0x202420b;

int act_success, act_fail;
constexpr Number ACTIVITIES[] = {{"ACT_END_SUCCESS", &act_success}, {"ACT_END_FAIL", &act_fail}};

Table<SLOTS> table;
NetworkClass network;

// All it has of its own are these two names; for the rest it has the mind of CHeroes_AI_BaseActor.
void learn() {
    static int map = -1;
    if (map == data_40d1f10c) return;  // The names are thrown away with each map.
    map = data_40d1f10c;
    for (const Number& a : ACTIVITIES) server_40009780(a.name, *a.id = server_40002fb0(a.name));
}

void __fastcall spawn(Wall* self, void*) {  // 1808161a0
    constexpr int GROUP = 9, NO_BLOOD = 0, STILL = 0, NO_SHADOW = 0x10;
    constexpr unsigned FLAGS[] = {0x10000, 0x10000000, 4, 0x2000000};
    server_403e1db0(self, nullptr);
    ask(self, 449);
    server_403a6390(self, nullptr, false);
    server_40118370(self, nullptr, GROUP);
    ask(self, SET_BLOOD, NO_BLOOD);
    server_4010cb60(self, nullptr, STILL, 0);
    server_40117a30(self, nullptr, NO_SHADOW);
    for (unsigned flag : FLAGS) server_400380e0(self, nullptr, flag);
    target_bar(self);
}

int __fastcall select_schedule(Wall* self, void*) {  // 1808162c0
    if (server_4002e740(self, nullptr, ABSORB_STARTS)) server_4002e820(self, nullptr, ABSORB_STARTS);
    return server_403da840(self, nullptr);
}

// Life that a blow takes: nothing until there is one hit.
float life_of(Wall* self, void* damage) {
    void* attacker = rope::from_handle(field<unsigned>(damage, ATTACKER));
    if (!attacker) return 0;
    if (attacker == rope::from_handle(self->held)) return static_cast<float>(self->each);
    if (!rope::is_player(attacker)) return 0;
    self->collected = server::whole(static_cast<float>(self->collected) + field<float>(damage, AMOUNT));
    if (!self->others || self->collected < self->others) return 0;
    const int hits = self->collected / self->others;
    self->collected %= self->others;
    return static_cast<float>(hits * self->each);
}

int __fastcall take_damage(Wall* self, void*, void* damage) {  // 180816310
    alignas(8) unsigned char mine[DAMAGE_SIZE];
    server_400383c0(mine, nullptr, damage);
    field<float>(mine, FORCE) = 0;
    field<bool>(mine, KEEPS_AMOUNT) = true;
    field<float>(mine, AMOUNT) = self->vulnerable ? life_of(self, damage) : 0;
    if (!self->vulnerable) field<bool>(mine, HIDE_NUMBER) = true;
    const int taken = server_400f8740(self, nullptr, mine);
    server_4003d580(mine, nullptr);
    return taken;
}

bool __fastcall can_hit(Wall* self, void*, void* other, int how) { return !is_dead(self) && server_40843600(self, nullptr, other, how); }  // 180816590

int __fastcall death_activity(Wall* self, void*) {  // 1808165a0
    if (void* trigger = server_401523e0(data_40cb3740, nullptr, nullptr, TRIGGER, nullptr, nullptr, nullptr, nullptr)) {
        InputData nobody = {};
        ask(trigger, TOGGLE, static_cast<void*>(&nobody));
    }
    if (Arcana* boss = first()) target_bar(boss);
    return hidden(self, HEALTH) < 0 ? act_success : act_fail;
}

const char* __cdecl class_name() { return CLASS; }
ServerClass* __cdecl server_class() { return &network.server; }  // 1808160f0
DataMap* __cdecl data_map() { return &network.saved; }
int __fastcall class_id(Wall* self, void*) { return self->class_id; }

void* __fastcall create(Factory*, void*, const char* name) {  // 1808171a0
    auto* self = static_cast<Wall*>(server_400ffe30(sizeof(Wall)));
    if (!self) return nullptr;
    server_403dc340(self, nullptr);
    server_403cfb70();
    *reinterpret_cast<void**>(self) = table.pointer();
    learn();
    self->class_id = CLASS_ID;
    self->held = NOBODY;
    self->each = 1;
    self->others = 1000;
    self->collected = 0;
    self->vulnerable = false;
    return finish(self, name);
}
int __fastcall size(Factory*, void*) { return sizeof(Wall); }

void* const factory_table[] = {reinterpret_cast<void*>(create), reinterpret_cast<void*>(server_40271a10), reinterpret_cast<void*>(size)};
Factory factory = {factory_table};
}  // namespace

void NetworkClass::add(const char* name, const char* table_name) {
    server_40144440(base_prop, "baseclass", 0, &data_40e064f4, reinterpret_cast<void*>(server_40143c00));
    server_40143ed0(&sent, nullptr, base_prop, 1, table_name);
    server_40027e20(&server, nullptr, name, &sent);
    saved = {nullptr, 0, name, &data_40cefa80, {}};
}

// The wall takes no scar (virtual 414 of the NA, 180816300): the blow that would leave one hurts half as much again (180657250).
ORIGINAL(40595890, void, __fastcall, (void* lynn, void*, void* damage, void* target));
REPLACE(40595890, void, __fastcall, (void* lynn, void*, void* damage, void* target)) {
    constexpr unsigned VALUE = 0x2c, FORCED = 0x3c48;
    constexpr float MORE = 1.5f;
    if (!target || *static_cast<void**>(target) != table.pointer()) return original_40595890(lynn, nullptr, damage, target);
    if (is_dead(target) || !server_4081ffa0(damage)) return;
    const bool forced = field<int>(data_40e2de18, VALUE) && field<int>(lynn, FORCED) > 0;
    const char* action = server_408bcca0(static_cast<unsigned char*>(damage) + ACTION, nullptr);
    if (forced || server_4081c950(action) != -1) field<float>(damage, AMOUNT) *= MORE;
}

Wall* arcana::create_wall(Arcana* self) {
    constexpr Vector HIGH = {0, 0, 100}, LOW = {0, 0, -100};  // It stands in the middle of the map.
    auto* made = static_cast<Wall*>(server_406a5920(NAME, -1));
    if (!made || *reinterpret_cast<void**>(made) != table.pointer()) return nullptr;
    if (!server_408522e0(server_40851260(), nullptr, made, NAME, "general")) return made;
    struct {
        Vector from, to;
        unsigned char plane[20];
        float part;
        int contents;
        unsigned short surface;
        bool all_solid, starts_solid;
        unsigned char rest[0x60];
    } trace{};
    server_40027ec0(&HIGH, &LOW, GROUND, self, 0, &trace);
    if (trace.part < 1.0f || trace.all_solid || trace.starts_solid) server_4010ceb0(made, nullptr, &trace.to);
    const char* model = nullptr;
    ask(made, MODEL_NAME, &model);
    if (!model) model = "";
    server_40114940(model, false);
    ask(made, SET_MODEL, model);
    ask(made, PRECACHE);
    server_402fac60(made);
    made->held = self->held;
    made->each = hidden(made, HEALTH) / self->hits_needed;
    made->others = self->others_for_one;
    ask(made, ACTIVATE);
    return made;
}

void arcana::register_wall() {
    table.copy(&data_40b20b74);
    network.add(CLASS, "DT_NPC_SoulAbsorb");
    table.set(SERVER_CLASS, server_class);
    table.set(NETWORK_NAME, class_name);
    table.set(DATA_MAP, data_map);
    table.set(CLASS_NAME, class_name);
    table.set(SPAWN, spawn);
    table.set(ID, class_id);
    table.set(TAKE_DAMAGE, take_damage);
    table.set(DEATH_ACTIVITY, death_activity);
    table.set(CAN_HIT, can_hit);
    table.set(SELECT_SCHEDULE, select_schedule);
    take_factory(&factory, NAME);
}
