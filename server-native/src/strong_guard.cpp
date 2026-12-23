// A guard that a blow does not open: after it, the monster goes back to guarding (NA 180d56320 and 180d56670).
#include "../include/npc169.h"
#include "../include/strong_guard.h"

namespace {
using namespace npc;
using namespace strong_guard;

SERVER(4039e950, void*, __fastcall, (void* self, void*, const char* name));      // CAI_ScriptBehavior: constructor
SERVER(40399f70, int, __fastcall, (void* self, void*));                          // Selects the schedule
SERVER(4039a1c0, void, __fastcall, (void* self, void*, const int* task));        // Starts a task
SERVER(403973b0, void*, __fastcall, (void* self, void*));                        // Its guard, read from npc_variations.txt
SERVER(40396ca0, void, __fastcall, (void* npc, void*, bool on));                 // The guard is up
SERVER(401d3890, void*, __cdecl, (unsigned bytes));
SERVER_DATA(40b1573c, void*);                                                    // Its virtual table
SERVER_DATA(40e05388, unsigned char);                                            // Its schedules, tasks and conditions

constexpr const char* CLASS = "CAI_ScriptBehaviorStrongGuard";
constexpr int NAME = 0, SPACE = 14, SELECT = 26, START = 28, OWNER = 33, LOADED = 67, STOPS_BLOW = 386;
constexpr int COND_GUARD_HIT = 0x186a1, GUARD_HIT = 0x186a9, ACT_GUARD_HIT = 0x55f;
constexpr unsigned BYTES = 0x208, NPC = 4, NO_GUARD = 0x204c, LAST_DAMAGE = 0x1be0;

constexpr Named SCHEDULES[] = {{"SCHED_STRONG_GUARD_HIT_TO_DURING", HIT_TO_DURING}, {"SCHED_STRONG_GUARD_START_FROM_DURING", START_FROM_DURING}};
constexpr const char* TEXTS[] = {
    "\n\tSchedule\n\t\tSCHED_STRONG_GUARD_HIT_TO_DURING\tTasks\t\tTASK_HEROES_GUARD_HIT\t0"
    "\t\tTASK_HEROES_SET_SCHEDULE_NO_INTERRUPT\tSCHEDULE:SCHED_STRONG_GUARD_START_FROM_DURING\tInterrupts\n",
    "\n\tSchedule\n\t\tSCHED_STRONG_GUARD_START_FROM_DURING\tTasks\t\tTASK_HEROES_GUARD_DURING\t0\t\tTASK_HEROES_GUARD_END\t0"
    "\tInterrupts\t\tCOND_HEROES_GUARD_HIT\n",
};

entity::Table<BEHAVIOUR_SLOTS> table;
unsigned char ids[0x4c];
int map = -1;
bool ready, learned;

void learn() {
    if (map == data_40d1f10c) return;  // The schedules are thrown away with each map.
    map = data_40d1f10c;
    constexpr unsigned PARTS[] = {4, 0x1c, 0x34};
    for (unsigned at : PARTS)
        if (!ready) server_400885e0(ids + at, nullptr, 0);
    ready = learned = true;
    server_4004ff30(ids, nullptr, CLASS, &data_40d1c16c, &data_40e05388);
    for (const Named& s : SCHEDULES) learned = learned && server_40088730(ids + PARTS[0], nullptr, s.name, s.id, "schedule", CLASS);
    for (const char* text : TEXTS) learned = learned && server_400b56f0(&data_40d1f10c, nullptr, CLASS, text, ids);
}

const char* __fastcall name(void*, void*) { return CLASS; }
void* __fastcall space(void*, void*) { return ids; }
bool __fastcall loaded(void*, void*) { return learned; }

int __fastcall select(void* self, void*) {
    void* npc = field<void*>(self, NPC);
    if (server_4002e740(npc, nullptr, server_400886d0(ids + 0x34, nullptr, COND_GUARD_HIT)) && !field<char>(npc, NO_GUARD) && server_403973b0(self, nullptr))
        return HIT_TO_DURING;
    return server_40399f70(self, nullptr);
}

void __fastcall start(void* self, void*, const int* task) {
    if (*task != GUARD_HIT) return server_4039a1c0(self, nullptr, task);
    void* npc = field<void*>(self, NPC);
    if (ask<int>(npc, SELECT_SEQUENCE, ACT_GUARD_HIT) == -1) return ask(npc, TASK_FAILED, "No guard activity!!");
    // The guard stays up unless the blow came from where it does not reach.
    server_40396ca0(npc, nullptr, true);
    if (!ask<bool>(npc, STOPS_BLOW, static_cast<unsigned char*>(npc) + LAST_DAMAGE)) server_40396ca0(npc, nullptr, false);
    server_40029f70(npc, nullptr, ACT_GUARD_HIT);
}
}  // namespace

void* strong_guard::create(const char* of) {
    auto* self = static_cast<unsigned char*>(server_401d3890(BYTES));
    if (!self) return nullptr;
    for (unsigned i = 0; i < BYTES; ++i) self[i] = 0;
    server_4039e950(self, nullptr, of);
    if (!table.entries[1]) {
        table.copy(&data_40b1573c);
        table.set(NAME, name);
        table.set(SPACE, space);
        table.set(SELECT, select);
        table.set(START, start);
        table.set(OWNER, name);
        table.set(LOADED, loaded);
    }
    *reinterpret_cast<void**>(self) = table.pointer();
    learn();
    return self;
}
