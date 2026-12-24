// Spineslash of the Miri (miri_dragon_trace.cpp) in the patched DLL: the marks her blows leave, the explosions of a guard and the
// stamina they give back. Part of entities.cpp, after bubble_prison.h (StandIns).
#pragma once
#include <string>
#include <vector>

namespace traced {
struct Blast { Vec at; float radius, amount; int type; bool to_enemies; std::string attack; };
static std::vector<Blast> blasts;
static std::vector<std::string> given;
static std::vector<float> turns;
static std::string shown, heard, attack;
static int rank, marks, stamina, most, blows;
constexpr int blast_size = 0x140;

static int __fastcall rank_of(void*, void*, const char* skill) { return std::strcmp(skill, "skill_miri_dragon_mark") ? 0 : rank; }
static int __fastcall find(void*, void*, const char* name, int level) { return !std::strcmp(name, "dragon_trace") && level == -1 && marks ? 5 : -1; }
static int __fastcall level_at(void* effects, void*, int at) { return effects == &marks && at == 5 ? marks : -1; }
static int __fastcall add(void*, void*, const char* name, int level, void* by, int, int, int) {
    given.push_back(std::string(name) + " " + std::to_string(level) + (by == the_player ? "" : " ?"));
    if (!std::strcmp(name, "dragon_trace")) marks = level;
    return 0;
}
static void __fastcall remove(void*, void*, int at, int) { if (at == 5) marks = 0; }
static int __fastcall stamina_of(void*, void*) { return stamina; }
static int __fastcall most_stamina(void*, void*) { return most; }
static void __fastcall set_stamina(void*, void*, int value) { stamina = value; }
static void* __cdecl effect(void** made, const char* name, void*, bool) { return shown += std::string(name) + ";", *made = nullptr, made; }
static void* __cdecl effect_turned(void** made, const char* name, void*, const Vec*, const Vec* angles, bool) {
    return shown += std::string(name) + ";", turns.push_back(angles->x), *made = nullptr, made;
}
static void __fastcall sound(void*, void*, const char* name, float, float*) { heard += std::string(name) + ";"; }
static void __fastcall attack_name(void*, void*, const char* name) { attack = name ? name : ""; }
static void* __cdecl around(int*, unsigned char* damage, const Vec* at_, float radius, void* from, unsigned char* rules, void* spared, unsigned mask) {
    const bool enemies = from == the_player && !spared && !mask && !rules[0] && !rules[1] && rules[2] && rules[3] && !rules[4] && rules[10] && rules[11] && !rules[0x28] && rules[0x29] && rules[0x2e];
    blasts.push_back({*at_, radius, *reinterpret_cast<float*>(damage + 0x30), *reinterpret_cast<int*>(damage + 0x3c), enemies, attack});
    return nullptr;
}
static double __fastcall middle(void*, void*, float least, float top) { return (least + top) / 2; }
static bool __fastcall yes(void*, void*) { return true; }
static bool __fastcall no(void*, void*) { return false; }

// The functions of the 1.69 behind ours need a loaded map: what they call first is answered while the test runs.
static void __fastcall ordinary_blow(void*, void*, void*, void*) { ++blows; }
}  // namespace traced

