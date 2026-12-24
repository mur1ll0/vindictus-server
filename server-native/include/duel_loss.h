// The monster loses the duel of keys to the player. The NA has a condition, a schedule and a task for it
// (COND_HEROES_DUEL_LOSE_DAMAGE 0x96, SCHED_ 0xb1, TASK_ 0x100: 1805725f0, 180584000, 180589250, 180584ae0, 180587970); the 1.69
// plays the same activity with the condition of any forced activity (0x77), which nothing interrupts and no class can tell apart.
// 0x96, 0xb1 and 0x100 are private numbers of the classes in the 1.69, so each class of ours gives its own.
#pragma once
#include "npc169.h"

namespace npc {

SERVER(403babb0, void, __fastcall, (void* self, void*));  // CHeroes_AI_BaseActor: loses the duel
SERVER(4002ecb0, void, __fastcall, (void* self, void*));  // Nothing the class added interrupts the schedule

constexpr int DUEL_LOST_DAMAGE = 844;  // Virtual slot, 922 in the NA

template <int Condition, int Schedule, int Task>
struct DuelLoss {
    static constexpr int TO_IDLE = 0x77, FORCE_FLINCH = 0x81, BREAK = 0x8a, BREAK_END = 0x8b, GROGGY = 0x90, STANDS = 0x91, SCHED_GROGGY = 0xab, PLAY_ACTIVITY_TASK = 0xd2,
                         LISTENS = 835, SCENE = 0x3d, NO_INTERRUPTS = 0x93;
    static constexpr unsigned CAN_STAND = 0x21dc;
    static constexpr int PLAYED_OUT[] = {0xa2, 0xa3, 0xa4, 0xa5, 0x8b, 0x8c, 0x8d, 0x8e};  // Breaks and forced activities

    static void __fastcall lose(void* self, void*) {  // 1805725f0
        const bool forced = server_4002e740(self, nullptr, TO_IDLE);
        server_403babb0(self, nullptr);
        if (!forced) server_4002e820(self, nullptr, TO_IDLE);
        server_4002e6e0(self, nullptr, Condition);
    }

    // 180584000 asks for it after everything else, just before the attacks of the script. In the 1.69 the last question that
    // answers with a schedule and clears nothing is GROGGY, so its answer says that nothing came before.
    static int select(void* self) {
        const auto has = [self](int condition) { return server_4002e740(self, nullptr, condition); };
        if (!has(Condition) || has(GROGGY) || has(BREAK) || has(BREAK_END) || (has(STANDS) && field<bool>(self, CAN_STAND))) return server_403da840(self, nullptr);
        server_4002e6e0(self, nullptr, GROGGY);
        const int chosen = server_403da840(self, nullptr);
        server_4002e820(self, nullptr, GROGGY);
        if (chosen != SCHED_GROGGY) return chosen;
        server_4002e820(self, nullptr, Condition);
        return Schedule;
    }

    static void __fastcall interrupts(void* self, void*) {  // 180589250
        const auto in = [self](int schedule) { return server_4006fa50(self, nullptr, schedule, true); };
        if (in(Schedule)) {
            server_4002ecb0(self, nullptr);
            return server_4002ebf0(self, nullptr, FORCE_FLINCH);
        }
        server_403a4f10(self, nullptr);
        const int* task = server_400489f0(self, nullptr);
        if ((task && *task == NO_INTERRUPTS) || in(SCENE)) return;
        if (ask<bool>(self, LISTENS))
            for (int schedule : PLAYED_OUT)
                if (in(schedule)) return;
        server_4002ebf0(self, nullptr, Condition);
    }

    // After the class put its own answers: the slots it shares with them.
    static void put(entity::Table<SLOTS>& own) {
        start_ = reinterpret_cast<DoTask>(own.pointer_at(START_TASK)), run_ = reinterpret_cast<DoTask>(own.pointer_at(RUN_TASK));
        own.set(START_TASK, start);
        own.set(RUN_TASK, run);
        own.set(DUEL_LOST_DAMAGE, lose);
    }

  private:
    using DoTask = void(__fastcall*)(void*, void*, const int*);
    static constexpr int PLAY[2] = {PLAY_ACTIVITY_TASK, 0};  // Task 0x100 is this one with other interrupts.
    static void __fastcall start(void* self, void*, const int* task) { *task == Task ? server_403cc780(self, nullptr, PLAY) : start_(self, nullptr, task); }
    static void __fastcall run(void* self, void*, const int* task) { *task == Task ? server_403d43c0(self, nullptr, PLAY) : run_(self, nullptr, task); }
    static inline DoTask start_, run_;
};

}  // namespace npc
