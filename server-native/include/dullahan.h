// npc_dullahan, his ghost and the bomb that splits them (dullahan.cpp, spirit_bomb.cpp).
#pragma once
#include "npc169.h"

namespace dullahan {

using npc::FIRST_CONDITION;
using npc::FIRST_SCHEDULE;
using npc::FIRST_TASK;
using rope::Vector;

struct Dullahan {
    unsigned char base[npc::BASE_SIZE];
    // The seal: `icehead`, the ice with his head. While he has the order, it is the only thing he attacks.
    unsigned seal;
    bool seal_alive, attacks_seal;
    // The ghost out of the armor
    unsigned ghost;
    bool split, summon;
    float split_at;
    int bombs;  // That hit him since the last split
    // The storm: a ghost thrown at each player in turn
    bool wide_area, storm;
    void* area;
    float storm_every, storm_next;
    int storm_player;
    char storm_projectile[64];
    // The shield, shown as a line of life
    bool shield;
    int shown_life;
    float next_look;
    int collision;  // The one he had before he started ignoring the players, or NO_GROUP
};
constexpr int NO_GROUP = -1;

enum Schedule : int { SPIRIT_BATTLE = FIRST_SCHEDULE, RETURN_NORMAL_BATTLE, ATTACK_SEAL, SHIELD, MOVE_TO_CENTER, ROUTE_BLOCKED_ATTACK, DUEL_LOSS };
enum Task : int {
    SEPARATION = FIRST_TASK, COMBINE, MOVE_TO_TARGET, TARGET_SEAL, EQUIP_SHIELD, DO_ROUTE_BLOCKED_ATTACK, IGNORE_COLLISION, DO_DUEL_LOSS,
};
enum Condition : int {  // In the order of the schedules
    COND_BATTLE_START = FIRST_CONDITION, COND_BATTLE_END, COND_ATTACK_SEAL, COND_EQUIP_SHIELD, COND_MOVE_TO_CENTER, COND_ROUTE_BLOCKED,
    COND_DUEL_LOSS,
};

struct Ghost {
    static constexpr int PLAYERS = 33;
    unsigned char base[npc::BASE_SIZE];
    unsigned owner;
    bool returns;  // Goes to its Dullahan and attacks nobody
    float damage[PLAYERS], most_damage;
};
enum : int { GHOST_FUSION = FIRST_SCHEDULE, DO_GHOST_FUSION = FIRST_TASK, GHOST_DISAPPEAR, COND_GHOST_FUSION = FIRST_CONDITION };

bool is_dullahan(void* entity);
void bomb_hit(Dullahan* self, void* player);  // On the head; `player` may be null

}  // namespace dullahan
