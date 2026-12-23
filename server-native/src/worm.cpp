// CNPC_Worm of the NA server (1808aa760): it casts no shadow, and the "sperma" that swims in the lake is nobody's enemy.
#include "../include/npc169.h"

namespace {
using namespace entity;
using namespace npc;

SERVER(40117a30, void, __fastcall, (void* entity, void*, unsigned effects));  // Adds
SERVER(40994755, int, __cdecl, (const char* a, const char* b));               // Without case

constexpr int KIND = 58, WORM = 0x6f, ALL_SET = 449;
constexpr unsigned VARIATION = 0x1764, NEUTRAL = 0x2074, NO_SHADOWS = 0x50;

Table<SLOTS> table;

const char* __cdecl class_name() { return "CNPC_Worm"; }
int __cdecl kind() { return WORM; }

void __fastcall spawn(void* self, void*) {
    server_403e1db0(self, nullptr);
    ask(self, ALL_SET);
    server_40117a30(self, nullptr, NO_SHADOWS);
    if (!server_40994755(&field<char>(self, VARIATION), "sperma")) field<bool>(self, NEUTRAL) = true;  // Not yet sent to anyone
}

void* __fastcall create(Factory*, void*, const char* name) {
    void* self = server_400ffe30(BASE_SIZE);
    if (!self) return nullptr;
    server_40489760(self, nullptr);
    *static_cast<void**>(self) = table.pointer();
    return finish(self, name);
}
int __fastcall size(Factory*, void*) { return BASE_SIZE; }

void* const factory_table[] = {reinterpret_cast<void*>(create), reinterpret_cast<void*>(server_40271a10), reinterpret_cast<void*>(size)};
Factory factory = {factory_table};
}  // namespace

SERVER(40a04f50, void, __cdecl, (void));
SLOT(40a3a350, void, __cdecl, (void)) {
    server_40a04f50();
    table.copy(&data_40b63e7c);
    table.set(CLASS_NAME, class_name);
    table.set(SPAWN, spawn);
    table.set(KIND, kind);
    take_factory(&factory, "npc_worm");
}
