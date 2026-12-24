// npc_arcana and npc_soul_absorb, the wall that stands between the players and the one it holds (NA 180816160 to 18081b450).
#pragma once
#include "npc169.h"

namespace arcana {

using rope::Vector;

enum Schedule { ABSORB_MODE = npc::FIRST_SCHEDULE, DUEL_LOSS };
enum Task { ABSORB_BEGIN = npc::FIRST_TASK, ABSORB_DURING, ABSORB_END, DO_DUEL_LOSS };
enum Condition { COND_ABSORB_MODE = npc::FIRST_CONDITION, COND_DUEL_LOSS };

struct Arcana {
    unsigned char base[npc::BASE_SIZE];
    // While its blows slow it down
    bool hit_slow;
    float slow_rate, slow_since, slow_length;
    // A blow from the front, inside the angle, plays the sequence and does nothing
    bool guard;
    float guard_angle;
    int guard_sequence;
    // The players can only kick, until there are enough kicks
    bool shooting;
    int kicks, kicks_needed;
    // The strong attack of the players with the status effect arcana_infighter breaks it in two steps
    bool infighter_break, first_broken, second_broken;
    int first_break, second_break, breaks;
    // The player it absorbs, who hits the wall with a key
    bool can_take, minigame, escaped;
    int hits_needed, others_for_one;  // Damage of the other players that counts as one hit
    unsigned held, wall;              // Handles
    float rate;                       // Of its animation, when more than 0 (NA +0x5380 of every monster)
};

struct Wall {
    unsigned char base[npc::BASE_SIZE];
    int class_id;
    unsigned held;         // Handle of the player inside
    int each;              // Life that each hit takes
    int others, collected; // Damage of the others for a hit, and what they have done since the last one
    bool vulnerable;
};

// Fields of the damage of the 1.69
constexpr unsigned ATTACKER = 0x2c, AMOUNT = 0x30, TYPE = 0x3c, FORCE = 0x48, ACTION = 0x60, ATTACK = 0x70, HIDE_NUMBER = 0x7f, KEEPS_AMOUNT = 0x80;
constexpr int DAMAGE_SIZE = 0x140, KILLED = 75, FIND_STATUS = 226, ADD_STATUS = 224, REMOVE_STATUS = 228, SERVER_COMMAND = 38, CLIENT_COMMAND = 40,
              INDEX_OF_EDICT = 20;
constexpr unsigned EDICT = 0x178, NOBODY = 0xffffffff;

// arcana.cpp
bool is_arcana(void* entity);
Arcana* first();                             // Of the map
void input(Arcana* self);                    // 180817a80: the key of the player it holds
void add_breaks(Arcana* self, int count);    // 1808179c0
void add_status(void* player, const char* name);
void remove_status(void* player, const char* name, int level);
void* attack_of(void* player, void* damage); // Attack of the action a player hits with
const char* action_of(void* player, void* damage);
void target_bar(void* boss);                 // The life shown to all the players is of this one

// arcana_wall.cpp
Wall* create_wall(Arcana* self);             // 18081aa20
void register_wall();

// arcana_effects.cpp
void register_effects();

// Both are a CHeroes_AI_BaseActor of the NA (180593730), as every boss that is not a CNPC_NormalMonster.
SERVER(403dc340, void*, __fastcall, (void* self, void*));             // Constructor
SERVER(403cfb70, void, __cdecl, (void));                              // Its schedules, once for each map
SERVER(403e1200, void*, __fastcall, (void* self, void*, int flags));  // Destructor
SERVER_DATA(40b20b74, void*);                                         // Its virtual table

SERVER_DATA(40cefa80, entity::DataMap);                               // Its fields to save

// A class with no field of its own, neither to save nor to send: the client knows what it is by its name in the network
// (client-native/src/arcana.cpp).
struct NetworkClass {
    entity::DataMap saved;
    entity::ServerClass server;
    entity::SendTable sent;
    unsigned char base_prop[0x4c];
    void add(const char* name, const char* table_name);
};

template <typename... Arguments>
void tell(void* player, const char* format, Arguments... arguments) {
    server::method<void(__cdecl*)(void*, void*, const char*, ...)>(npc::data_40d6ee50, CLIENT_COMMAND)(npc::data_40d6ee50, server::field<void*>(player, EDICT), format,
                                                                                                       arguments...);
}

}  // namespace arcana

namespace rope { void set_only_kick(void* player, bool on); }  // 1806be100, rope_movement.cpp
