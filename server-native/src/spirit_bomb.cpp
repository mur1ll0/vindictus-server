// CHeroesSpiritBomb of the NA server (1805e9030 to 1805ef4e0), the bomb the plates of the 3_23 give: it bounces off
// everything but the head of the Dullahan, where it takes his ghost out.
#include "../include/dullahan.h"

namespace {
using namespace entity;
using rope::Vector;
using server::field;
using npc::ask;

SERVER(405c5ad0, void*, __fastcall, (void* self, void*));           // CHeroesHandBomb: constructor
SERVER(405c4bb0, void, __fastcall, (void* self, void*));            // Its spawn
SERVER(405c35c0, void, __fastcall, (void* self, void*));            // Its think
SERVER(405c0900, void, __fastcall, (void* self, void*));            // Explodes
SERVER(4001b520, const Vector*, __fastcall, (void* self, void*));   // Its speed
SERVER(4001c300, void*, __fastcall, (void* self, void*));           // Who threw it
SERVER(40118370, void, __fastcall, (void* entity, void*, int group));
SERVER(40027ec0, void, __cdecl, (const Vector* from, const Vector* to, unsigned mask, void* ignored, int group, void* trace));
SERVER(408bcec0, void*, __fastcall, (void* text, void*, const char* value));
SERVER(408bcfe0, void*, __fastcall, (void* text, void*, const char* value));
SERVER(400380b0, void, __fastcall, (void* text, void*));
SERVER(408bccb0, const char*, __fastcall, (void* text, void*));
SERVER(40994755, int, __cdecl, (const char* a, const char* b));
SERVER_DATA(40bba0b4, void*);                                       // Virtual table of CHeroesHandBomb

constexpr int BOMB_SIZE = 0xa10, BOMB_SLOTS = 342, BOMB_THINK = 333, SET_VELOCITY = 41, IGNORES_PLAYERS = 1, HEAD = 2;
constexpr unsigned MODEL = 0x9c0, ALERT = 0x9d0, EFFECT = 0x9f0, PHYSICS = 0x21c, SOLID = 0x46004003;

struct Bomb {
    unsigned char base[BOMB_SIZE];
    bool touched;
};
struct Trace {  // What the engine found on the way
    Vector from, to;
    unsigned char plane[20];
    float part;
    int contents;
    unsigned short surface_flags;
    bool all_solid, starts_solid;
    unsigned char other[12];
    int hit_group;
    int bone;
    void* entity;
    unsigned char rest[32];
};
static_assert(__builtin_offsetof(Trace, part) == 0x2c && __builtin_offsetof(Trace, all_solid) == 0x36 && __builtin_offsetof(Trace, hit_group) == 0x44 && __builtin_offsetof(Trace, entity) == 0x4c);

Table<BOMB_SLOTS> table;

void look_ahead(Bomb* self) {
    const Vector speed = *server_4001b520(self, nullptr), to = rope::origin(self), from = to - speed;
    Trace trace = {};
    server_40027ec0(&from, &to, SOLID, self, 0, &trace);
    if (trace.part >= 1.0f && !trace.all_solid && !trace.starts_solid) return;
    self->touched = true;
    if (trace.hit_group == HEAD) {
        void* thrower = server_4001c300(self, nullptr);
        if (thrower && rope::is_player(thrower) && dullahan::is_dullahan(trace.entity)) dullahan::bomb_hit(static_cast<dullahan::Dullahan*>(trace.entity), thrower);
        server_405c0900(self, nullptr);
    } else if (void* physics = field<void*>(self, PHYSICS)) {  // As fast as it came: bomb_spring_value is 1 in the NA.
        const Vector back = {-speed.x, -speed.y, speed.z};
        ask(physics, SET_VELOCITY, &back, 0);
    }
}

void __fastcall think(Bomb* self, void*) {
    if (!self->touched) look_ahead(self);
    server_405c35c0(self, nullptr);
}

void __fastcall spawn(Bomb* self, void*) {
    server_405c4bb0(self, nullptr);
    server_40118370(self, nullptr, IGNORES_PLAYERS);
}

const char* __cdecl class_name() { return "CHeroesSpiritBomb"; }

void* __fastcall create(Factory*, void*, const char* name) {
    auto* self = static_cast<Bomb*>(server_400ffe30(sizeof(Bomb)));
    if (!self) return nullptr;
    server_405c5ad0(self, nullptr);
    *reinterpret_cast<void**>(self) = table.pointer();
    self->touched = false;
    server_408bcec0(self->base + MODEL, nullptr, "models/monster/dullahan/spirit_bomb.mdl");
    server_408bcec0(self->base + ALERT, nullptr, "");
    server_408bcec0(self->base + EFFECT, nullptr, "effects/monster/S3_dullahan/head_bomb.efx");
    return finish(self, name);
}
int __fastcall size(Factory*, void*) { return sizeof(Bomb); }
void* const factory_table[] = {reinterpret_cast<void*>(create), reinterpret_cast<void*>(server_40271a10), reinterpret_cast<void*>(size)};
Factory factory = {factory_table};

struct Text { unsigned char raw[0x10]; };
struct Texts { Text* items; int room, grow, count, unused; };
SERVER(4010b310, int, __fastcall, (Texts* list, void*, int before, const Text* text));
}  // namespace

// Gives a secondary weapon to the player: `kinds` are the beginnings of the names of the items `weapon` can throw.
ORIGINAL(40548550, void, __fastcall, (void* player, void*, void* weapon, void* item, void* weapon_name, int count, Texts* kinds));
REPLACE(40548550, void, __fastcall, (void* player, void*, void* weapon, void* item, void* weapon_name, int count, Texts* kinds)) {
    if (!server_40994755(server_408bccb0(weapon_name, nullptr), "weapon_frag_thrower")) {
        Text text;
        server_408bcfe0(&text, nullptr, "spiritbomb");
        server_4010b310(kinds, nullptr, kinds->count, &text);
        server_400380b0(&text, nullptr);
    }
    original_40548550(player, nullptr, weapon, item, weapon_name, count, kinds);
}

SERVER(40a04ee0, void, __cdecl, (void));
SLOT(40a3a340, void, __cdecl, (void)) {
    server_40a04ee0();
    table.copy(&data_40bba0b4);
    table.set(CLASS_NAME, class_name);
    table.set(SPAWN, spawn);
    table.set(BOMB_THINK, think);
    add_factory(&factory, "spiritbomb");
}
