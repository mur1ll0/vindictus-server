// prop_wide_atk_debris (CPropWideAreaAttackDebris of the NA server): what the wide area attacks of the NA leave in the arena
// with create_entity. It plays "spawn" and stays as an obstacle nobody can push.
#include "../include/npc169.h"

namespace {
using namespace entity;
using server::field;

SERVER(40275aa0, void*, __fastcall, (void* self, void*));                      // CDynamicProp: constructor
SERVER_DATA(40ad1be4, void*);                                                  // Its virtual table
SERVER(402807f0, void, __fastcall, (void* self, void*));                       // Its spawn
SERVER(400380e0, void, __fastcall, (void* entity, void*, unsigned flag));      // Adds a spawn flag
SERVER(400d3430, int, __fastcall, (void* entity, void*, const char* sequence));
SERVER(40275c80, void, __fastcall, (void* prop, void*, int sequence));
SERVER(4010cb60, void, __fastcall, (void* entity, void*, int type, int collide));
SERVER(40118370, void, __fastcall, (void* entity, void*, int group));
SERVER(4001ab40, void, __fastcall, (void* entity, void*, unsigned offset));    // A network field changed

constexpr int PROP_SLOTS = 323, SIZE = 0x998, SPAWN_FLAGS = 0x1000080, READY = 182, LIKE_SUNKEN = 311, GROUP = 1;
constexpr unsigned NETWORK = 0x178, FLAG_SENT = 0x98f;
Table<PROP_SLOTS> table;

const char* __cdecl class_name() { return "CPropWideAreaAttackDebris"; }
int __cdecl yes() { return 1; }

void __fastcall spawn(void* self, void*) {
    server_400380e0(self, nullptr, SPAWN_FLAGS);
    server_402807f0(self, nullptr);
    npc::ask(self, READY);
    server_40275c80(self, nullptr, server_400d3430(self, nullptr, "spawn"));
    server_4010cb60(self, nullptr, 0, 0);
    server_40118370(self, nullptr, GROUP);
    bool& sent = field<bool>(self, FLAG_SENT);
    if (!sent && field<void*>(self, NETWORK)) server_4001ab40(self, nullptr, FLAG_SENT);
    sent = true;
}

void* __fastcall create(Factory*, void*, const char* name) {
    void* self = server_400ffe30(SIZE);
    if (!self) return nullptr;
    server_40275aa0(self, nullptr);
    *static_cast<void**>(self) = table.pointer();
    return finish(self, name);
}
int __fastcall size(Factory*, void*) { return SIZE; }
void* const factory_table[] = {reinterpret_cast<void*>(create), reinterpret_cast<void*>(server_40271a10), reinterpret_cast<void*>(size)};
Factory factory = {factory_table};
}  // namespace

SERVER(40a05010, void, __cdecl, (void));
SLOT(40a3a36c, void, __cdecl, (void)) {
    server_40a05010();
    table.copy(&data_40ad1be4);
    table.set(CLASS_NAME, class_name);
    table.set(SPAWN, spawn);
    table.set(LIKE_SUNKEN, yes);
    add_factory(&factory, "prop_wide_atk_debris");
}
