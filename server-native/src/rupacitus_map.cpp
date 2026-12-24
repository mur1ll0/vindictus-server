// The points of the maps 3_26l that only Rupacitus uses (NA 180c29660 to 180c2a0c0 and 180c30330 to 180c30e70): places without
// a model that the clients never see, and the nodes of the two tracks he swims along.
#include "../include/rupacitus.h"

namespace {
using namespace entity;
using namespace rupacitus;

SERVER(4007a8f0, void*, __fastcall, (void* self, void*));  // CServerOnlyPointEntity: constructor
SERVER(40151b20, void*, __fastcall, (void* list, void*, void* after, const char* class_name));
SERVER_DATA(40a5e41c, void*);           // Virtual table of CServerOnlyPointEntity
SERVER_DATA(40ca8dcc, DataMap);         // Key table of CBaseEntity
SERVER_DATA(40cb3740, unsigned char*);  // List of entities
constexpr int POINT_SLOTS = 244;

struct PointClass { const char *entity, *name; bool track; };
constexpr PointClass CLASSES[] = {
    {"rupacitus_enter_water_jump_point", "CEnterWaterJumpPoint", false},
    {"rupacitus_enter_water_jump_facing_point", "CEnterWaterJumpFacingPoint", false},
    {"rupacitus_teleport_point_enter_ground_end_left", "CTeleportEnterGroundEndLeft", false},
    {"rupacitus_teleport_point_enter_ground_end_right", "CTeleportEnterGroundEndRight", false},
    {"ground_center_point", "CGroundCenter", false},
    {"rupacitus_swim_fade_out_point", "CSwimFadeOutPoint", false},
    {"rupacitus_waterdrop_track", "CWaterDropTrack", true},
    {"rupacitus_area_attack_track", "CAreaAttackTrack", true},
};
constexpr int COUNT = sizeof(CLASSES) / sizeof(CLASSES[0]);

// In the NA CBaseSwimTrack has the first two keys and CAreaAttackTrack the third. One table does for both, since no map gives
// a direction to the other track. The numbers of linked_nodes are read when they are used, not when the node spawns.
Field fields[] = {
    key(FieldType::String, "m_nodeType", __builtin_offsetof(Track, type), "type"),
    key(FieldType::String, "m_linkedNodes", __builtin_offsetof(Track, linked_nodes), "linked_nodes"),
    key(FieldType::String, "m_attackDirection", __builtin_offsetof(Track, direction), "direction"),
};
DataMap data_map = {fields, sizeof(fields) / sizeof(fields[0]), "CBaseSwimTrack", &data_40ca8dcc, {}};
DataMap* __cdecl data_description() { return &data_map; }

struct PointFactory {  // An IEntityFactory that knows which of the classes it makes
    void* const* functions;
    int which;
};
Table<POINT_SLOTS> tables[COUNT];
PointFactory factories[COUNT];

int bytes_of(int which) { return CLASSES[which].track ? sizeof(Track) : ENTITY_SIZE; }
const char* __fastcall class_name(void* self, void*) {
    int which = 0;
    while (which < COUNT - 1 && *static_cast<void**>(self) != tables[which].pointer()) ++which;
    return CLASSES[which].name;
}
void* __fastcall create(PointFactory* factory, void*, const char* name) {
    void* self = server_400ffe30(bytes_of(factory->which));
    if (!self) return nullptr;
    server_4007a8f0(self, nullptr);
    *static_cast<void**>(self) = tables[factory->which].pointer();
    return finish(self, name);
}
int __fastcall size(PointFactory* factory, void*) { return bytes_of(factory->which); }
void* const factory_table[] = {reinterpret_cast<void*>(create), reinterpret_cast<void*>(server_40271a10), reinterpret_cast<void*>(size)};
}  // namespace

void* rupacitus::next_of(const char* class_name, void* after) { return server_40151b20(data_40cb3740, nullptr, after, class_name); }

SERVER(40a05110, void, __cdecl, (void));
SLOT(40a3a384, void, __cdecl, (void)) {
    server_40a05110();
    for (int i = 0; i < COUNT; ++i) {
        tables[i].copy(&data_40a5e41c);
        tables[i].set(CLASS_NAME, class_name);
        if (CLASSES[i].track) tables[i].set(DATA_MAP, data_description);
        factories[i] = {factory_table, i};
        take_factory(reinterpret_cast<Factory*>(&factories[i]), CLASSES[i].entity);
    }
}
