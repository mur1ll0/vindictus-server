// The battle against npc_arcana in the client (NA 1809c7c90 to 1809c83db): its two network classes, the key that hits the wall, the
// weak point that breaks and the camera of the shooting. The keys of who can only kick are in arcana_keys.cpp.
#include "../include/arcana.h"
#include "network169.h"

using client::field;
using client::method;

CLIENT(381ee2a0, void, __cdecl, (void* listener));                                               // Adds who hears the buttons of the player
CLIENT(381edf00, void, __cdecl, (void* listener));                                               // Takes it away
CLIENT(3866dba0, void*, __cdecl, (void));                                                        // C_HeroesPlayEffectHandler
CLIENT(3891d510, void, __fastcall, (void* variable, void*, int value));                          // ConVar::SetValue
CLIENT_DATA(38e1c4a8, unsigned char);                                                            // input_attack_to_camera_direction
CLIENT_DATA(38e1c4c0, unsigned char*);                                                           // What holds its value

CLIENT(38740310, void*, __fastcall, (void* self, void*));                                        // C_Heroes_AI_BaseActor: constructor
CLIENT_DATA(38bce624, void*);                                                                    // Its tables: entity and network part
CLIENT_DATA(38bce524, void*);
CLIENT_DATA(38e88794, network::RecvTable);                                                       // Its network table
CLIENT(380a5020, void*, __fastcall, (void* list, void*));                                        // First entity
CLIENT(380a5050, void*, __fastcall, (void* list, void*, void* entity));                          // The one after it
CLIENT_DATA(38c8f3f8, void*);                                                                    // List of the entities

namespace {
constexpr int DLL_NAME = 13;  // The other place where the class answers its name
constexpr unsigned CONDITION_OWNER = 0x437c, CONDITION_BITS = 0x140, INTEGER = 0x2c;

// --- C_NPC_Arcana (180043c10) and C_NPC_SoulAbsorb (180043cb0): the base with a name of their own ---

struct Kind {
    network::Table<328> entity;
    network::Table<12> networkable;
    network::RecvTable table;
    unsigned char base_prop[0x3c];
    network::ClientClass listed;
};
Kind boss, wall;

template <Kind& Which>
void* __cdecl create(int entity, int serial) {
    constexpr int SIZE = 0x1b40;
    void* self = network::client_380528b0(SIZE);
    if (!self) return nullptr;
    client_38740310(self, nullptr);
    field<void*>(self, 0) = Which.entity.pointer();
    field<void*>(self, network::NETWORKABLE) = Which.networkable.pointer();
    method<void(__fastcall*)(void*, void*, int, int)>(self, network::INITIALIZE)(self, nullptr, entity, serial);
    return static_cast<unsigned char*>(self) + network::NETWORKABLE;
}
template <Kind& Which>
network::ClientClass* __cdecl client_class() { return &Which.listed; }
const char* __cdecl boss_name() { return "C_NPC_Arcana"; }
const char* __cdecl wall_name() { return "C_NPC_SoulAbsorb"; }

template <Kind& Which>
void add(const char* server_name, const char* table_name, const char*(__cdecl* name)()) {
    Which.entity.copy(&data_38bce624);
    Which.entity.set(DLL_NAME, name);
    Which.entity.set(network::CLASS_NAME, name);
    Which.networkable.copy(&data_38bce524);
    Which.networkable.set(network::GET_CLIENT_CLASS, client_class<Which>);
    network::client_380bc8f0(Which.base_prop, "baseclass", 0, 0, &data_38e88794, reinterpret_cast<void*>(network::client_380bca60));
    network::client_380bc7d0(&Which.table, nullptr, Which.base_prop, 1, table_name);
    Which.listed = {create<Which>, nullptr, server_name, &Which.table, nullptr, 0};
    network::add_class(&Which.listed);
}
void* find_boss() {
    for (void* one = client_380a5020(data_38c8f3f8, nullptr); one; one = client_380a5050(data_38c8f3f8, nullptr, one))
        if (field<void*>(one, 0) == boss.entity.pointer()) return one;
    return nullptr;
}

// --- Commands ---

bool pressed;
void __cdecl on_buttons(unsigned buttons, unsigned) {  // 1809c7c90: each time the key is let go
    constexpr unsigned USE = 1 << 5;
    if (buttons & USE) {
        pressed = true;
    } else if (pressed) {
        engine::ask_server("arcana_target_input");
        pressed = false;
    }
}
void __cdecl minigame_start() { client_381ee2a0(reinterpret_cast<void*>(on_buttons)); }
void __cdecl minigame_end() { client_381edf00(reinterpret_cast<void*>(on_buttons)); }

void __cdecl weak_point_effect() {  // 1809c7e70
    constexpr unsigned RENDERABLE = 4;
    constexpr int FIND_ATTACHMENT = 35, PLACE_OF_ATTACHMENT = 37;
    void* arcana = find_boss();
    if (!arcana) return;
    void* drawn = static_cast<unsigned char*>(arcana) + RENDERABLE;
    const int center = method<int(__fastcall*)(void*, void*, const char*)>(drawn, FIND_ATTACHMENT)(drawn, nullptr, "center");
    if (center < 0) return;
    arcana::Point place = {}, angles;
    method<bool(__fastcall*)(void*, void*, int, arcana::Point*, arcana::Point*)>(drawn, PLACE_OF_ATTACHMENT)(drawn, nullptr, center, &place, &angles);
    void* effects = client_3866dba0();
    method<int(__fastcall*)(void*, void*, const char*, void*, const arcana::Point*)>(effects, 0)(effects, nullptr, "effects/monster/arcana/arcana_weak_debuff.efx", arcana, &place);
}

int aims_with_camera = -1;  // What the option of the player was before the shooting
void __cdecl shooting_mode() {  // 1809c8070
    void* player = engine::argument_count() == 2 ? client_38063690() : nullptr;
    if (!player) return;
    const bool on = engine::number(1) == 1;
    if (on && aims_with_camera == -1) {
        aims_with_camera = field<int>(data_38e1c4c0, INTEGER) != 0;
        client_3891d510(&data_38e1c4a8, nullptr, 0);
    } else if (!on && aims_with_camera != -1) {
        client_3891d510(&data_38e1c4a8, nullptr, aims_with_camera);
        aims_with_camera = -1;
    }
    arcana::set_condition(player, arcana::AS_ONLY_KICK, on);
}

void __cdecl camera_on() {  // 1809c81e0: time, place, angles
    void* player = engine::argument_count() == 8 ? client_38063690() : nullptr;
    if (!player) return;
    const auto point = [](int first) { return arcana::Point{engine::decimal(first), engine::decimal(first + 1), engine::decimal(first + 2)}; };
    arcana::hold_view(player, true);
    arcana::camera_to(player, engine::decimal(1), point(2), point(5));
    engine::ask_server("arcana_reconnet_shooting_mode 1;");
}
void __cdecl camera_off() {  // 1809c8150
    void* player = engine::argument_count() == 2 ? client_38063690() : nullptr;
    if (!player) return;
    arcana::hold_view(player, false);
    arcana::camera_back(player, engine::decimal(1));
}

void __cdecl side_camera_on() {  // 180ae48e0: time, angles, distance, height and, if there is one more, whether the keys stay
    void* player = engine::argument_count() > 6 ? client_38063690() : nullptr;
    if (!player) return;
    arcana::hold_view(player, true);
    arcana::set_only_moves(player, engine::argument_count() < 8 || engine::number(7) == 1);
    arcana::camera_around(player, engine::decimal(1), {engine::decimal(2), engine::decimal(3), engine::decimal(4)}, engine::decimal(5), engine::decimal(6));
}
void __cdecl side_camera_off() {  // 180ae4850
    void* player = engine::argument_count() == 2 ? client_38063690() : nullptr;
    if (!player) return;
    arcana::hold_view(player, false);
    arcana::set_only_moves(player, false);
    arcana::camera_back(player, engine::decimal(1), false, arcana::ANGLE_CAMERA);
}

constexpr engine::Command LIST[] = {
    {"cc_arcana_minigame_start", minigame_start}, {"cc_arcana_minigame_end", minigame_end}, {"cc_arcana_infighter_attack_effect", weak_point_effect},
    {"cc_shooting_mode", shooting_mode}, {"move_point_fix_view_cam_on", camera_on}, {"move_point_fix_view_cam_off", camera_off},
    {"angle_fix_move_cam_start", side_camera_on}, {"angle_fix_move_cam_end", side_camera_off},
};
engine::Commands<sizeof(LIST) / sizeof(LIST[0])> commands;
}  // namespace

