// npc_eochaid (eochaid.cpp): the dragon with a parasite in the neck, that the players tear off with hooks and ride up a cliff.
#pragma once
#include "npc169.h"

namespace eochaid {

using npc::FIRST_CONDITION;
using npc::FIRST_SCHEDULE;
using npc::FIRST_TASK;
using rope::Vector;

enum Schedule : int { CLIFF_HANGING = FIRST_SCHEDULE, WEAKPOINT_BREAK, DUEL_LOSS };
enum Task : int {
    HURRY = FIRST_TASK, JUMP_POINT_FACING, CLIMB_BEGIN, CLIMB_DURING, CLIMB_ATTACK, CLIMB_END_BEGIN, CLIMB_END, CLIMB_LAND, ANGLE_VERIFY,
    BREAK_BEGIN, BREAK_DURING, BREAK_END, DO_DUEL_LOSS,
};
enum Condition : int { COND_HANGING = FIRST_CONDITION, COND_BREAK, COND_DUEL_LOSS };

struct Hook {  // A rope that holds the parasite
    int rope;
    unsigned player;
    float tightened;
};
struct Hooks {
    static constexpr int MOST = 33;
    Hook all[MOST];
    int count;
};

struct Seat {  // A place on his back, `player_ladder_01` to `_09`, and what the player was before taking it
    unsigned player;
    float since;
    int attachment, group, move, solid, solid_flags;
    unsigned flags, effects;
    bool height;
};

struct Eochaid {
    static constexpr int SEATS = 9, PLAYERS = 33;
    unsigned char base[npc::BASE_SIZE];
    // The infection
    int change_set;           // 1: infected, moves with the activities *_CHANGE_01
    Hooks heavy, normal;      // Hooks `hookshot_eochaid` (one is enough) and `hookshot_eochaid_normal` (three)
    bool pulled;              // The next blow finds him without his resistance
    unsigned parasite;        // The one torn off, while it is still in his neck
    int lose_sequence;        // After losing the duel, or -1
    // The cliff
    bool verifying;
    float verify_until;
    bool mounting, dismounting, riding_cam;
    float mount_radius, riding_fov;
    Seat seats[SEATS];
    bool hinted[PLAYERS];     // The key to press is on their screen
};

struct Tail {  // SnatchControllerEochaid: the tail holds a player and shoots them away
    unsigned char base[100];
    bool saved;               // Set free by the others: is not shot
    unsigned shot;            // In the air; explodes on landing
};

bool is_eochaid(void* entity);
void* of_this_map();  // The last one born, while he is there

}  // namespace eochaid