static void miri_dragon_trace() {
    using namespace traced;
    const StandIn answers[] = {
        {0x40532a00, reinterpret_cast<void*>(rank_of)}, {0x404fdf40, reinterpret_cast<void*>(level_at)}, {0x400eda60, reinterpret_cast<void*>(stamina_of)},
        {0x4073e210, reinterpret_cast<void*>(traced::effect)}, {0x4073da50, reinterpret_cast<void*>(effect_turned)}, {0x40758f60, reinterpret_cast<void*>(traced::sound)},
        {0x40767820, reinterpret_cast<void*>(traced::around)}, {0x402c98b0, reinterpret_cast<void*>(traced::attack_name)}, {0x404ff680, reinterpret_cast<void*>(traced::add)}, {0x407de1b0, reinterpret_cast<void*>(nothing)},
        // What the four functions ours stand on call first
        {0x400eaf10, reinterpret_cast<void*>(ordinary_blow)}, {0x404fe3d0, reinterpret_cast<void*>(ordinary_blow)},
        {0x4072a3c0, reinterpret_cast<void*>(nothing)}, {0x4054e240, reinterpret_cast<void*>(nothing_c)},
        {0x400fd1b0, reinterpret_cast<void*>(nothing)}, {0x40993f57, reinterpret_cast<void*>(nothing)}, {0x4071ae70, reinterpret_cast<void*>(nothing_4)},
        {0x407fc380, reinterpret_cast<void*>(nothing)},
    };
    StandIns kept(answers);
    void* const old_player = the_player;
    static void* methods[700];
    static unsigned char memory[0x8000], monster_memory[0x400], no_damage[blast_size];
    static void* monster_methods[700];
    for (auto& m : methods) m = reinterpret_cast<void*>(nothing);
    for (auto& m : monster_methods) m = reinterpret_cast<void*>(no);
    unsigned char* player = memory;
    void* monster = monster_memory;
    *reinterpret_cast<void**>(player) = methods, *reinterpret_cast<void**>(monster) = monster_methods;
    the_player = player;
    monster_methods[82] = reinterpret_cast<void*>(yes), monster_methods[2] = reinterpret_cast<void*>(handle_at);
    methods[2] = reinterpret_cast<void*>(handle_at), methods[18] = reinterpret_cast<void*>(position_of), methods[19] = reinterpret_cast<void*>(angles_of), methods[99] = reinterpret_cast<void*>(is_the_player);
    methods[224] = at<void*>(0x40532f70), methods[98] = reinterpret_cast<void*>(no), methods[226] = reinterpret_cast<void*>(traced::find), methods[228] = reinterpret_cast<void*>(traced::remove);
    methods[402] = reinterpret_cast<void*>(traced::set_stamina), methods[617] = reinterpret_cast<void*>(most_stamina);
    methods[626] = reinterpret_cast<void*>(ordinary_blow);
    *reinterpret_cast<int**>(player + 0x2878) = &marks, *reinterpret_cast<int*>(player + 0x1400) = 11;
    static void* random_methods[] = {nullptr, reinterpret_cast<void*>(middle)};
    static void* random_object[] = {random_methods};
    void* const old_random = *at<void**>(0x40d6ee68);
    *at<void**>(0x40d6ee68) = random_object;
    placed = 0, place(player, 45, {1000, 2000, 300}), place(monster, 46, {1100, 2000, 300});
    player_angles = {};
    float& now = *reinterpret_cast<float*>(globals + 0x0c);
    now = 50, rank = 1, most = 167, stamina = 20;

    const auto say = [&](const char* options) {
        const anim_event::Event said = {0x39, options};
        return (*at<int(__fastcall**)(void*, void*, const void*)>(0x40b9af40))(player, nullptr, &said) != 0;
    };
    const auto hit = [&](void* who) { at<void(__fastcall*)(void*, void*, void*, void*)>(0x40560a70)(player, nullptr, no_damage, who); };
    const auto guard = [&] { method<int(__fastcall*)(void*, void*, const char*, int, void*, int, int)>(player, 224)(player, nullptr, "resound_stamina", 1, player, 0, 0); };
    const auto think = [&] { at<void(__fastcall*)(void*, void*)>(0x40554a70)(player, nullptr); };
    const auto animation = [&] { at<void(__fastcall*)(void*, void*, int)>(0x405397b0)(player, nullptr, 3); };
    const auto last = [&] { return given.empty() ? std::string() : given.back(); };

    check(!say("visible") && !say("SET_DRAGON_TRACE_ATTACK") && !say("SET_DRAGON_TRACE_ATTACK_X 1"), "the other events go on to the weapon");
    hit(monster), check(!marks && given.empty(), "an ordinary blow leaves no mark");
    check(say("SET_DRAGON_TRACE_ATTACK 1"), "the event is hers");
    hit(nullptr), monster_memory[0x9c] = 1, hit(monster), monster_memory[0x9c] = 0;
    check(!marks, "nobody and the dead give no mark");
    hit(monster), check(marks == 1 && last() == "dragon_trace 1" && shown == "effects/player/miri/gain_dragon_trace.efx;", "the first mark");
    hit(monster), check(marks == 1, "one mark for each attack");
    say("SET_DRAGON_TRACE_ATTACK 1"), say("SET_DRAGON_TRACE_ATTACK 0"), hit(monster), check(marks == 1, "the attack is over");
    say("SET_DRAGON_TRACE_ATTACK 1"), animation(), hit(monster), check(marks == 1, "another animation begins");
    for (int i = 0; i < 4; ++i) say("SET_DRAGON_TRACE_ATTACK 1"), hit(monster);
    check(marks == 3 && last() == "dragon_trace 3" && given.size() == 3, "three marks at most");
    rank = 0, marks = 1, given.clear(), say("SET_DRAGON_TRACE_ATTACK 1"), hit(monster), check(marks == 1 && given.empty(), "not without the skill");
    rank = 1, *reinterpret_cast<int*>(player + 0x1400) = 10;
    check(!say("SET_DRAGON_TRACE_ATTACK 1"), "nor another class");
    guard(), check(marks == 1, "whose guard releases nothing");
    *reinterpret_cast<int*>(player + 0x1400) = 11;

    marks = 3, shown.clear(), given.clear();
    guard(), check(!marks && given.size() == 1 && blasts.empty() && stamina == 20, "the guard takes the marks");
    think(), check(blasts.empty(), "the explosions wait");
    now = 50.1f, think(), check(blasts.size() == 1 && stamina == 50, "the first explosion gives stamina");
    think(), check(blasts.size() == 1, "only once");
    now = 50.2f, think(), now = 50.3f, think(), check(blasts.size() == 3 && stamina == 110, "one every 0.1 s");
    now = 50.4f, think(), now = 50.5f, think(), now = 60, think();
    check(blasts.size() == 5 && stamina == 167, "five for three marks, up to the most stamina");
    bool good = !blasts.empty();
    for (const Blast& b : blasts) good &= b.radius == 160 && b.amount == 1 && b.type == 2 && b.to_enemies && b.attack == "miri_dragon_trace_attack" && near_to(b.at.x, 1020) && near_to(b.at.y, 2000) && near_to(b.at.z, 362.5f);
    check(good, "where and how each one hurts");
    check(turns.size() == 5 && heard.find("Player.miri.resound.attack;") == 0 && shown.find("effects/player/miri/dragon_trace_explosion.efx;") == 0, "what is seen and heard");
    guard(), now = 70, think(), check(blasts.size() == 5, "a guard without marks");

    marks = 1, stamina = 0, blasts.clear(), shown.clear(), player[0x3ac8] = 1;
    guard(), now = 80, think(), check(blasts.size() == 3 && stamina == 90 && shown.find("dragon_trace_explosion_knight.efx") != std::string::npos, "three for one mark, as a Dragon Knight");
    marks = 2, stamina = 0, blasts.clear(), guard(), now = 90, think(), check(blasts.size() == 4 && stamina == 120, "four for two");
    marks = 2, blasts.clear(), guard(), *reinterpret_cast<unsigned*>(player + 0x358) += 1u << 14, now = 100, think();
    check(blasts.empty(), "the player of the next stage begins again");
    check(blows > 0, "the functions of the 1.69 still run");

    *at<void**>(0x40d6ee68) = old_random;
    the_player = old_player;
    placed = 0;
}
