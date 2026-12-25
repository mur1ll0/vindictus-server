// The status effects of the enchant scrolls of the artifacts (artifact_effects.cpp) in the patched DLL, made by their names and
// walked by the containers of the game. Part of entities.cpp, after bubble_prison.h (StandIns) and arcana.h (made_effect).
#pragma once
#include <map>
#include <string>
#include <vector>

namespace enchanted {
static std::map<std::string, float> numbers;
static std::map<std::string, std::string> texts;
static std::vector<std::string> given;
static std::vector<float> stamina;
static std::map<int, int> added;
static float carried;       // total_recovery_sp of the values the effect came with
static bool has_values, checks_attack;
static int rolled, rolls;
static unsigned char values;

static double __fastcall number(void*, void*, const char* name, float other) { return numbers.count(name) ? numbers[name] : other; }
static const char* __fastcall text(void*, void*, const char* name, const char* other) { return texts.count(name) ? texts[name].c_str() : other; }
static void* __fastcall owner(void*, void*, int) { return the_player; }
static void* __fastcall values_of(void*, void*) { return has_values ? &values : nullptr; }
static float __fastcall value_of(void*, void*, const char* name, float other) { return std::strcmp(name, "total_recovery_sp") ? other : carried; }
static int __fastcall sheet(void*, void*, int stat) { return stat == 15 ? 2000 : 0; }
static int __fastcall more(void*, void*, int stat) { return added.count(stat) ? added[stat] : 0; }
static void __fastcall add(void*, void*, int stat, int value) { added[stat] += value; }
static bool __cdecl by_attack() { return checks_attack; }
static const char* __fastcall name_of_attack(const char** kept, void*) { return *kept ? *kept : ""; }
static int __cdecl roll(int least, int most) { return ++rolls, least == 1 && most == 10000 ? rolled : 99999; }
static int __fastcall give(void* on, void*, const char* name, int level, void* by, int later, int last) {
    given.push_back(std::string(name) + " " + std::to_string(level) + (on == the_player && by == the_player && later == 1 && !last ? "" : " ?"));
    return 0;
}
static void __fastcall give_stamina(void*, void*, float amount, bool shown) { stamina.push_back(shown ? amount : -1.0f); }

// A container of the game with one group for each effect.
struct Container {
    unsigned char raw[0x40] = {}, nodes[4 * 0x14] = {}, groups[4][0x80] = {};
    void* lists[4][1] = {};
    int count = 0;
    Container() { *reinterpret_cast<void**>(raw + 0x0c) = nodes, *reinterpret_cast<unsigned short*>(raw + 0x18) = 0xffff; }
    void put(void* effect) {
        unsigned char* node = nodes + count * 0x14;
        *reinterpret_cast<void**>(node) = groups[count], *reinterpret_cast<unsigned short*>(node + 0x12) = 0xffff;
        *reinterpret_cast<unsigned short*>(count ? node - 0x14 + 0x12 : raw + 0x18) = static_cast<unsigned short>(count);
        lists[count][0] = effect;
        *reinterpret_cast<void***>(groups[count] + 0x58) = lists[count], *reinterpret_cast<int*>(groups[count] + 0x64) = 1;
        ++count;
    }
};
struct Life {  // {pointer to the value, pointer to the key}
    int value;
    unsigned char key;
    void set(unsigned char* entity, unsigned at_, int life) {
        key = 0x5a, value = life ^ 0x5a5a5a5a;
        *reinterpret_cast<void**>(entity + at_) = &value, *reinterpret_cast<void**>(entity + at_ + 4) = &key;
    }
};
}  // namespace enchanted

