// What a monster class of the NA needs to run on the 1.69: it is built as a CNPC_NormalMonster (the most generic one of the
// 1.69) with our copy of its virtual table, and registers its own schedules, tasks, conditions, activities and events.
#pragma once
#include "entity169.h"
#include "linkrope.h"

namespace npc {

using entity::DataMap;
using rope::Vector;
using server::field;
using server::method;

constexpr int BASE_SIZE = 0x2270, SLOTS = 856;

// Virtual slots of CHeroes_AI_BaseActor.
enum Slot : int {
    TOUCH = 117, TELEPORT = 130, IS_ACTIVITY_FINISHED = 248, SELECT_SEQUENCE = 250, ANIM_EVENT = 264, THINK = 461, SELECT_SCHEDULE = 468,
    START_TASK = 472, RUN_TASK = 474, TASK_FAILED = 486, AI_CLASS_NAME = 489, SCHEDULES_LOADED = 490, INTERRUPTS = 491,
    LAST_EVENT = 492, TASK_NAME = 649, AUTO_MOVEMENT = 638, START_FACING = 688, ID_SPACE = 702, TASK_COMPLETE = 756, CHANGE_MODE = 761, PLAY_ACTIVITY = 771,
    TAKE_DAMAGE = 67, HURT = 69, SET_ENEMY = 531, IS_NPC = 82, SET_PARENT = 37,
};

// Fields.
constexpr unsigned HEALTH = 0x90, MAX_HEALTH = 0x88, LIFE = 0x9c, HULL = 0x858, SNATCH = 0xbdc, ACTIVITY = 0xd2c, NAVIGATOR = 0xdec, MOTOR = 0xdfc,
                   SAVED_POSITION = 0xf0c, FORCED_UNTIL = 0x1434, FORCED_TARGET = 0x1438, SEQUENCE = 0x460;

SERVER(40489760, void*, __fastcall, (void* self, void*));                        // CNPC_NormalMonster: constructor
SERVER_DATA(40b63e7c, void*);                                                    // Its virtual table
SERVER_DATA(40cf4d1c, DataMap);                                                  // Its key table
SERVER(403e1db0, void, __fastcall, (void* self, void*));                         // CHeroes_AI_BaseActor: spawn
SERVER(403d1580, void, __fastcall, (void* self, void*));                         // Prepares the AI
SERVER(400f8740, int, __fastcall, (void* self, void*, void* damage));            // CBaseCombatCharacter: takes damage
SERVER(403d7a90, void, __fastcall, (void* self, void*, const void* event));
SERVER(403c1040, void, __fastcall, (void* self, void*));
SERVER(403da840, int, __fastcall, (void* self, void*));
SERVER(403cc780, void, __fastcall, (void* self, void*, const int* task));
SERVER(403d43c0, void, __fastcall, (void* self, void*, const int* task));
SERVER(403ac650, void, __fastcall, (void* self, void*, int why));
SERVER(403a4f10, void, __fastcall, (void* self, void*));

SERVER(4002e6e0, void, __fastcall, (void* self, void*, int condition));          // Sets
SERVER(4002e740, bool, __fastcall, (void* self, void*, int condition));          // Has
SERVER(4002e820, void, __fastcall, (void* self, void*, int condition));          // Clears
SERVER(4002ebf0, void, __fastcall, (void* self, void*, int condition));          // Interrupts the schedule
SERVER(4006fa50, bool, __fastcall, (void* self, void*, int schedule, bool identical));
SERVER(400489f0, const int*, __fastcall, (void* self, void*));                   // Task now running
SERVER(40029f70, void, __fastcall, (void* self, void*, int activity));           // Ideal activity
SERVER(403acbc0, void, __fastcall, (void* self, void*, bool complete));          // Turns to the ideal direction
SERVER(400d35f0, const char*, __fastcall, (void* self, void*, int sequence));
SERVER(40045050, void*, __fastcall, (void* goal, void*, const Vector* to, int activity, float tolerance, int, int flags));
SERVER(40088cf0, void, __fastcall, (void* navigator, void*, float distance));
SERVER(4008f310, bool, __fastcall, (void* navigator, void*, const Vector* to));
SERVER(400983a0, const Vector*, __fastcall, (void* node, void*, Vector* out, int hull));
SERVER(402ff430, float, __cdecl, (const Vector* forward));                       // Angle of a direction
SERVER(400d26d0, void, __cdecl, (void* entity, int operation, const char* effect, const char* other, const char* text));
SERVER(403ac9c0, void, __fastcall, (void* self, void*, void* target, float seconds));  // Attacks this one, whatever it feels

SERVER(4004ff30, void, __fastcall, (void* space, void*, const char* name, void* names, void* parent));
SERVER(40088620, void, __fastcall, (void* space, void*, void* names, void* parent));
SERVER(400885e0, void, __fastcall, (void* space, void*, int));
SERVER(400885d0, int, __fastcall, (void* space, void*));
SERVER(40088730, bool, __fastcall, (void* space, void*, const char* name, int id, const char* kind, const char* owner));
SERVER(400b56f0, bool, __fastcall, (void* schedules, void*, const char* owner, const char* text, void* space));
SERVER(400886d0, int, __fastcall, (void* space, void*, int id));
SERVER(400885a0, const char*, __fastcall, (void* names, void*, int id));
SERVER(40002fb0, int, __cdecl, (const char* activity));
SERVER(40009780, void, __cdecl, (const char* activity, int id));
SERVER(401683e0, int, __cdecl, (const char* event));
SERVER(40071a30, void, __cdecl, (const char* event, int id));
SERVER_DATA(40d1c16c, unsigned char);   // Names of the schedules, tasks and conditions of all classes
SERVER_DATA(40d1c17c, unsigned char);
SERVER_DATA(40d1fb38, unsigned char);   // Names of the squad slots
SERVER_DATA(40e07430, unsigned char);   // Those of CHeroes_AI_BaseActor
SERVER_DATA(40e0747c, unsigned char);
SERVER_DATA(40d1f10c, int);             // The schedules; its first field counts the maps loaded
SERVER_DATA(40d1e100, unsigned char*);  // The nodes of the map: {?, how many, nodes}
SERVER_DATA(40d6ee48, unsigned char*);  // Global variables of the engine

inline float now() { return field<float>(data_40d6ee48, 0x0c); }
inline int most_players() { return field<int>(data_40d6ee48, 0x14); }

template <typename Answer = void, typename... Arguments>
Answer ask(void* object, int slot, Arguments... arguments) {
    return method<Answer(__fastcall*)(void*, void*, Arguments...)>(object, slot)(object, nullptr, arguments...);
}

SERVER(402f9b80, void*, __cdecl, (int index));                                   // Player by number, from 1
SERVER_DATA(40d6ee50, void*);                                                    // Engine
constexpr int CLIENT_COMMAND_ALL = 41;

inline bool is_dead(void* entity) { return field<char>(entity, LIFE) != 0; }
inline void* player_at(int index) {
    void* player = server_402f9b80(index);
    return player && rope::is_player(player) ? player : nullptr;
}
template <typename... Arguments>
void tell_all(const char* format, Arguments... arguments) {
    method<void(__cdecl*)(void*, const char*, ...)>(data_40d6ee50, CLIENT_COMMAND_ALL)(data_40d6ee50, format, arguments...);
}

inline int up(float value) {  // To the next whole number
    const int below = server::whole(value);
    return below + (value > static_cast<float>(below));
}
// The window CocoonGauge shows the life line by line: 8000 in each, ten lines at most.
struct LifeLine { int line, life, each; };
inline LifeLine life_line(int life, int most) {
    constexpr int MOST_LINES = 10;
    constexpr float LINE = 8000.0f;
    int lines = up(static_cast<float>(most) / LINE);
    if (lines > MOST_LINES) lines = MOST_LINES;
    const int each = lines > 0 && most / lines ? most / lines : 1;
    return {up(static_cast<float>(life) / static_cast<float>(each)), life % each ? life % each : each, each};
}

struct Named { const char* name; int id; };
struct Number { const char* name; int* id; };  // The number is given when the class registers.

// Schedules, tasks, conditions, activities and events of one class. The private numbers of the 1.69 start at the ones below.
constexpr int FIRST_SCHEDULE = 0xaf, FIRST_TASK = 0xfc, FIRST_CONDITION = 0x94;

// Adds them to the names of a class that is already prepared for this map, one of ours or of the 1.69.
template <int Schedules, int Tasks, int Conditions, int Activities, int Events, int Texts>
bool teach(unsigned char* space, const char* owner, int* last_event, const Named (&schedules)[Schedules], const Named (&tasks)[Tasks],
           const Named (&conditions)[Conditions], const Number (&activities)[Activities], const Number (&events)[Events], const char* const (&texts)[Texts]) {
    const auto add = [&](unsigned at, const Named* names, int count, const char* kind) {
        for (int i = 0; i < count; ++i)
            if (!server_40088730(space + at, nullptr, names[i].name, names[i].id, kind, owner)) return false;
        return true;
    };
    for (const Number& a : activities) server_40009780(a.name, *a.id = server_40002fb0(a.name));
    for (const Number& e : events) server_40071a30(e.name, *e.id = *last_event = server_401683e0(e.name));
    bool done = add(4, schedules, Schedules, "schedule") && add(0x1c, tasks, Tasks, "task");
    if (done && server_400885d0(&data_40d1c17c, nullptr) - 1000000000 < 0x100) done = add(0x34, conditions, Conditions, "condition");
    for (int i = 0; done && i < Texts; ++i) done = server_400b56f0(&data_40d1f10c, nullptr, owner, texts[i], space);
    return done;
}

class Mind {
  public:
    explicit constexpr Mind(const char* owner) : owner_(owner) {}

