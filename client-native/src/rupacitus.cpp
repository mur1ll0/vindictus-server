// C_NPC_Rupacitus (NA client 18073fbf0 to 180740520): the client side of the boss of S3 EP9, and the gauge of the bubbles the
// players still have to break to take him out of the water (1807407b0 to 180740870). The server side is server-native/src/rupacitus.cpp.
#include "../include/engine169.h"
#include "../include/network169.h"

CLIENT(385f7ef0, void*, __cdecl, (void));  // Scaleform windows (HeroesFxManager)

namespace {
using namespace network;
using client::field;
using client::method;

struct Vector { float x, y, z; };

CLIENT(38740310, void*, __fastcall, (void* self, void*));                                    // C_Heroes_AI_BaseActor: constructor
CLIENT(38740b30, void*, __fastcall, (void* self, void*, int flags));                         // Its destructor
CLIENT(38050b80, void, __fastcall, (void* self, void*, const Vector* origin, const Vector* angles, int event, const char* options));  // C_BaseCombatCharacter: event
CLIENT(3873fdb0, void, __fastcall, (void* self, void*, const Vector* origin, const Vector* angles, int event, const char* options));  // C_Heroes_AI_BaseActor: event
CLIENT(387382e0, Vector*, __fastcall, (void* self, void*, Vector* point));                   // Its point of the duel
CLIENT(380231b0, int, __fastcall, (void* entity, void*, const char* bone));
CLIENT(38023220, void, __fastcall, (void* entity, void*, int bone, Vector* position, Vector* angles));
CLIENT(3814fab0, int, __fastcall, (void* names, void*, const char* name));                   // Place of an event in the list
CLIENT(380bc800, void, __cdecl, (void* prop, const char* name, int offset, int bytes, int flags, void* proxy));  // Vector
CLIENT(380bc940, void, __cdecl, (void* prop, int count, int bytes, const char* name, void* proxy));              // Array of the property before it
CLIENT(380bc9a0, void, __cdecl, (void));                                                     // Proxy of a vector
CLIENT_DATA(38d3e154, void*);                                                                // Names of the events
CLIENT_DATA(38d3e140, int*);                                                                 // Number, kind and name of each
CLIENT_DATA(38bce624, void*);                                                                // C_Heroes_AI_BaseActor: tables of the entity and of its network part
CLIENT_DATA(38bce524, void*);
CLIENT_DATA(38e88794, RecvTable);                                                            // Network table of CHeroes_AI_BaseActor

constexpr const char *CLASS = "C_NPC_Rupacitus", *WINDOW = "BossBubbleGauge", *HEAD = "ValveBiped.Bip01_Head1";
constexpr int SIZE = 0x1b40, EDGES = 4, DESTRUCTOR = 0, NAME_OF_CLASS = 13, FIRE_EVENT = 200, DUEL_POINT = 325, ORIGIN = 9;
constexpr int CREATE_AREA_ATTACK = 0xf7, CHANGE_AREA_ATTACK = 0xf8;

struct Boss {
    unsigned char base[SIZE];
    Vector area_attack[EDGES];  // m_areaAttackPos: where the water falls from
};

Table<328> entity_table;
Table<12> networkable_table;
RecvTable table;
unsigned char props[3][0x3c];

// --- The gauge ---

constexpr int CALL = 4, SHOW = 8, IS_SHOWN = 9;  // Of the windows
struct Value {
    int type, unused;
    double number;
    int text[4];
};
static_assert(sizeof(Value) == 0x20);

void show(bool wanted) {
    void* windows = client_385f7ef0();
    method<void(__fastcall*)(void*, void*, const char*, bool)>(windows, SHOW)(windows, nullptr, WINDOW, wanted);
}
void call(const char* function, const Value* values, int count) {
    void* windows = client_385f7ef0();
    method<void(__fastcall*)(void*, void*, const char*, const Value*, int, void*)>(windows, CALL)(windows, nullptr, function, values, count, nullptr);
}

void __cdecl gauge_visible() {
    if (engine::argument_count() != 2) return;
    const bool wanted = engine::number(1) != 0;
    void* windows = client_385f7ef0();
    if (method<bool(__fastcall*)(void*, void*, const char*)>(windows, IS_SHOWN)(windows, nullptr, WINDOW) != wanted) show(wanted);
}
void __cdecl gauge_init() {
    constexpr int NUMBER = 3;
    if (engine::argument_count() != 2 || engine::number(1) <= 0) return;
    const Value bubbles = {NUMBER, 0, static_cast<double>(engine::number(1)), {}};
    call("BossBubbleGauge.InitGauge", &bubbles, 1);
}
void __cdecl gauge_reduce() {
    if (engine::argument_count() == 1) call("BossBubbleGauge.ReduceGauge", nullptr, 0);
}
void __cdecl gauge_clear() {
    if (engine::argument_count() == 1) call("BossBubbleGauge.ClearGauge", nullptr, 0);
}
constexpr engine::Command LIST[] = {
    {"bubble_gauge_visible", gauge_visible}, {"bubble_gauge_init", gauge_init}, {"bubble_gauge_reduce", gauge_reduce}, {"bubble_gauge_clear", gauge_clear},
};
engine::Commands<sizeof(LIST) / sizeof(LIST[0])> commands;

// --- The boss ---

const char* __cdecl class_name() { return CLASS; }

float apart(const Vector& a, const Vector& b) {
    const float x = a.x - b.x, y = a.y - b.y, z = a.z - b.z;
    return client::root(x * x + y * y + z * z);
}

// 18073fe20: the water falls from the nearest edge, turned to the arena. The same as in the server.
void __fastcall on_event(Boss* self, void*, const Vector* origin, const Vector* angles, int event, const char* options) {
    const int place = client_3814fab0(&data_38d3e154, nullptr, "AE_RUPACITUS_SWIM_CREATE_ANIMATING_AREA_ATTACK");
    if (place < 0 || event != data_38d3e140[place * 3]) return client_3873fdb0(self, nullptr, origin, angles, event, options);
    constexpr const char* TURNS[EDGES] = {"set_custom_angle 0 270 0", "set_custom_angle 0 180 0", "set_custom_angle 0 90 0", "set_custom_angle 0 0 0"};
    const Vector at = *method<const Vector*(__fastcall*)(void*, void*)>(self, ORIGIN)(self, nullptr);
    int nearest = 0;
    for (int i = 1; i < EDGES; ++i)
        if (apart(at, self->area_attack[i]) < apart(at, self->area_attack[nearest])) nearest = i;
    client_38050b80(self, nullptr, origin, angles, CREATE_AREA_ATTACK, options);
    client_38050b80(self, nullptr, origin, angles, CHANGE_AREA_ATTACK, TURNS[nearest]);
}

Vector* __fastcall duel_point(Boss* self, void*, Vector* point) {  // 18073fd70: over his head
    constexpr float OVER = 50;
    const int bone = client_380231b0(self, nullptr, HEAD);
    if (bone == -1) return client_387382e0(self, nullptr, point);
    Vector angles;
    client_38023220(self, nullptr, bone, point, &angles);
    point->z += OVER;
    return point;
}

void* __fastcall destroy(Boss* self, void*, int flags) {  // 18073fcc0
    show(false);
    return client_38740b30(self, nullptr, flags);
}

void* __cdecl create(int entity, int serial) {  // 180740450
    auto* self = static_cast<Boss*>(client_380528b0(sizeof(Boss)));
    if (!self) return nullptr;
    client_38740310(self, nullptr);
    field<void*>(self, 0) = entity_table.pointer();
    field<void*>(self, NETWORKABLE) = networkable_table.pointer();
    method<void(__fastcall*)(void*, void*, int, int)>(self, INITIALIZE)(self, nullptr, entity, serial);
    return self->base + NETWORKABLE;
}

ClientClass network_class = {create, nullptr, "CNPC_Rupacitus", &table, nullptr, 0};
ClientClass* __cdecl client_class() { return &network_class; }
}  // namespace

