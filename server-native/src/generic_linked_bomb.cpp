// Projectile of the type generic_linked_bomb of the NA (CGenericLinkedBombProjectile, entity generic_linked_bomb_projectile): the
// generic one, that also does what its row of projectile.txt says in on_linked_bomb when whoever threw it sets it off.
#include "../include/npc169.h"

SERVER(40994755, int, __cdecl, (const char* one, const char* other));  // Compares, whatever the case
SERVER(408bccb0, const char*, __fastcall, (void* text, void*));
SERVER(405e82a0, void*, __cdecl, (void));                               // The rows of projectile.txt
SERVER(405dcef0, void*, __fastcall, (void* rows, void*, const char* name));
SERVER(405e0010, void*, __fastcall, (void* self, void*));               // CProjectileGeneric: constructor
SERVER(405e0f80, void, __fastcall, (void* self, void*, void* what, int, int, float delay, const char* why));
SERVER_DATA(40bbe6e4, void*);                                           // Its virtual table

namespace {
using server::field;

constexpr const char *NAME = "generic_linked_bomb_projectile", *TYPE_NAME = "generic_linked_bomb", *BASE_TYPE = "generic";
constexpr int SLOTS = 359, SIZE = 0x858, LINKED_BOOM = 329;
constexpr unsigned ROW = 0x6e4, TYPE = 0x24, ON_LINKED_BOMB = 0x194;

entity::Table<SLOTS> table;
struct Text { const char* data; } *borrowed;  // The type of the row, while the 1.69 takes it for a generic one
const char* its_own;

const char* __fastcall class_name(void*, void*) { return "CGenericLinkedBombProjectile"; }
void __fastcall linked_boom(void* self, void*) {  // 180a62790
    void* row = field<void*>(self, ROW);
    void* what = row ? field<void*>(row, ON_LINKED_BOMB) : nullptr;
    if (what) server_405e0f80(self, nullptr, what, 0, 0, 0.0f, "OnLinkedBoom");
}
void* __fastcall create(void*, void*, const char* name) {
    void* self = entity::server_400ffe30(SIZE);
    if (!self) return nullptr;
    server_405e0010(self, nullptr);
    field<void*>(self, 0) = table.pointer();
    return entity::finish(self, name);
}
int __fastcall size(void*, void*) { return SIZE; }
void* const factory_table[] = {reinterpret_cast<void*>(create), reinterpret_cast<void*>(entity::server_40271a10), reinterpret_cast<void*>(size)};
entity::Factory factory = {factory_table};

void give_back() {
    if (borrowed) borrowed->data = its_own;
    borrowed = nullptr;
}
}  // namespace

// Creates a projectile by its row. The 1.69 has no entity for this type.
ORIGINAL(405e82d0, void*, __cdecl, (const char* name, const void* place, const void* angles, void* from, const char* action, int, int, int, int, int));
REPLACE(405e82d0, void*, __cdecl, (const char* name, const void* place, const void* angles, void* from, const char* action, int a, int b, int c, int d, int e)) {
    void* row = server_405dcef0(server_405e82a0(), nullptr, name);
    auto* type = row ? &field<Text>(row, TYPE) : nullptr;
    if (type && !borrowed && !server_40994755(server_408bccb0(type, nullptr), TYPE_NAME)) borrowed = type, its_own = type->data, type->data = BASE_TYPE;
    void* made = original_405e82d0(name, place, angles, from, action, a, b, c, d, e);
    give_back();
    return made;
}

// Factory of generic_projectile
ORIGINAL(405e7ea0, void*, __fastcall, (void* self, void*, const char* name));
REPLACE(405e7ea0, void*, __fastcall, (void* self, void*, const char* name)) {
    if (!borrowed) return original_405e7ea0(self, nullptr, name);
    give_back();
    return create(nullptr, nullptr, NAME);
}

SERVER(40a05160, void, __cdecl, (void));
SLOT(40a3a390, void, __cdecl, (void)) {
    server_40a05160();
    table.copy(&data_40bbe6e4);
    table.set(entity::CLASS_NAME, class_name);
    table.set(LINKED_BOOM, linked_boom);
    entity::add_factory(&factory, NAME);
}
