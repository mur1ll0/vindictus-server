// player_height_checker (CPlayerHeightChecker of the NA server, 180702120 to 180702da0): in every frame it looks for players
// above or below its two heights and puts them on one of the point_teleport of its list, at once or after a delay.
#include "../include/entity169.h"
#include "../include/npc169.h"
#include "../include/linkrope.h"

namespace {
using namespace entity;
using namespace npc;
using rope::Vector;

SERVER(40111080, void*, __fastcall, (void* self, void*, bool server_only));  // CBaseEntity: constructor
SERVER(40118100, void*, __fastcall, (void* entity, void*, void* think, float, const char*));
SERVER(401181b0, void, __fastcall, (void* entity, void*, float when, const char*));
SERVER(401523e0, void*, __fastcall, (void* list, void*, void* after, const char* name, void*, void*, void*, void*));
SERVER(402f9b80, void*, __cdecl, (int index));                                       // Player of this number
SERVER(40540170, void, __fastcall, (void* player, void*, Vector at, Vector angles)); // To a place where the player fits
SERVER(40993f57, void*, __cdecl, (void* object, int, const void* from, const void* to, int));  // dynamic_cast
SERVER_DATA(40a68b3c, void*);          // Virtual table of CBaseEntity
SERVER_DATA(40ca8dcc, DataMap);        // Its key table
SERVER_DATA(40cb3740, void*);          // Entities
SERVER_DATA(40c99c20, unsigned char);  // Types: CBaseEntity
SERVER_DATA(40cf64fc, unsigned char);  // CPointTeleport

constexpr int SLOTS = 244, MOST_POINTS = 32, MOST_PLAYERS = 32;
constexpr unsigned NOBODY = 0xffffffff, PLAYERS = 0x14, FRAME = 0x1c, POINT_ORIGIN = 0x3d8, POINT_ANGLES = 0x3e4;
constexpr const char* CLASS = "CPlayerHeightChecker";

struct Checker {
    unsigned char base[0x3d8];
    float max_height, min_height;
    const char* point_names;  // Divided by ";"
    float delay;
    bool active, start_disabled;
    int point_count;
    unsigned points[MOST_POINTS];
    struct { unsigned player; float since; } out[MOST_PLAYERS];  // Who waits for the delay
};
Table<SLOTS> table;

void find_points(Checker* self) {  // 180702da0
    char name[128];
    for (const char* at = self->point_names; at && *at;) {
        unsigned length = 0;
        for (; *at && *at != ';'; ++at)
            if (length + 1 < sizeof(name)) name[length++] = *at;
        if (*at) ++at;
        name[length] = 0;
        void* point = length ? server_401523e0(data_40cb3740, nullptr, nullptr, name, nullptr, nullptr, nullptr, nullptr) : nullptr;
        if (point) point = server_40993f57(point, 0, &data_40c99c20, &data_40cf64fc, 0);
        if (point && self->point_count < MOST_POINTS) self->points[self->point_count++] = rope::handle_of(point);
    }
}

bool is_out(const Checker* self, void* player) {
    const float height = rope::origin(player).z;
    return height > self->max_height || height < self->min_height;
}

void bring_back(Checker* self, void* player) {  // 180702be0
    if (!player || !self->point_count || !is_out(self, player)) return;
    void* point = rope::from_handle(self->points[any_of(self->point_count)]);
    if (point) server_40540170(player, nullptr, field<Vector>(point, POINT_ORIGIN), field<Vector>(point, POINT_ANGLES));
}

void wait(Checker* self, void* player) {
    const unsigned handle = rope::handle_of(player);
    for (auto& one : self->out)
        if (one.player == handle) return;
    for (auto& one : self->out)
        if (one.player == NOBODY) {
            one = {handle, now()};
            return;
        }
}

void __fastcall check(Checker* self, void*) {  // 180702830
    if (!self->active) return;
    for (int i = 1; i <= field<int>(data_40d6ee48, PLAYERS); ++i) {
        void* player = server_402f9b80(i);
        if (!player || !rope::is_player(player) || !is_out(self, player)) continue;
        if (self->delay <= 0) bring_back(self, player);
        else wait(self, player);
    }
    for (auto& one : self->out) {
        if (one.player == NOBODY || now() <= one.since + self->delay) continue;
        bring_back(self, rope::from_handle(one.player));
        one.player = NOBODY;
    }
    server_401181b0(self, nullptr, now() + field<float>(data_40d6ee48, FRAME), nullptr);
}

void start(Checker* self) {
    self->active = true;
    server_40118100(self, nullptr, reinterpret_cast<void*>(check), 0.0f, nullptr);
    server_401181b0(self, nullptr, now(), nullptr);
}
void __fastcall enable(void* self, void*, InputData*) {  // 180702d50
    if (!static_cast<Checker*>(self)->active) start(static_cast<Checker*>(self));
}
void __fastcall disable(void* self, void*, InputData*) {  // 180702d00
    if (!static_cast<Checker*>(self)->active) return;
    static_cast<Checker*>(self)->active = false;
    server_40118100(self, nullptr, nullptr, 0.0f, nullptr);
    server_401181b0(self, nullptr, -1.0f, nullptr);
}

void __fastcall spawn(Checker* self, void*) {  // 180702140
    reinterpret_cast<void(__fastcall*)(void*, void*)>((&data_40a68b3c)[SPAWN])(self, nullptr);
    find_points(self);
    if (self->start_disabled) self->active = false;
    else start(self);
}

Field fields[] = {
    key(FieldType::Float, "m_delay", __builtin_offsetof(Checker, delay), "delay"),
    key(FieldType::Float, "m_maxHeight", __builtin_offsetof(Checker, max_height), "max_height"),
    key(FieldType::Float, "m_minHeight", __builtin_offsetof(Checker, min_height), "min_height"),
    key(FieldType::Boolean, "m_isStartDisabled", __builtin_offsetof(Checker, start_disabled), "start_disabled"),
    key(FieldType::String, "m_teleportPointList", __builtin_offsetof(Checker, point_names), "teleport_point_list"),
    input("InputEnable", "Enable", enable),
    input("InputDisable", "Disable", disable),
};
DataMap data_map = {fields, sizeof(fields) / sizeof(fields[0]), CLASS, &data_40ca8dcc, {}};
DataMap* __cdecl data_description() { return &data_map; }
const char* __cdecl class_name() { return CLASS; }

void* __fastcall create(Factory*, void*, const char* name) {
    auto* self = static_cast<Checker*>(server_400ffe30(sizeof(Checker)));
    if (!self) return nullptr;
    server_40111080(self, nullptr, false);
    *reinterpret_cast<void**>(self) = table.pointer();
    self->max_height = self->min_height = self->delay = 0;
    self->point_names = nullptr;
    self->active = true, self->start_disabled = false;
    self->point_count = 0;
    for (auto& one : self->out) one = {NOBODY, 0};
    return finish(self, name);
}
int __fastcall size(Factory*, void*) { return sizeof(Checker); }
void* const factory_table[] = {reinterpret_cast<void*>(create), reinterpret_cast<void*>(server_40271a10), reinterpret_cast<void*>(size)};
Factory factory = {factory_table};
}  // namespace

SERVER(40a05040, void, __cdecl, (void));
SLOT(40a3a370, void, __cdecl, (void)) {
    server_40a05040();
    table.copy(&data_40a68b3c);
    table.set(CLASS_NAME, class_name);
    table.set(DATA_MAP, data_description);
    table.set(SPAWN, spawn);
    add_factory(&factory, "player_height_checker");
}
