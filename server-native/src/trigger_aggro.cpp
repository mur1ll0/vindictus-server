// trigger_aggro (CTriggerAggro of the NA server, 180d0a330 and 180d0ae60): the player who comes in becomes, for some
// seconds, the only target of the monster of a class.
#include "../include/npc169.h"

namespace {
using namespace entity;

struct Trigger {
    unsigned char base[0x4d8];  // CBaseTrigger
    float seconds;
    const char* target_class;
};

SERVER(402e6230, void*, __fastcall, (void* self, void*));                       // CBaseTrigger: constructor
SERVER(402e6300, void, __fastcall, (void* self, void*));                        // Spawn
SERVER(402e4480, void, __fastcall, (void* self, void*));                        // Becomes a trigger
SERVER(40151b20, void*, __fastcall, (void* list, void*, void* after, const char* class_name));
SERVER_DATA(40aee164, void*);                                                   // Virtual table of CBaseTrigger
SERVER_DATA(40ce2c94, DataMap);                                                 // Its key table
SERVER_DATA(40cb3740, void*);                                                   // List of entities

constexpr const char* CLASS = "CTriggerAggro";

Table<258> table;
Field fields[] = {
    key(FieldType::Float, "m_aggroTime", __builtin_offsetof(Trigger, seconds), "aggro_time"),
    key(FieldType::String, "m_targetClass", __builtin_offsetof(Trigger, target_class), "target_class"),
};
DataMap data_map = {fields, sizeof(fields) / sizeof(fields[0]), CLASS, &data_40ce2c94, {}};

const char* __cdecl class_name() { return CLASS; }
DataMap* __cdecl data_description() { return &data_map; }

void __fastcall spawn(Trigger* self, void*) {
    server_402e6300(self, nullptr);
    server_402e4480(self, nullptr);
}

void __fastcall start_touch(Trigger* self, void*, void* entity) {
    if (!entity || !self->target_class || !rope::is_player(entity) || server::field<char>(entity, npc::LIFE)) return;
    void* monster = server_40151b20(data_40cb3740, nullptr, nullptr, self->target_class);
    if (!monster || !npc::ask<bool>(monster, npc::IS_NPC)) return;
    void* now = npc::forced_target(monster);
    if (now && server::field<char>(now, npc::LIFE)) return;  // As the NA: a dead target is kept until its time ends.
    npc::server_403ac9c0(monster, nullptr, entity, self->seconds);
}

void* __fastcall create(Factory*, void*, const char* name) {
    auto* self = static_cast<Trigger*>(server_400ffe30(sizeof(Trigger)));
    if (!self) return nullptr;
    server_402e6230(self, nullptr);
    *reinterpret_cast<void**>(self) = table.pointer();
    self->seconds = 0;
    self->target_class = nullptr;
    return finish(self, name);
}
int __fastcall size(Factory*, void*) { return sizeof(Trigger); }

void* const factory_table[] = {reinterpret_cast<void*>(create), reinterpret_cast<void*>(server_40271a10), reinterpret_cast<void*>(size)};
Factory factory = {factory_table};
}  // namespace

// Entry of the global constructors that adds the factory of trigger_once.
SERVER(409f9ca0, void, __cdecl, (void));
SLOT(40a38e7c, void, __cdecl, (void)) {
    server_409f9ca0();
    table.copy(&data_40aee164);
    table.set(CLASS_NAME, class_name);
    table.set(DATA_MAP, data_description);
    table.set(SPAWN, spawn);
    table.set(npc::TOUCH, start_touch);
    add_factory(&factory, "trigger_aggro");
}
