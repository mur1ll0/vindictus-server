// npc_aessidhe, what she calls (npc_aessidhe_summon) and what both use: the laser beams and the storm that pulls the players
// (aessidhe.cpp, aessidhe_summon.cpp, aessidhe_parts.cpp).
#pragma once
#include "../../client-native/include/anim_events.h"
#include "npc169.h"

namespace aessidhe {

using rope::Vector;

constexpr unsigned NOBODY = 0xffffffff;
constexpr int BOSS_BEAMS = 4, SUMMON_BEAMS = 3, SPEARS = 32, PORTALS = 4, SUMMONS = 13, PULLED = 32, NAME = 64;

struct Beam;  // CRazeBeam of the 1.69, the laser of Evie and of the Cretas

struct Beams {
    Beam* list[BOSS_BEAMS];
    int count;
    float radius;  // When the event does not say it
    bool firing;
};
void make(Beams* beams, void* owner, int count, float radius);
void fire(Beams* beams, const anim_event::Words& words);  // action, model, attachment, effect[, which[, radius]]
void stop(Beams* beams);
void trace(Beams* beams);                                 // Every think
void free(Beams* beams);

void set_hull(void* beam, float size);                    // m_hullSize of a CRazeEntity (raze_hull.cpp)
void release_locked(void* monster);                       // From the players who keep it as a target (locked_targets.cpp)

struct Storm {  // NA 180802000
    Vector center;
    float speed, radius, next_dust;
    char action[NAME];
    unsigned pulled[PULLED];  // Players inside
    int count;
    bool on;
};
void clear(Storm* storm);
void start(Storm* storm, void* owner, const anim_event::Words& words);  // action, attachment or bone, radius, speed, stays
void stop(Storm* storm);
void pull(Storm* storm);

struct Spear {
    char id[NAME];
    unsigned prop;
};

struct Boss {
    unsigned char base[npc::BASE_SIZE];
    Spear spears[SPEARS];
    int spear_count;
    Beams beams;
    Storm storm;
    unsigned warning[PORTALS], normal[PORTALS], run[PORTALS];  // Triggers of the map, one for each portal
    unsigned hook_up, hook_down, wall_on, wall_off, plane_on, plane_off;
    int portal;        // The one to run to, or -1
    bool vacuum;       // Pulling the players to a portal
    void* mode;        // The last one seen
    unsigned chased;   // Player
    unsigned summons[SUMMONS];
};

struct Summon {
    unsigned char base[npc::BASE_SIZE];
    unsigned boss;
    Storm storm;
    Beams beams;
    bool suicide, active;
    bool turned_for_good;  // NA +0x50a: its angles do not change any more
    int solid;
    Vector place, angles;
};
void remember_place(Summon* summon);  // NA 180be1a00
void appear(Summon* summon);          // NA 180be1290

enum Schedule : int { VACUUM_SUCCESS = npc::FIRST_SCHEDULE, VACUUM_FAIL, DUEL_LOSS };
enum Task : int { DO_SUCCESS = npc::FIRST_TASK, DO_FAIL, DO_FAIL_EMPTY, DO_TELEPORT, DO_DUEL_LOSS };
enum Condition : int { COND_SUCCESS = npc::FIRST_CONDITION, COND_FAIL, COND_DUEL_LOSS };

}  // namespace aessidhe
