// The bosses of the NA lose a duel of keys: the condition, the schedule, its interrupts and its task, over the functions of the DLL.
// Runs before the other tests of the bosses, which answer these functions of the DLL themselves.
#include "../include/aessidhe.h"
#include "../include/arcana.h"
#include "../include/dullahan.h"
#include "../include/eochaid.h"
#include "../include/habitant.h"
#include "../include/rupacitus.h"

namespace lost_duel {
static int script_says, ended, wanted, sequence_found, moved, completed;
static bool ended_as, is_over;
static const char* why;
static int __fastcall script(void*, void*) { return script_says; }
static void __fastcall end(void*, void*, bool won) { ++ended, ended_as = won; }
static void __fastcall want(void*, void*, int activity) { wanted = activity; }
static int __fastcall find(void*, void*, int) { return sequence_found; }
static void __fastcall fail(void*, void*, const char* reason) { why = reason; }
static void __fastcall move(void*, void*, int, int) { ++moved; }
static bool __fastcall over(void*, void*) { return is_over; }
static void __fastcall complete(void*, void*, int) { ++completed; }
static bool __fastcall listens(void*, void*) { return true; }
static void* __fastcall unbuilt(void* self, void*) { return self; }

struct Mask {
    int words[8];
    bool operator==(const Mask& other) const { return !std::memcmp(words, other.words, sizeof(words)); }
    bool has(const Mask& one) const {
        for (int i = 0; i < 8; ++i)
            if ((words[i] & one.words[i]) != one.words[i]) return false;
        return true;
    }
};

static void lose(const char* name, const char* schedule_name, int condition, int schedule, int task) {
    std::printf("%s loses the duel\n", name);
    unsigned char* raw = create(name);
    if (!raw) return;
    void** const table = *reinterpret_cast<void***>(raw);
    const struct { int slot; void* function; } slots[] = {
        {758, reinterpret_cast<void*>(script)}, {835, reinterpret_cast<void*>(listens)}, {841, reinterpret_cast<void*>(end)}, {npc::SELECT_SEQUENCE, reinterpret_cast<void*>(find)},
        {npc::TASK_FAILED, reinterpret_cast<void*>(fail)}, {npc::AUTO_MOVEMENT, reinterpret_cast<void*>(move)}, {npc::IS_ACTIVITY_FINISHED, reinterpret_cast<void*>(over)},
        {npc::TASK_COMPLETE, reinterpret_cast<void*>(complete)},
    };
    constexpr int COUNT = sizeof(slots) / sizeof(slots[0]);
    void* before[COUNT];
    for (int i = 0; i < COUNT; ++i) before[i] = table[slots[i].slot], table[slots[i].slot] = slots[i].function;
    unsigned char set_activity[5];
    std::memcpy(set_activity, at<void*>(0x40029f70), 5);
    answer(0x40029f70, reinterpret_cast<void*>(want));

    auto has = [&](int one) { return at<bool(__fastcall*)(void*, void*, int)>(0x4002e740)(raw, nullptr, one); };
    auto set = [&](int one) { at<void(__fastcall*)(void*, void*, int)>(0x4002e6e0)(raw, nullptr, one); };
    auto clear = [&](int one) { at<void(__fastcall*)(void*, void*, int)>(0x4002e820)(raw, nullptr, one); };
    auto call = [&](int slot) { method<void(__fastcall*)(void*, void*)>(raw, slot)(raw, nullptr); };
    auto choose = [&] { return method<int(__fastcall*)(void*, void*)>(raw, npc::SELECT_SCHEDULE)(raw, nullptr); };
    auto do_task = [&](int slot) { const int both[] = {task, 0}; method<void(__fastcall*)(void*, void*, const int*)>(raw, slot)(raw, nullptr, both); };
    auto& mask = *reinterpret_cast<Mask*>(raw + 0xc94);
    auto bit = [&](int one) { mask = {}; at<void(__fastcall*)(void*, void*, int)>(0x4002ebf0)(raw, nullptr, one); return mask; };
    int& state = *reinterpret_cast<int*>(raw + 0xcf8);
    const int state_before = state;
    state = 1, raw[0x208] = 1, script_says = -1, ended = 0;

    // Losing
    *reinterpret_cast<float*>(raw + 0x434) = 0.5f;
    set(0x82), set(0x83), call(844);
    const int lost = at<int(__cdecl*)(const char*)>(0x40002fb0)("ACT_HEROES_DUEL_LOSE_DAMAGE");
    check(has(condition) && !has(0x77) && !has(0x82) && !has(0x83), "the condition is its own, not the one of any forced activity");
    check(lost > 0 && *reinterpret_cast<int*>(raw + 0x1d4c) == lost && *reinterpret_cast<float*>(raw + 0x434) == 1.0f && ended == 1 && !ended_as, "what the 1.69 does goes on");
    set(0x77), call(844), check(has(0x77) && has(condition), "an activity already forced is not forgotten"), clear(0x77);

    // The order of the choice
    script_says = 0x67, check(choose() == 0x67 && has(condition) && !has(0x90), "what comes before is chosen before"), script_says = -1;
    set(0x90), check(choose() == 0xab && has(condition), "groggy, he falls first"), clear(0x90);
    set(0x8b), check(choose() == 0xa5 && has(condition) && !has(0x90), "nor does it take the place of a break"), clear(0x8b);
    check(choose() == schedule && !has(condition) && !has(0x90), "then he loses, once");

    // What interrupts
    const int other[13] = {};
    const Mask flinch = bit(0x81), own = bit(condition), any = bit(0x7e);
    void* current = nullptr;
    for (auto* one = *reinterpret_cast<unsigned char**>(at<unsigned char*>(0x40d1f10c) + 4); one; one = *reinterpret_cast<unsigned char**>(one + 0x30))
        if (!std::strcmp(*reinterpret_cast<char**>(one + 0x2c), schedule_name)) current = one;
    check(current && *reinterpret_cast<int*>(static_cast<unsigned char*>(current) + 8) == 1 && *reinterpret_cast<Mask*>(static_cast<unsigned char*>(current) + 0xc) == flinch, "a schedule of one task, that only a forced flinch interrupts");
    auto interrupts_in = [&](const void* running, int id) {
        *reinterpret_cast<const void**>(raw + 0xc3c) = running, *reinterpret_cast<int*>(raw + 0xc40) = id, *reinterpret_cast<int*>(raw + 0xc44) = 0, mask = {};
        call(npc::INTERRUPTS);
        return mask;
    };
    if (current) {
        const Mask losing = interrupts_in(current, *static_cast<int*>(current));
        check(losing.has(flinch) && !losing.has(own) && !losing.has(any), "losing, only the flinch");
    }
    check(interrupts_in(other, 0).has(own), "at any other time the duel interrupts");
    check(!interrupts_in(other, 1000000000 + 0x8e).has(own) && !interrupts_in(other, 1000000000 + 0x3d).has(own), "but no forced activity and no scene");
    *reinterpret_cast<void**>(raw + 0xc3c) = nullptr, *reinterpret_cast<int*>(raw + 0xc40) = 0, mask = {};

    // The task
    sequence_found = 5, wanted = 0, why = nullptr, do_task(npc::START_TASK), check(wanted == lost && !why, "plays the activity of the duel");
    sequence_found = -1, wanted = 0, do_task(npc::START_TASK), check(!wanted && why && !std::strcmp(why, "No Custom activity!!"), "or says it has none");
    moved = completed = 0, is_over = false, raw[0x1d44] = 1, do_task(npc::RUN_TASK), check(moved == 1 && !completed, "goes with the animation");
    is_over = true, do_task(npc::RUN_TASK), check(moved == 2 && completed == 1, "to its end");

    if (!std::strcmp(name, "npc_aessidhe")) {
        for (int one : {aessidhe::COND_SUCCESS, aessidhe::COND_FAIL}) set(one);
        call(844), check(choose() == schedule && !has(aessidhe::COND_SUCCESS) && !has(aessidhe::COND_FAIL), "to lose the duel forgets the end of the void");
        set(aessidhe::COND_FAIL), check(choose() == aessidhe::VACUUM_FAIL, "which otherwise comes");
    }
    state = state_before;
    for (int i = 0; i < COUNT; ++i) table[slots[i].slot] = before[i];
    std::memcpy(at<void*>(0x40029f70), set_activity, 5);
    std::fflush(stdout);
}
}  // namespace lost_duel

