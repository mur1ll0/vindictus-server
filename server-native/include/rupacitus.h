// npc_rupacitus, the serpent of S3 EP9: he fights on the ground, dives and swims around the arena, and drags the players into
// his mouth (rupacitus.cpp, rupacitus_swim.cpp, rupacitus_pull.cpp). rupacitus_map.cpp has the points of the map he uses.
#pragma once
#include "../../client-native/include/anim_events.h"
#include "npc169.h"

namespace rupacitus {

using rope::Vector;

constexpr unsigned NOBODY = 0xffffffff, NAME_OF_ENTITY = 0xc0;
constexpr int NAME = 64, GROUPS = 4, ACTIONS = 6, POINTS = 16, PLAYERS = 32, NO_NODE = -999, EDGES = 4;

SERVER(40994755, int, __cdecl, (const char* a, const char* b));  // Without case
inline bool same(const char* a, const char* b) { return a && b && !server_40994755(a, b); }
// Where the NA compares two std::string, it minds the case.
inline bool exactly(const char* a, const char* b) {
    while (*a && *a == *b) ++a, ++b;
    return *a == *b;
}
inline void put(char (&to)[NAME], const char* from) {
    unsigned at = 0;
    for (; from && from[at] && at + 1 < NAME; ++at) to[at] = from[at];
    to[at] = 0;
}
inline const char* name_of(void* entity) { return server::field<const char*>(entity, NAME_OF_ENTITY); }
// NA RandomFloat(0, all the weights - 0.1), so the last one is never passed.
inline float pick(float weights) { return weights > 0.1f ? (weights - 0.1f) * static_cast<float>(npc::any_of(0x8000)) / 32767.0f : 0.0f; }

// Number of an event both DLLs know. 401683e0 only answers for the ones of a single DLL: for these it says -1.
SERVER(402c6ff0, int, __fastcall, (void* names, void*, const char* name));
SERVER_DATA(40d6c210, void*);                                    // Names of the events
SERVER_DATA(40d6c1fc, int*);                                     // Number, kind and name of each
inline int shared_event(const char* name) {
    const int place = server_402c6ff0(&data_40d6c210, nullptr, name);
    return place < 0 ? -1 : data_40d6c1fc[place * 3];
}

// --- Points of the map (NA CEnterWaterJumpPoint, CGroundCenter, CSwimFadeOutPoint, CBaseSwimTrack and their children) ---

constexpr unsigned ENTITY_SIZE = 0x3d8;
struct Track {
    unsigned char base[ENTITY_SIZE];
    const char* type;          // start, end or area_attack
    const char* linked_nodes;  // Numbers, with commas; the number of a node is its targetname
    const char* direction;     // Of the ones for the area attack: left or right
};
void* next_of(const char* class_name, void* after);
template <int Most>
void find_all(const char* class_name, unsigned (&list)[Most], int* count) {
    *count = 0;
    for (void* one = nullptr; *count < Most && (one = next_of(class_name, one)) != nullptr;) list[(*count)++] = rope::handle_of(one);
}

// The points of the map are named after a side of the arena.
enum Side : int { EAST, WEST, NORTH, SOUTH, SIDES };
inline Side side_of(const char* name) {
    constexpr const char* NAMES[] = {"east", "west", "north", "south"};
    for (int i = 0; i < SIDES; ++i)
        if (same(name, NAMES[i])) return static_cast<Side>(i);
    return SIDES;
}

// --- Swimming ---

enum State : int { ON_GROUND, DIVING, SCRIPTED, SWIMMING };  // SCRIPTED: in the water, moved by the animation
enum Kind : int { READY, PROJECTILE, AREA_ATTACK, ESCAPE };
enum Step : int { FIRST_NODE, ON_TRACK, GO_AWAY, AWAY, RUSH, RUSH_END, LANDING };

struct Action {
    Kind kind;
    float weight;
    bool ready;        // It can be chosen
    char path[NAME];   // Class of the nodes
    float speed, turn, speed_by, turn_by, up_by, down_by;
    Vector to, way;
    int node;
    char side[NAME];   // Name of the point he goes away to
    Step step;
    float lasts, ends;  // READY: how long he waits
    char projectile[NAME];
    float period, next;
    int most, thrown;
    float rush_period, next_rush;
    int most_rushes, rushes;
    bool tell;
};

struct Group {  // "group" of the ai_mode of the NPC script
    char name[NAME];
    float weight, lasts, rests, ends, available;
    int most, remaining;  // Javelins that take him out of the water
    bool bubble, success;
    bool has_first;
    Action first, actions[ACTIONS];
    int count;
    Action* now;
};

struct Boss {
    unsigned char base[npc::BASE_SIZE];
    Vector area_attack[EDGES];  // m_areaAttackPos, which the clients know too: where the water falls from
    Group groups[GROUPS];
    int group_count;
    Group* group;  // The one now, or null
    State state;
    bool in_water;
    Vector jump_point, facing, center;
    Vector facings[POINTS];
    unsigned left[POINTS], right[POINTS];
    int facing_count, left_count, right_count;
    unsigned hole, pulled[PLAYERS];
    int pulled_count;
    int players, remaining;  // Javelins that stop the rage
    bool rage_stopped;
    char rage[NAME], stopped[NAME];  // Attack modes
    int hit_groups[2], hit_group_count;
    int javelins[PLAYERS];   // By the number of the player
    int solid;               // Collision group kept during a duel, or -1
    float faces_until;
};

void load(Boss* self);                                        // 180c31ec0: the groups of the NPC script
bool can_dive(const Boss* self);                              // 180c37580
void dive(Boss* self);                                        // 180c2da90: takes one of the groups
void leave(Boss* self);                                       // 180c2d980
void select(Boss* self);                                      // 180c342c0
void use(Boss* self, int condition);                          // 180c39bd0
bool start(Boss* self);                                       // True when there is nothing to do
bool run(Boss* self);                                         // True when it is over
void move(Boss* self, float seconds);
bool on_swim_event(Boss* self, const anim_event::Event* event);
void burst(Boss* self);                                       // 180c38510: a javelin broke a bubble

struct Handles { const unsigned* list; int count; };
Handles points_of(const Boss* self, const char* side);        // 180c2b620: the points of the left, of the right or none
void set_state(Boss* self, State state);                      // 180c2eb70
void lose_life(Boss* self);                                   // 180c2d3a0
Vector turned_to(const char* word, const char* side);         // 180c2b2e0: angles of who arrives at a point
int rush_end_event();

// --- Dragging the players (rupacitus_pull.cpp) ---

// All the loops of the NA over the players stop before the last number the server admits.
inline int past_players() { return npc::most_players() < PLAYERS ? npc::most_players() : PLAYERS; }

void open_hole(Boss* self);
void close_hole(Boss* self);
void let_everybody_go(Boss* self);                            // 180c2f790
void let_go(void* player);                                    // The keys work again
int place_of(const Boss* self, void* player);                 // Among the ones he drags, or -1
void forget(Boss* self, int place);
void* make_capture(Boss* self);

// Schedules, tasks and conditions; the numbers of the NA are 0xb3, 0x102 and 0x98 on.
enum Schedule : int { SCHED_JUMP = npc::FIRST_SCHEDULE, SCHED_GROUND, SCHED_READY, SCHED_PROJECTILE, SCHED_AREA_ATTACK, SCHED_ESCAPE, SCHED_OFF, SCHED_SNATCH, DUEL_LOSS };
enum Task : int { DO_ACTION = npc::FIRST_TASK, MOVE_TO_JUMP, FACE_JUMP, JUMP, GROUND_BEGIN, GROUND_END, SWIM_OFF, FACE_CENTER, DO_DUEL_LOSS };
enum Condition : int { COND_JUMP = npc::FIRST_CONDITION, COND_GROUND, COND_READY, COND_PROJECTILE, COND_AREA_ATTACK, COND_ESCAPE, COND_BLOCK_RAGE, COND_RAGE,
                       COND_OFF, COND_SNATCH, COND_DUEL_LOSS };

enum Activity : int { ENTER_LEFT, ENTER_RIGHT, ENTER_GROUND, ENTER_GROUND_LEFT, ENTER_GROUND_RIGHT, VERTICAL, HORIZONTAL, SWING_LEFT, SWING_RIGHT, LAND, RUSH_IN,
                      RUSH_IN_LEFT, RUSH_IN_RIGHT, ACTIVITIES_COUNT };
void play(Boss* self, Activity activity);

}  // namespace rupacitus
