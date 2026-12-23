// C_HookAnchorProp (NA client 180eea4e0): the client side of hook_anchor_prop, a model with no field of its own.
#include "network169.h"

namespace {
using namespace network;

CLIENT(380431f0, void*, __fastcall, (void* self, void*));  // C_BaseAnimating: constructor
CLIENT_DATA(38aee594, void*);                              // C_BaseAnimating: its tables of the entity and of its network part
CLIENT_DATA(38aee498, void*);
CLIENT_DATA(38cc1fbc, RecvTable);                          // Network table of CBaseAnimating
constexpr int SIZE = 0xca0;

Table<273> entity_table;
Table<12> networkable_table;
RecvTable table;
unsigned char base_prop[0x3c];

const char* __cdecl class_name() { return "C_HookAnchorProp"; }

void* __cdecl create(int entity, int serial) {
    void* self = client_380528b0(SIZE);
    if (!self) return nullptr;
    client_380431f0(self, nullptr);
    client::field<void*>(self, 0) = entity_table.pointer();
    client::field<void*>(self, NETWORKABLE) = networkable_table.pointer();
    client::method<void(__fastcall*)(void*, void*, int, int)>(self, INITIALIZE)(self, nullptr, entity, serial);
    return static_cast<unsigned char*>(self) + NETWORKABLE;
}

ClientClass network_class = {create, nullptr, "CHookAnchorProp", &table, nullptr, 0};
ClientClass* __cdecl client_class() { return &network_class; }
}  // namespace

// Entry of the global constructors that adds the class of CGroundProp to the list.
CLIENT(38a8e460, void, __cdecl, (void));
SLOT(38adaa8c, void, __cdecl, (void)) {
    client_38a8e460();
    entity_table.copy(&data_38aee594);
    entity_table.set(CLASS_NAME, class_name);
    networkable_table.copy(&data_38aee498);
    networkable_table.set(GET_CLIENT_CLASS, client_class);
    client_380bc8f0(base_prop, "baseclass", 0, 0, &data_38cc1fbc, reinterpret_cast<void*>(client_380bca60));
    client_380bc7d0(&table, nullptr, base_prop, 1, "DT_CHookAnchorProp");
    add_class(&network_class);
}