static void duels_lost() {
    unsigned char constructor[5];  // Of CHeroes_AI_BaseActor, on which Arcana is built: needs a whole game.
    std::memcpy(constructor, at<void*>(0x403dc340), 5);
    answer(0x403dc340, reinterpret_cast<void*>(lost_duel::unbuilt));
    lost_duel::lose("npc_aessidhe", "SCHED_AESSIDHE_DUEL_LOSE_DAMAGE", aessidhe::COND_DUEL_LOSS, aessidhe::DUEL_LOSS, aessidhe::DO_DUEL_LOSS);
    lost_duel::lose("npc_arcana", "SCHED_ARCANA_DUEL_LOSE_DAMAGE", arcana::COND_DUEL_LOSS, arcana::DUEL_LOSS, arcana::DO_DUEL_LOSS);
    lost_duel::lose("npc_dullahan", "SCHED_DULLAHAN_DUEL_LOSE_DAMAGE", dullahan::COND_DUEL_LOSS, dullahan::DUEL_LOSS, dullahan::DO_DUEL_LOSS);
    lost_duel::lose("npc_eochaid", "SCHED_EOCHAID_DUEL_LOSE_DAMAGE", eochaid::COND_DUEL_LOSS, eochaid::DUEL_LOSS, eochaid::DO_DUEL_LOSS);
    lost_duel::lose("npc_habitant", "SCHED_HABITANT_DUEL_LOSE_DAMAGE", habitant::COND_DUEL_LOSS, habitant::DUEL_LOSS, habitant::DO_DUEL_LOSS);
    lost_duel::lose("npc_rupacitus", "SCHED_RUPACITUS_DUEL_LOSE_DAMAGE", rupacitus::COND_DUEL_LOSS, rupacitus::DUEL_LOSS, rupacitus::DO_DUEL_LOSS);
    std::memcpy(at<void*>(0x403dc340), constructor, 5);
}
