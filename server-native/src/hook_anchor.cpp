// hook_anchor_prop (CHookAnchorProp of the NA server, 180d3abe0 and 180d3c090 to 180d3c1d0) for 1.69.
// Its network class has no field of its own: client-native/src/hook_anchor.cpp declares the same class.
#include "hook_anchor.h"

namespace hook {
Anchor* anchors[MAX_ANCHORS];
int anchor_count;

void fire_on_active(Anchor* anchor, void* activator) {
    entity::server_40131a70(&anchor->on_active, nullptr, activator, anchor, 0.0f);
}
}  // namespace hook

namespace {
using namespace entity;
using hook::Anchor;

SERVER(4026a860, void*, __fastcall, (void* self, void*));                        // CBaseProp: constructor
SERVER(4026db60, void*, __fastcall, (void* self, void*, int flags));             // CBaseProp: destructor
SERVER(40275270, void, __fastcall, (void* self, void*));                         // CBaseProp: spawn
SERVER(4010cb60, void, __fastcall, (void* self, void*, int type, int collide));  // Movement type
SERVER(40136190, void, __fastcall, (void* collision, void*, int solid));         // Solid type
SERVER(40279720, void, __fastcall, (void* self, void*, InputData* data));        // Draws the model
SERVER(4026afc0, void, __fastcall, (void* self, void*, InputData* data));        // Hides the model
SERVER(40027e20, void*, __fastcall, (ServerClass* self, void*, const char* name, SendTable* table));
SERVER(40143ed0, void, __fastcall, (SendTable* self, void*, void* props, int count, const char* name));
SERVER(40144440, void, __cdecl, (void* prop, const char* name, int offset, void* table, void* proxy));
SERVER(40143c00, void, __cdecl, (void));                                         // Proxy of "baseclass"
SERVER_DATA(40ace95c, void*);                                                    // Virtual table of CBaseProp
SERVER_DATA(40ca79c0, DataMap);                                                  // Key table of CBaseAnimating
SERVER_DATA(40d20f4c, SendTable);                                                // Network table of CBaseAnimating

constexpr const char* CLASS = "CHookAnchorProp";
constexpr unsigned TAKE_DAMAGE = 0x9d, COLLISION = 0x104;
constexpr int NETWORK_CHANGED = 144, SOLID_AND_MOVE_VPHYSICS = 6;

Table<312> table;
ServerClass network_class;
SendTable network_table;
unsigned char base_prop[0x4c];

void __fastcall activate(void* self, void*, InputData*) { static_cast<Anchor*>(self)->active = true; }
void __fastcall deactivate(void* self, void*, InputData*) { static_cast<Anchor*>(self)->active = false; }

Field fields[] = {
    key(FieldType::Boolean, "m_isTargetLadder", __builtin_offsetof(Anchor, target_ladder), "target_ladder"),
    key(FieldType::Boolean, "m_isActive", __builtin_offsetof(Anchor, active), "anchor_active"),
    key(FieldType::Float, "m_forceHeight", __builtin_offsetof(Anchor, force_height), "force_height"),
    key(FieldType::Float, "m_moveDistance", __builtin_offsetof(Anchor, move_distance), "move_distance"),
    key(FieldType::Float, "m_extraRopeVelocity", __builtin_offsetof(Anchor, extra_rope_velocity), "extra_rope_velocity"),
    input("InputActive", "Active", activate),
    input("InputInactive", "Inactive", deactivate),
    input("InputVisible", "Visible", server_40279720),
    input("InputInvisible", "Invisible", server_4026afc0),
    {},  // OnActive, whose operations are only known when the DLL starts.
};
DataMap data_map = {fields, sizeof(fields) / sizeof(fields[0]), CLASS, &data_40ca79c0, {}};

const char* __cdecl class_name() { return CLASS; }
ServerClass* __cdecl server_class() { return &network_class; }
DataMap* __cdecl data_description() { return &data_map; }

void __fastcall spawn(Anchor* self, void*) {
    server_40275270(self, nullptr);
    server_4010cb60(self, nullptr, SOLID_AND_MOVE_VPHYSICS, 0);
    server_40136190(self->base + COLLISION, nullptr, SOLID_AND_MOVE_VPHYSICS);
    if (self->base[TAKE_DAMAGE] != 1) {
        server::method<void(__fastcall*)(void*, void*, void*)>(self, NETWORK_CHANGED)(self, nullptr, self->base + TAKE_DAMAGE);
        self->base[TAKE_DAMAGE] = 1;
    }
    if (self->index < 0 && hook::anchor_count < hook::MAX_ANCHORS) {
        self->index = hook::anchor_count;
        hook::anchors[hook::anchor_count++] = self;
    }
}

void* __fastcall destroy(Anchor* self, void*, int flags) {
    if (self->index >= 0) {  // The last anchor takes the free place.
        Anchor* last = hook::anchors[--hook::anchor_count];
        hook::anchors[self->index] = last;
        last->index = self->index;
        self->index = -1;
    }
    server_4012f380(&self->on_active, nullptr);
    return server_4026db60(self, nullptr, flags);
}

void* __fastcall create(Factory*, void*, const char* name) {
    auto* self = static_cast<Anchor*>(server_400ffe30(sizeof(Anchor)));
    if (!self) return nullptr;
    server_4026a860(self, nullptr);
    *reinterpret_cast<void**>(self) = table.pointer();
    self->index = -1;
    self->active = self->target_ladder = false;
    self->force_height = self->extra_rope_velocity = 0.0f;
    self->move_distance = 160.0f;
    self->on_active = {};
    return finish(self, name);
}
int __fastcall size(Factory*, void*) { return sizeof(Anchor); }

void* const factory_table[] = {reinterpret_cast<void*>(create), reinterpret_cast<void*>(server_40271a10), reinterpret_cast<void*>(size)};
Factory factory = {factory_table};
}  // namespace

// Entry of the global constructors that prepares the network table of CGroundProp.
SERVER(409f7e70, void, __cdecl, (void));
SLOT(40a38a74, void, __cdecl, (void)) {
    server_409f7e70();
    fields[sizeof(fields) / sizeof(fields[0]) - 1] = output("m_OnActive", __builtin_offsetof(Anchor, on_active), "OnActive", data_40cada14);
    table.copy(&data_40ace95c);
    table.set(DESTRUCTOR, destroy);
    table.set(CLASS_NAME, class_name);
    table.set(SERVER_CLASS, server_class);
    table.set(NETWORK_NAME, class_name);
    table.set(DATA_MAP, data_description);
    table.set(SPAWN, spawn);
    server_40144440(base_prop, "baseclass", 0, &data_40d20f4c, reinterpret_cast<void*>(server_40143c00));
    server_40143ed0(&network_table, nullptr, base_prop, 1, "DT_CHookAnchorProp");
    server_40027e20(&network_class, nullptr, CLASS, &network_table);
    add_factory(&factory, "hook_anchor_prop");
}