    template <int Schedules, int Tasks, int Conditions, int Activities, int Events, int Texts>
    void learn(const Named (&schedules)[Schedules], const Named (&tasks)[Tasks], const Named (&conditions)[Conditions], const Number (&activities)[Activities],
               const Number (&events)[Events], const char* const (&texts)[Texts]) {
        if (!begin()) return;
        loaded = teach(space_, owner_, &last_event, schedules, tasks, conditions, activities, events, texts);
    }
    template <int Events>
    void learn(const Number (&events)[Events]) {  // A class that only has events of its own
        if (!begin()) return;
        for (const Number& e : events) server_40071a30(e.name, *e.id = last_event = server_401683e0(e.name));
        loaded = true;
    }
    void* space() { return space_; }
    const char* owner() const { return owner_; }
    const char* slot_name(int id) { return server_400885a0(&data_40d1fb38, nullptr, server_400886d0(slots_, nullptr, id)); }
    bool loaded = false;
    int last_event = -1;

  private:
    bool begin() {
        if (map_ == data_40d1f10c) return false;  // The schedules are thrown away with each map.
        map_ = data_40d1f10c;
        if (!ready_) {
            ready_ = true;
            constexpr unsigned PARTS[] = {4, 0x1c, 0x34};
            for (unsigned at : PARTS) server_400885e0(space_ + at, nullptr, 0);
            server_400885e0(slots_, nullptr, 0);
        }
        server_4004ff30(space_, nullptr, owner_, &data_40d1c16c, &data_40e07430);
        server_40088620(slots_, nullptr, &data_40d1fb38, &data_40e0747c);
        return true;
    }