// Entry of the global constructors that registers a console variable, next to the ones taken by the other commands of ours.
CLIENT(38aae810, void, __cdecl, (void));
SLOT(38add9e8, void, __cdecl, (void)) {
    client_38aae810();
    commands.add(LIST);
    entity_table.copy(&data_38bce624);
    entity_table.set(DESTRUCTOR, destroy);
    entity_table.set(NAME_OF_CLASS, class_name);
    entity_table.set(CLASS_NAME, class_name);
    entity_table.set(FIRE_EVENT, on_event);
    entity_table.set(DUEL_POINT, duel_point);
    networkable_table.copy(&data_38bce524);
    networkable_table.set(GET_CLIENT_CLASS, client_class);
    client_380bc8f0(props[0], "baseclass", 0, 0, &data_38e88794, reinterpret_cast<void*>(client_380bca60));
    client_380bc800(props[1], "m_areaAttackPos[0]", __builtin_offsetof(Boss, area_attack), sizeof(Vector), 0, reinterpret_cast<void*>(client_380bc9a0));
    client_380bc940(props[2], EDGES, sizeof(Vector), "m_areaAttackPos", nullptr);
    client_380bc7d0(&table, nullptr, props, 3, "DT_NPC_Rupacitus");
    add_class(&network_class);
}
