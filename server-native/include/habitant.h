// npc_habitant, the Abomination: its fields and the numbers of its mind (habitant.cpp).
#pragma once
#include "npc169.h"

namespace habitant {

using npc::FIRST_CONDITION;
using npc::FIRST_SCHEDULE;
using npc::FIRST_TASK;
using rope::Vector;

constexpr int PLACES = 4, COCOONS = 3, MOST_LINES = 16, MOST_PLAYERS = 32, ASSISTS = 4;

struct Habitant {
    unsigned char base[npc::BASE_SIZE];
    unsigned hung[PLACES];             // Player in each place
    unsigned fallen[MOST_PLAYERS];     // Players about to be taken back to the arena
    int fallen_count;
    Vector assists[ASSISTS];           // teleport_assist_01 to _04
    int assist_count;
    float next_look;                   // For players who fell
    int cocoons;                       // How many blows of the bell the cocoon still takes
    bool cocoon, cocoon_shown, redraw;
    int last_life, last_line;
    float shares[COCOONS];             // Part of the damage that goes through, by cocoons lost
    int share_count;
    int lines[MOST_LINES];             // Lines of the life with a cocoon
    int line_count;
    float reach;                       // How near of a place a player is grabbed
    Vector climb_angles;
    int keys, keys_needed;             // Of all players; for each player
    bool minigame, set_free, phase;
    Vector target_seen;
    float high;                        // Height of a target for the second attack
    bool rope_target;                  // The rope can take hold of it now
};

enum Schedule : int { CLIMB_MODE = FIRST_SCHEDULE, INTERRUPT_ATTACK, APPROCH_ATTACK, PROJECTILE_ATTACK, ROUTE_BLOCKED_ATTACK, COCOON_CHANGE, DUEL_LOSS };
enum Task : int {
    CLIMB_MOVE_POSITION = FIRST_TASK, SET_INTERRUPT, SET_APPROCH_POSITION, DO_PROJECTILE_ATTACK, HEIGHT_ATTACK, FACING, CLIMB_BEGIN, CLIMB_DURING, CLIMB_END,
    DO_ROUTE_BLOCKED_ATTACK, DO_COCOON_CHANGE, DO_DUEL_LOSS,
};
enum Condition : int { COND_CLIMB_MODE = FIRST_CONDITION, COND_INTERRUPT_ATTACK, COND_APPROCH_ATTACK, COND_PROJECTILE_ATTACK, COND_ROUTE_BLOCKED_ATTACK, COND_COCOON_CHANGE, COND_DUEL_LOSS };
constexpr int WAIT_FOR_MOVEMENT = 0x7f;

// The rope of the players (usable_hook.cpp, linkrope.cpp): the monster can be its target in some of its movements.
struct Hold {
    int attachment = -1, part = -1;  // Of the model; number the client marks
    Vector place{};
};
bool is_rope_target(void* monster);              // NA 1805a6d80
Hold nearest_hold(void* monster, Vector from);   // NA 180d3cd60: seen from above

}  // namespace habitant