// The functions of the 1.69 stop at 0x79, the last condition it knows.
void arcana::set_condition(void* player, int condition, bool on) {
    void* owner = field<void*>(player, CONDITION_OWNER);
    if (!owner) return;
    unsigned& bits = field<unsigned>(owner, CONDITION_BITS + condition / 32 * 4);
    if (on) bits |= 1u << condition % 32;
    else bits &= ~(1u << condition % 32);
}
bool arcana::has_condition(void* player, int condition) {
    void* owner = field<void*>(player, CONDITION_OWNER);
    return owner && field<unsigned>(owner, CONDITION_BITS + condition / 32 * 4) >> condition % 32 & 1;
}

// Entry of the global constructors, after the ones of the other files.
CLIENT(38aae7f0, void, __cdecl, (void));
SLOT(38add9e4, void, __cdecl, (void)) {
    client_38aae7f0();
    commands.add(LIST);
    arcana::arcana_keys();
    add<boss>("CNPC_Arcana", "DT_NPC_ARCANA", boss_name);
    add<wall>("CNPC_SoulAbsorb", "DT_NPC_SoulAbsorb", wall_name);
}

// Entry right after the one that fills the names of the conditions.
CLIENT(38abc400, void, __cdecl, (void));
CLIENT(387f29c0, int, __fastcall, (void* map, void*, const rope::ByName* entry));
CLIENT(387f2a30, int, __fastcall, (void* map, void*, const rope::ById* entry));
CLIENT_DATA(38fab1d8, unsigned char);
CLIENT_DATA(38fab1f4, unsigned char);
SLOT(38adef9c, void, __cdecl, (void)) {
    client_38abc400();
    for (const rope::ByName& condition : arcana::CONDITIONS) {
        const rope::ById number = {condition.id, condition.name};
        client_387f29c0(&data_38fab1d8, nullptr, &condition);
        client_387f2a30(&data_38fab1f4, nullptr, &number);
    }
}