static void artifact_effects() {
    using namespace enchanted;
    // The game calls seven methods of an effect: none of ours may leave one out.
    for (const char* name : {"tie_up", "arcana_infighter", "freeze_player", "bubble_prison", "polymorph_csf", "use_artifact_item_invoker", "stat_percent_adder", "vampiric_sp_aura", "total_damage_by_health_modify"}) {
        void* made = absorbed::made_effect(name);
        check(made != nullptr, name);
        if (!made) return;
        check((*static_cast<void***>(made))[6] == at<void*>(0x404f5810), "the method for a death is the one of every effect"), run_effect(made, 6);
    }
    const StandIn answers[] = {
        {0x404f58e0, reinterpret_cast<void*>(enchanted::owner)}, {0x404f5930, reinterpret_cast<void*>(enchanted::owner)}, {0x404f6ac0, reinterpret_cast<void*>(enchanted::number)},
        {0x404f5c50, reinterpret_cast<void*>(enchanted::text)}, {0x404f6e10, reinterpret_cast<void*>(values_of)}, {0x408b56b0, reinterpret_cast<void*>(value_of)},
        {0x405329b0, reinterpret_cast<void*>(sheet)}, {0x405329a0, reinterpret_cast<void*>(enchanted::more)}, {0x40550710, reinterpret_cast<void*>(enchanted::add)},
        {0x408b3a70, reinterpret_cast<void*>(by_attack)}, {0x408bcca0, reinterpret_cast<void*>(name_of_attack)},  // Another test answers the last one
    };
    StandIns kept(answers);
    void* const old_player = the_player;
    static void *methods[700], *monster_methods[700];
    static unsigned char memory[0x8000], monster[0x400];
    for (auto& m : methods) m = reinterpret_cast<void*>(nothing);
    for (auto& m : monster_methods) m = reinterpret_cast<void*>(traced::no);
    monster_methods[82] = reinterpret_cast<void*>(traced::yes);
    methods[224] = reinterpret_cast<void*>(give), methods[607] = reinterpret_cast<void*>(give_stamina);
    *reinterpret_cast<void***>(memory) = methods, *reinterpret_cast<void***>(monster) = monster_methods;
    the_player = memory;
    void** const random = at<void**>(0x40a372dc);
    void* const old_random = *random;
    DWORD old;
    VirtualProtect(random, 4, PAGE_READWRITE, &old), *random = reinterpret_cast<void*>(roll);
    float& time = *reinterpret_cast<float*>(globals + 0x0c);
    const float old_time = time;

    // --- An artifact is used ---
    const auto use = [&](float cooltime) { return given.clear(), at<bool(__fastcall*)(void*, void*, float)>(0x4053bf20)(memory, nullptr, cooltime); };
    void *always = absorbed::made_effect("use_artifact_item_invoker"), *often = absorbed::made_effect("use_artifact_item_invoker");
    Container items, potions, blows;
    texts = {{"status_type", "enchant_buff_fading"}, {"probability", "10000"}}, numbers = {{"level", 1.0f}}, run_effect(always, 1);
    texts["probability"] = "3000;40", numbers["level"] = 2, run_effect(often, 1);
    items.put(often), potions.put(always);
    *reinterpret_cast<void**>(memory + 0x29ec) = &items, *reinterpret_cast<void**>(memory + 0x29f0) = &potions;
    rolled = 3000, time = 100;
    check(!use(5) && given.empty(), "no artifact, nothing");
    *reinterpret_cast<int*>(memory + 0x39d8) = 77;
    check(use(-1) && given.empty() && !rolls, "asking whether it can be used is not using it");
    check(use(5) && given == std::vector<std::string>{"enchant_buff_fading 2", "enchant_buff_fading 1"}, "each effect once, in both containers");
    time = 139, check(use(5) && given.size() == 1, "one still waits its 40 s");
    time = 140, rolled = 3001, check(use(0) && given.size() == 1, "out of the chance");
    rolled = 3000, check(use(0) && given.size() == 2, "what failed does not wait");
    texts.erase("probability"), run_effect(often, 1), rolled = 1, check(use(5) && given.size() == 1, "no chance without a probability");

    // --- Part of a stat more ---
    void* percent = absorbed::made_effect("stat_percent_adder");
    texts["stat_name"] = "ATK_Absolute", numbers["stat_value"] = 0.05f, added = {{15, 200}};
    run_effect(percent, 1), check(added[15] == 310, "5% of the stat and of what was added to it");
    added[15] += 50, run_effect(percent, 3), check(added[15] == 250, "what it added goes away, no more");
    texts["stat_name"] = "no_such_stat", run_effect(percent, 1), run_effect(percent, 3), check(added.size() == 1 && added[15] == 250, "a stat the game does not know");

    // --- Stamina for each blow ---
    void *thief = absorbed::made_effect("vampiric_sp_aura"), *weak = absorbed::made_effect("total_damage_by_health_modify");
    static unsigned char damage[0x140];
    float& amount = *reinterpret_cast<float*>(damage + 0x30);
    static Life life, most;
    life.set(monster, 0x90, 1000), most.set(monster, 0x88, 1000);
    const auto hit = [&](float with) { return stamina.clear(), amount = with, at<void(__fastcall*)(void*, void*, void*, void*)>(0x404fe3d0)(&blows, nullptr, damage, monster), amount; };
    numbers = {{"vampiric_ratio", 1.0f}, {"max_recovery_sp", 30.0f}, {"max_recovery_sp_total", 200.0f}}, run_effect(thief, 1);
    blows.put(thief);
    hit(100000), check(stamina.size() == 1 && near_to(stamina[0], 10), "1 of 10000 of the damage");
    hit(50), check(stamina.size() == 1 && stamina[0] == 1, "one at least");
    hit(9000000), check(stamina.size() == 1 && stamina[0] == 30, "30 at most in a blow");
    for (int i = 0; i < 6; ++i) hit(9000000);
    check(stamina.size() == 1 && near_to(stamina[0], 9), "the last blow gives what is left of the 200");
    hit(9000000), check(stamina.empty(), "and then nothing");
    // The NA (180afb6d0) asks the values for total_recovery_sp with -1 for an answer, never the total of the row. The invoker of the
    // artifacts brings no values, so the total of the row counts there.
    has_values = true, carried = 40, run_effect(thief, 1);
    hit(9000000), hit(9000000), check(stamina.size() == 1 && near_to(stamina[0], 10), "the total of the values it came with comes first");
    hit(9000000), check(stamina.empty(), "and ends too");
    carried = -1, run_effect(thief, 1);
    for (int i = 0; i < 9; ++i) hit(9000000);
    check(stamina.size() == 1 && stamina[0] == 30, "without a limit when the values it came with have none");
    monster[0x9c] = 1, hit(9000000), check(stamina.empty(), "not from the dead"), monster[0x9c] = 0;
    *reinterpret_cast<unsigned*>(monster + 0xb4) = 0x20000, hit(9000000), check(stamina.empty(), "nor from one that cannot be hurt"), *reinterpret_cast<unsigned*>(monster + 0xb4) = 0;
    *reinterpret_cast<const char**>(damage + 0x60) = "x_super_power_attack_y";
    hit(9000000), check(stamina.size() == 1, "the strongest attack counts in the ordinary game");
    checks_attack = true, hit(9000000), check(stamina.empty(), "and not where the game asks for it"), checks_attack = false;

    // --- More damage the less life is left ---
    numbers = {{"damage_rate1", 9.0f}, {"damage_rate2", 7.9f}}, run_effect(weak, 1), blows.put(weak);
    check(near_to(hit(8900), 9000), "whole life");
    life.set(monster, 0x90, 500), check(near_to(hit(8400), 9000), "half of it");
    numbers = {{"damage_rate1", 5.4f}, {"damage_rate2", 4.3f}}, run_effect(weak, 1);
    life.set(monster, 0x90, 0), check(near_to(hit(4300), 5400), "almost dead, the stronger scroll");
    most.set(monster, 0x88, 0), check(near_to(hit(5300), 5400), "one without life counts as whole");
    monster_methods[82] = reinterpret_cast<void*>(traced::no), check(hit(5300) == 5300, "only on monsters");
    monster_methods[82] = reinterpret_cast<void*>(traced::yes), most.set(monster, 0x88, 1000);
    numbers = {{"vampiric_ratio", 10.0f}}, has_values = false, run_effect(thief, 1), hit(43000);
    check(stamina.size() == 1 && near_to(stamina[0], 54), "stamina comes after the damage every effect changed");

    *random = old_random, VirtualProtect(random, 4, old, &old);
    time = old_time, the_player = old_player;
}