    const char* owner_;
    int map_ = -1;
    bool ready_ = false;
    unsigned char space_[0x4c] = {}, slots_[0x18] = {};
};

// The slots every class with a mind of its own changes.
template <Mind& mind>
struct MindSlots {
    static const char* __fastcall owner(void*, void*) { return mind.owner(); }
    static bool __fastcall loaded(void*, void*) { return mind.loaded; }
    static int __fastcall last_event(void*, void*) { return mind.last_event; }
    static void* __fastcall space(void*, void*) { return mind.space(); }
    static const char* __fastcall slot_name(void*, void*, int id) { return mind.slot_name(id); }
    static void put(entity::Table<SLOTS>& own) {
        own.set(AI_CLASS_NAME, owner);
        own.set(SCHEDULES_LOADED, loaded);
        own.set(LAST_EVENT, last_event);
        own.set(ID_SPACE, space);
        own.set(TASK_NAME, slot_name);
    }
};

inline int hidden(void* self, unsigned at) {  // The life is kept scrambled: {pointer to the value, pointer to the key}.
    return static_cast<int>(*field<unsigned*>(self, at) ^ *field<unsigned char*>(self, at + 4) * 0x01010101u);
}

SERVER(4002aa90, void*, __fastcall, (void* scrambled, void*, int value));
inline void set_health(void* self, int value) {
    constexpr int STATE_CHANGED = 140;
    constexpr unsigned SENT = 0x84;  // The copy the clients get
    server_4002aa90(static_cast<unsigned char*>(self) + HEALTH, nullptr, value);
    int& sent = field<int>(self, SENT);
    if (sent == value) return;
    ask(self, STATE_CHANGED, &sent);
    sent = value;
}

inline int any_of(int count) {
    static unsigned seed = 1;
    seed = seed * 0x343fd + 0x269ec3;
    return static_cast<int>((seed >> 16 & 0x7fff) % static_cast<unsigned>(count));
}

inline void complete_task(void* self) { ask(self, TASK_COMPLETE, 0); }
inline void play_or_complete(void* self, int activity) {
    if (ask<int>(self, SELECT_SEQUENCE, activity) != -1) server_40029f70(self, nullptr, activity);
    else complete_task(self);
}

inline void go_to(void* self, const Vector& to, float arrival) {
    constexpr int SET_GOAL = 6, FLAGS = 0x3d8;  // The flags every boss of the 1.69 uses for a place
    int goal[12];
    server_40045050(goal, nullptr, &to, -1, -1.0f, 0, FLAGS);
    void* navigator = field<void*>(self, NAVIGATOR);
    ask(navigator, SET_GOAL, static_cast<void*>(goal), 0);
    server_40088cf0(navigator, nullptr, arrival);
}

// The node of the map nearest to a place, where a monster can walk to.
inline bool nearest_node(void* self, const Vector& to, Vector* found) {
    if (!data_40d1e100) return false;
    const int count = field<int>(data_40d1e100, 4);
    void** nodes = field<void**>(data_40d1e100, 8);
    float best = 0;
    bool any = false;
    for (int i = 0; i < count; ++i) {
        if (!nodes[i]) continue;
        Vector at;
        server_400983a0(nodes[i], nullptr, &at, field<int>(self, HULL));
        const Vector way = at - to;
        const float distance = rope::dot(way, way);
        if (!any || distance < best) any = true, best = distance, *found = at;
    }
    return any;
}

// The player the map or a skill makes it attack (CTriggerAggro), until its time ends.
inline void* forced_target(void* self) {
    return now() < field<float>(self, FORCED_UNTIL) ? rope::from_handle(field<unsigned>(self, FORCED_TARGET)) : nullptr;
}
inline void forget_forced_target(void* self) {
    field<float>(self, FORCED_UNTIL) = -1.0f;
    field<unsigned>(self, FORCED_TARGET) = 0xffffffff;
}

}  // namespace npc
