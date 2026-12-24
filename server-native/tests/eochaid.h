// The Eochaid (eochaid.cpp) and the weapon lent for some seconds (sub_weapon_time.cpp) in the patched DLL. Part of entities.cpp.
#pragma once
#include "../include/eochaid.h"

namespace dragon {
static const char* MODES[] = {"mode_attack_lv1", "mode_change_lv1", "mode_pm_lv1", "mode_pm_lv2", "mode_climb_start"};
static const char* mode = MODES[0];
static const char* __fastcall mode_now(void*, void*) { return mode; }
static const char* __fastcall mode_named(void*, void*, const char* name) {
    for (const char* known : MODES)
        if (!std::strcmp(known, name)) return known;
    return nullptr;
}
static int left;
static void __fastcall leave_mode(void*, void*, int condition) { left += condition == 100000; }
static void __fastcall enter_mode(void*, void*, const char* name) { mode = mode_named(nullptr, nullptr, name); }
static void* in_hand;
static void* __fastcall hand_weapon(void*, void*) { return in_hand; }
static void* __fastcall weapon_at(void*, void*, int) { return in_hand; }
static bool __fastcall weak_part(void*, void*, int hitbox) { return hitbox == 12; }
static int struck;
static void __fastcall strike(void*, void*, unsigned char* damage, const Vec*, int* trace) { struck += *reinterpret_cast<float*>(damage + 0x30) == 1.0f && !trace[17]; }
static const char* attack = "hookshot";
static const char* __fastcall text_of(void*, void*) { return attack; }
static const char* __fastcall item_of(const char* item, void*) { return item; }
static bool __fastcall yes(void*, void*) { return true; }
static int point[19];
static int* __fastcall the_point(void*, void*) { return point; }
static std::string failed;
static void __fastcall fail(void*, void*, const char* why) { failed = why; }
static bool over;
static bool __fastcall is_over(void*, void*) { return over; }
static int last_task;
static void __fastcall base_task(void*, void*, const int* task) { last_task = *task; }
static std::string sent;
static void __cdecl send(void*, void*, const char* format, ...) {
    char line[200];
    va_list words;
    va_start(words, format);
    vsprintf_s(line, format, words);
    va_end(words);
    sent += std::string(line) + ";";
}
static int __fastcall attachments(void*, void*, const char* name) { return !std::strcmp(name, "player_ladder_01") ? 1 : !std::strcmp(name, "player_ladder_02") ? 2 : !std::strcmp(name, "pm_neck") ? 3 : -1; }
static bool __fastcall attachment(void*, void*, int which, Vec* at, Vec* angles) { return *at = {which == 2 ? 100.0f : 900.0f, 0, 50}, *angles = {10, 20, 30}, true; }
static int __fastcall bone_named(void*, void*, const char* name) { return !std::strcmp(name, "ValveBiped.Bip01_Pelvis") ? 5 : 6; }
static void __fastcall bone_place(void*, void*, int bone, Vec* at, Vec* angles) { *at = bone == 5 ? Vec{10, 20, 500} : Vec{0, 0, 40}, *angles = {}; }
static std::string parents;
static void __fastcall set_parent(void* child, void*, void* parent, int at, int) { parents += std::string(child == the_player ? "player " : "parasite ") + (parent ? std::to_string(at) : "free") + ";"; }
static std::string acted, given;
static bool __fastcall act(void*, void*, const char* name, int, bool) { return acted = name, true; }
static void __fastcall give_status(void*, void*, const char* name, int, void*, int, int) { given = name; }
static Vec moved_to;
static void __fastcall move_to(void* what, void*, const Vec* at) {
    moved_to = *at;
    for (auto& place : places)
        if (place.entity == what) place.at = *at;
}
static Vec sent_boss;
static void __fastcall teleport_boss(void*, void*, const Vec* at, const Vec*, const Vec*) { sent_boss = *at; }
static int thrown_players;
static float up_speed;
static void __cdecl throw_player(void* player, const Vec*, float, float up, float, const char* state, const char*) { thrown_players += player == the_player && !std::strcmp(state, "TakeSnatch"), up_speed = up; }
static void *model, *torn;
static void* __cdecl make_entity(const char* name, int) { return !std::strcmp(name, "tmp_anim") ? model : nullptr; }
static void* __cdecl make_prop(void* like, int) { return like == model ? torn : nullptr; }
static int removed;
static void __cdecl remove_entity(void* what) { removed += what == model; }
static void* held_by_rope;
static void* __fastcall hold(unsigned*, void*, void* what) { return held_by_rope = what; }
static int holds;
static void __fastcall hold_kind(void*, void*, int kind) { holds = kind; }
static Vec pushed, turn;
static float mass;
static void __fastcall push(void*, void*, const Vec* speed, const Vec* spin) { pushed = *speed, turn = *spin; }
static void __fastcall weigh(void*, void*, float value) { mass = value; }
static void __fastcall physics_goes(void*, void*, const Vec*, const Vec*, bool) {}
static bool shown = true;
static void __fastcall show(void*, void*, bool on) { shown = on; }
static int ammunition = 1, type = 7;
static int __fastcall ammunition_type(void*, void*) { return type; }
static int __fastcall ammunition_of(void*, void*, int which) { return which == type ? ammunition : -1; }
static void __fastcall set_ammunition(void*, void*, int count, int which) { if (which == type) ammunition = count; }
static std::string lent;
static void __fastcall lend(void*, void*, const char* item, int count) { lent = item, ammunition = count; }
static const char* __fastcall argument(void*, void*, int which) { return which == 1 ? "hookshot_eochaid" : which == 2 ? "1" : "180"; }
static int __fastcall arguments(void*, void*) { return 4; }
static int submodel;
static void __fastcall show_part(void*, void*, int group, int value) { submodel = group * 10 + value; }
static bool snatches;
static bool __fastcall is_snatch(void*, void*, const char*) { return snatches; }
static bool __fastcall let_go(void*, void*, void*, bool) { return true; }
static bool __cdecl any_action(void*, int) { return true; }
static float blast_radius;
static void* __cdecl around(int*, unsigned char*, const Vec*, float radius, void*, unsigned char*, void*, unsigned) { return blast_radius = radius, nullptr; }
static int __fastcall no_change(void*, void*, int) { return 0; }
static bool __fastcall no_sir(void*, void*) { return false; }
static int __fastcall one_attachment(void*, void*, const char*) { return 1; }
static void* __fastcall the_owner(void*, void*) { return the_player; }
static std::string mission;
static void __cdecl tell_mission(int, const char* what) { mission += what; }
static std::string effects;
static void __cdecl play_effect(void*, int, const char* name, const char*, const char*) { effects += std::string(name) + ";"; }
static void __cdecl nothing_much(bool) {}
static int __cdecl precache(const char*, bool) { return 1; }
static void __fastcall two(void*, void*, int, int) {}
static void __fastcall two_floats(void*, void*, int, float) {}
static void* __fastcall three(void*, void*, void*, float, const char*) { return nullptr; }
static void __fastcall later(void*, void*, float, const char*) {}
static std::string posed;
static float posed_at;
static float __fastcall pose(void*, void*, void*, const char* parameter, float value) { return posed = parameter, posed_at = value; }
static int left_on_the_fpu() {  // Values nobody took out of the registers of the x87: after eight, every calculation gives NaN.
    unsigned short environment[14];
    __asm {
        fnstenv environment
        fldenv environment
    }
    int left = 0;
    for (int i = 0; i < 8; ++i) left += (environment[4] >> 2 * i & 3) != 3;
    return left;
}
static bool __fastcall any_schedule(void*, void*, int, bool) { return false; }
}  // namespace dragon

static void dragon_of_the_cliff() {
    using namespace dragon;
    using namespace eochaid;
    answer(0x40489760, reinterpret_cast<void*>(as_it_is));
    unsigned char* raw = create("npc_eochaid");
    if (!raw) return;
    auto* boss = reinterpret_cast<Eochaid*>(raw);
    check(!std::strcmp(method<const char*(*)()>(raw, 9)(), "CNPC_Eochaid") && method<bool(__fastcall*)(void*, void*)>(raw, npc::SCHEDULES_LOADED)(raw, nullptr), "the Eochaid and his schedules");

    auto id_of = [](unsigned finder, const char* name) { return at<int(__cdecl*)(const char*)>(finder)(name); };
    auto event = [&](const char* name, const char* options) {
        const struct { int id; const char* options; } said = {id_of(0x401683e0, name), options};
        method<void(__fastcall*)(void*, void*, const void*)>(raw, npc::ANIM_EVENT)(raw, nullptr, &said);
    };
    auto think = [&] { method<void(__fastcall*)(void*, void*)>(raw, npc::THINK)(raw, nullptr); };
    auto choose = [&] { return method<int(__fastcall*)(void*, void*)>(raw, npc::SELECT_SCHEDULE)(raw, nullptr); };
    auto start = [&](int task) { method<void(__fastcall*)(void*, void*, const int*)>(raw, npc::START_TASK)(raw, nullptr, &task); };
    auto run = [&](int task) { method<void(__fastcall*)(void*, void*, const int*)>(raw, npc::RUN_TASK)(raw, nullptr, &task); };
    auto has = [&](int condition) { return at<bool(__fastcall*)(void*, void*, int)>(0x4002e740)(raw, nullptr, condition); };
    auto call = [&](int slot) { return method<bool(__fastcall*)(void*, void*)>(raw, slot)(raw, nullptr); };
    auto moves_as = [&](int activity) { return method<int(__fastcall*)(void*, void*, int)>(raw, 332)(raw, nullptr, activity); };

    const struct { unsigned address; void* function; } answers[] = {
        {0x403a5860, reinterpret_cast<void*>(mode_now)}, {0x403cebc0, reinterpret_cast<void*>(mode_named)}, {0x401ff0e0, reinterpret_cast<void*>(leave_mode)},
        {0x400fd1b0, reinterpret_cast<void*>(hand_weapon)}, {0x403c57f0, reinterpret_cast<void*>(weak_part)}, {0x408bcca0, reinterpret_cast<void*>(text_of)},
        {0x408bce60, reinterpret_cast<void*>(item_of)}, {0x403ace10, reinterpret_cast<void*>(yes)}, {0x403b3ba0, reinterpret_cast<void*>(nothing_4)},
        {0x403a6320, reinterpret_cast<void*>(nothing)}, {0x403b8e30, reinterpret_cast<void*>(the_point)}, {0x403d3350, reinterpret_cast<void*>(nothing)},
        {0x403a5e30, reinterpret_cast<void*>(nothing)}, {0x403c31d0, reinterpret_cast<void*>(nothing)}, {0x403ba0d0, reinterpret_cast<void*>(nothing)},
        {0x403cc780, reinterpret_cast<void*>(base_task)}, {0x403d43c0, reinterpret_cast<void*>(base_task)}, {0x403ab430, reinterpret_cast<void*>(no_change)},
        {0x403da840, reinterpret_cast<void*>(some_schedule)}, {0x403c1040, reinterpret_cast<void*>(nothing)}, {0x403d7a90, reinterpret_cast<void*>(nothing_4)},
        {0x403e1db0, reinterpret_cast<void*>(nothing)}, {0x403e0680, reinterpret_cast<void*>(nothing_4)}, {0x40029f70, reinterpret_cast<void*>(want)},
        {0x4006fa50, reinterpret_cast<void*>(any_schedule)}, {0x400d44a0, reinterpret_cast<void*>(attachments)}, {0x400cfce0, reinterpret_cast<void*>(attachment)},
        {0x400d3ca0, reinterpret_cast<void*>(bone_named)}, {0x400d3cc0, reinterpret_cast<void*>(bone_place)}, {0x4010ceb0, reinterpret_cast<void*>(move_to)},
        {0x4010cfe0, reinterpret_cast<void*>(nothing_4)}, {0x4010d170, reinterpret_cast<void*>(move_to)}, {0x4010d210, reinterpret_cast<void*>(nothing_4)},
        {0x40115b40, reinterpret_cast<void*>(nothing)}, {0x40135f40, reinterpret_cast<void*>(nothing_4)}, {0x40136190, reinterpret_cast<void*>(nothing_4)},
        {0x401178b0, reinterpret_cast<void*>(nothing_4)}, {0x40117900, reinterpret_cast<void*>(nothing_4)}, {0x40117950, reinterpret_cast<void*>(nothing)},
        {0x401179f0, reinterpret_cast<void*>(nothing_4)}, {0x40117a30, reinterpret_cast<void*>(nothing_4)}, {0x40118370, reinterpret_cast<void*>(nothing_4)},
        {0x407ef540, reinterpret_cast<void*>(act)}, {0x405380a0, reinterpret_cast<void*>(as_it_is)}, {0x40658280, reinterpret_cast<void*>(throw_player)},
        {0x40540170, reinterpret_cast<void*>(bring)}, {0x406a5920, reinterpret_cast<void*>(make_entity)}, {0x406abec0, reinterpret_cast<void*>(make_prop)},
        {0x402f9b60, reinterpret_cast<void*>(remove_entity)}, {0x40865bb0, reinterpret_cast<void*>(hold)}, {0x4086c040, reinterpret_cast<void*>(hold_kind)},
        {0x40114940, reinterpret_cast<void*>(precache)}, {0x40115000, reinterpret_cast<void*>(nothing_much)}, {0x40275f20, reinterpret_cast<void*>(two_floats)},
        {0x40118100, reinterpret_cast<void*>(three)}, {0x401181b0, reinterpret_cast<void*>(later)}, {0x400e2440, reinterpret_cast<void*>(show_part)},
        {0x400d26d0, reinterpret_cast<void*>(play_effect)}, {0x40027ec0, reinterpret_cast<void*>(trace_from)}, {0x400d8850, reinterpret_cast<void*>(pose)},
        {0x400cfef0, reinterpret_cast<void*>(nothing)}, {0x40088d00, reinterpret_cast<void*>(nothing_4)}, {0x4035faa0, reinterpret_cast<void*>(tell_mission)},
        {0x4065c440, reinterpret_cast<void*>(is_snatch)}, {0x4065d740, reinterpret_cast<void*>(let_go)}, {0x4081f020, reinterpret_cast<void*>(nothing)},
        {0x400fd2b0, reinterpret_cast<void*>(weapon_at)}, {0x400fd220, reinterpret_cast<void*>(ammunition_of)}, {0x400fd1e0, reinterpret_cast<void*>(set_ammunition)},
        {0x4055a360, reinterpret_cast<void*>(lend)}, {0x402c9e10, reinterpret_cast<void*>(nothing_c)}, {0x402ca380, reinterpret_cast<void*>(nothing_c)},
    };
    for (const auto& one : answers) answer(one.address, one.function);
    engine_methods[40] = reinterpret_cast<void*>(send), engine_methods[52] = reinterpret_cast<void*>(arguments), engine_methods[53] = reinterpret_cast<void*>(argument);
    const struct { int slot; void* function; } slots[] = {
        {18, reinterpret_cast<void*>(position_of)}, {19, reinterpret_cast<void*>(angles_of)}, {64, reinterpret_cast<void*>(strike)}, {449, reinterpret_cast<void*>(nothing)}, {486, reinterpret_cast<void*>(fail)},
        {651, reinterpret_cast<void*>(no_sir)}, {793, reinterpret_cast<void*>(nothing)}, {794, reinterpret_cast<void*>(nothing)}, {npc::TELEPORT, reinterpret_cast<void*>(teleport_boss)},
        {npc::CHANGE_MODE, reinterpret_cast<void*>(enter_mode)}, {npc::TASK_COMPLETE, reinterpret_cast<void*>(task_done)}, {npc::IS_ACTIVITY_FINISHED, reinterpret_cast<void*>(is_over)},
        {npc::AUTO_MOVEMENT, reinterpret_cast<void*>(nothing_8)}, {npc::SELECT_SEQUENCE, reinterpret_cast<void*>(one_sequence)},
    };
    for (const auto& one : slots) ours(raw, one.slot, one.function);

    static void *simple[400], *physics_methods[60], *hook_methods[1200];
    static void* physics[] = {physics_methods};
    static unsigned char blocks[2][0x1000];
    simple[2] = reinterpret_cast<void*>(handle_at), simple[18] = reinterpret_cast<void*>(position_of), simple[19] = reinterpret_cast<void*>(angles_of), simple[26] = reinterpret_cast<void*>(nothing);
    simple[28] = simple[110] = reinterpret_cast<void*>(nothing_4), simple[37] = reinterpret_cast<void*>(set_parent);
    physics_methods[37] = reinterpret_cast<void*>(physics_goes), physics_methods[41] = reinterpret_cast<void*>(push), physics_methods[13] = reinterpret_cast<void*>(weigh);
    for (auto& block : blocks) *reinterpret_cast<void**>(block) = simple;
    model = blocks[0], torn = blocks[1], *reinterpret_cast<void**>(blocks[1] + 0x21c) = physics;
    placed = 1, places[0] = {the_player, {150, 0, 0}};
    place(raw, 30, {0, 0, 0}), place(model, 31, {5, 5, 5});
    auto* player = static_cast<unsigned char*>(the_player);
    ours(player, 37, reinterpret_cast<void*>(set_parent)), ours(player, 224, reinterpret_cast<void*>(give_status)), ours(player, npc::TELEPORT, reinterpret_cast<void*>(nothing_12));
    float& now = *reinterpret_cast<float*>(globals + 0x0c);
    now = 2000, *reinterpret_cast<int*>(globals + 0x14) = 1, player[0x9c] = 0, player_angles = {};

    // The hook of the players: the table is the one of the DLL, so only its item and its monster matter.
    static unsigned char hook[0x1000];
    std::memcpy(hook_methods, at<void**>(0x40c1692c), 502 * sizeof(void*));
    void** const real = at<void**>(0x40c1692c);
    DWORD old;
    VirtualProtect(real, 502 * sizeof(void*), PAGE_READWRITE, &old);
    real[340] = reinterpret_cast<void*>(show), real[409] = reinterpret_cast<void*>(ammunition_type);
    *reinterpret_cast<void***>(hook) = real, in_hand = hook;
    strcpy_s(reinterpret_cast<char*>(hook + 0x7f8), 32, "hookshot_eochaid_normal");

    // Infected: other activities, and hooks that hold.
    check(moves_as(1) == 0 && call(765) && call(855), "a rope can hold him");
    int trace[32] = {};
    trace[20] = 12, trace[17] = 3;
    *reinterpret_cast<int*>(player + 0xe98) = 0x4aa;
    auto hit = [&](int rope) { method<void(__fastcall*)(void*, void*, void*, void*, int)>(raw, 429)(raw, nullptr, the_player, trace, rope); };
    hit(1), check(!boss->normal.count, "not before the infection");
    event("AE_SET_ACTIVITY_CHANGE_SET", "1");
    check(moves_as(1) == id_of(0x40002fb0, "ACT_IDLE_CHANGE_01") && moves_as(0x555) == id_of(0x40002fb0, "ACT_HEROES_DOWN_BACK_IDLE_CHANGE_01") && moves_as(0x99) == 0, "moves as infected");
    trace[20] = 3, hit(1), check(!boss->normal.count, "only in the parasite"), trace[20] = 12;
    hit(1), hit(2), check(boss->normal.count == 2 && struck == 2 && !boss->pulled && call(389), "two light hooks are not enough");
    auto wound = [&](int which) {
        float damage[80] = {};
        method<void(__fastcall*)(void*, void*, int, float, void*)>(raw, 829)(raw, nullptr, which, 5.0f, damage);
        return damage[18];
    };
    check(wound(0) == 0, "nor hurt the parasite");
    call(795), check(!boss->normal.count && !has(COND_BREAK), "and they fall");
    hit(1), hit(2), hit(3), check(boss->pulled && !call(389) && call(389) && wound(0) == 15 && wound(1) == 0, "three do, and take his resistance once");
    attack = "sword", check(wound(0) == 0, "no other blow does"), attack = "hookshot";
    call(795), check(has(COND_BREAK), "the parasite gives way");
    method<void(__fastcall*)(void*, void*, int)>(raw, 776)(raw, nullptr, 2);
    check(boss->normal.count == 2 && boss->normal.all[1].rope == 3, "a rope that breaks");
    method<void(__fastcall*)(void*, void*)>(raw, 828)(raw, nullptr), check(boss->normal.count == 2, "it breaks only when the animation says");
    boss->normal.count = 0;
    strcpy_s(reinterpret_cast<char*>(hook + 0x7f8), 32, "hookshot_eochaid"), hit(9);
    check(boss->heavy.count == 1 && boss->pulled, "one heavy hook is enough");
    point[0] = 4, raw[0x1bcc] = 1, call(792), check(!point[0] && !raw[0x1bcc], "begins to break");

    // Kept tight until the end, or he gets free.
    check(choose() == WEAKPOINT_BREAK && choose() == 0x55, "the struggle");
    start(BREAK_DURING), check(wanted == id_of(0x40002fb0, "ACT_HEROES_WEAK_BROKEN_DURING"), "its animation");
    now += 2.5f, method<void(__fastcall*)(void*, void*, void*, const char*)>(raw, 431)(raw, nullptr, the_player, "taut_back");
    now += 2.5f, tasks_done = 0, over = false, run(BREAK_DURING), check(failed.empty() && !tasks_done, "the rope is tight");
    over = true, run(BREAK_DURING), check(tasks_done == 1 && failed.empty(), "to the end");
    now += 1, run(BREAK_DURING), check(failed == "Taut RopeRelease!!" && !boss->pulled && tasks_done == 1, "a loose rope lets him go");
    last_task = 0, start(0x9b), check(!last_task && tasks_done == 2, "the flinch is cut short"), boss->heavy.count = 0, start(0x9b), check(last_task == 0x9b, "without hooks it is not");

    // What comes off is a thing the hook goes on holding, and then falls.
    *reinterpret_cast<unsigned*>(hook + 0x8d8) = *reinterpret_cast<unsigned*>(raw + 0x358);
    boss->heavy.count = 1;
    event("AE_WEAKPOINT_EVENT", "attach models/monster/eochaid/eochaid_parasite.mdl ValveBiped.Bip01_virus_Neck pm_neck");
    check(moved_to.x == 905 && moved_to.z == 15 && parents == "parasite 3;" && held_by_rope == model && holds == 2, "the parasite in his neck");
    event("AE_WEAKPOINT_EVENT", "detach 1200 800 6000 8000");
    const float speed = pushed.x * pushed.x + pushed.y * pushed.y + pushed.z * pushed.z;
    check(removed == 1 && speed > 639000 && speed < 641000 && mass == 8000 && boss->parasite == 0xffffffff, "is torn off");
    event("AE_WEAKPOINT_BREAK", ""), check(!boss->heavy.count, "and the hooks with it");
    event("AE_EOCHAID_SUBMODEL_CHANGE", "0 0"), event("AE_SET_ACTIVITY_CHANGE_SET", "0"), check(!submodel && moves_as(1) == 0, "healthy again");

    // Infected, he runs with another activity and looks to the side.
    static unsigned char navigator[0x100];
    void*& its_navigator = *reinterpret_cast<void**>(raw + npc::NAVIGATOR);
    void* const navigator_before = its_navigator;
    its_navigator = navigator;
    event("AE_SET_ACTIVITY_CHANGE_SET", "1");
    const int left_before = left_on_the_fpu();
    tasks_done = 0, start(HURRY), start(HURRY);
    const int left_after = left_on_the_fpu();
    check(posed == "move_yaw" && posed_at == 90 && tasks_done == 2, "runs to the cliff infected");
    check(left_after == left_before, "what the pose answers does not stay in the processor");
    event("AE_SET_ACTIVITY_CHANGE_SET", "0"), its_navigator = navigator_before;

    // Modes
    event("AE_EOCHAID_FORCE_AI_MODE", "mode_attack_lv1"), check(!left, "already in that mode");
    event("AE_EOCHAID_FORCE_AI_MODE", "mode_pm_lv1"), check(left == 1 && !std::strcmp(mode, "mode_pm_lv1"), "changes of mode");
    event("AE_EOCHAID_RANDOM_CHANGE_MODE", ""), check(left == 1, "at random only in the hard battle");

    // The cliff
    event("AE_EOCHAID_HANGING_MODE", ""), check(choose() == CLIFF_HANGING && !has(COND_HANGING), "to the cliff");
    event("AE_SET_ACTIVITY_CHANGE_SET", "1");
    tasks_done = 0, start(ANGLE_VERIFY), check(tasks_done == 1, "infected, needs no turn");
    event("AE_SET_ACTIVITY_CHANGE_SET", "0"), over = false;
    start(ANGLE_VERIFY), check(tasks_done == 1 && sent_boss.y == -700 && sent_boss.z == -1392, "the place to jump from");
    run(ANGLE_VERIFY), check(tasks_done == 1, "not yet"), now += 1, run(ANGLE_VERIFY), check(tasks_done == 2, "in half a second");
    start(CLIMB_BEGIN), check(wanted == id_of(0x40002fb0, "ACT_EOCHAID_CLIMB_BEGIN"), "jumps");
    has_floor = true, floor_height = 420, over = true;
    run(CLIMB_DURING), check(tasks_done == 3 && sent_boss.x == 10 && sent_boss.z == 420, "arrives where his body is");

    // Players on his back
    strcpy_s(reinterpret_cast<char*>(raw + 0x1764), 16, "general");
    sent.clear(), parents.clear();
    event("AE_EOCHAID_RIDING_CAM", "on 0.0"), event("AE_EOCHAID_MOUNTING", "on 550");
    unsigned& pressed = *reinterpret_cast<unsigned*>(player + 0xe50);
    pressed = 0, think(), think();
    check(sent == "cc_pestis_minigame_ui 1 0;", "the key to hold on");
    *reinterpret_cast<int*>(player + 0x218) = 5, player[0xf4] = 2, player[0x139] = 2, *reinterpret_cast<unsigned*>(player + 0xbc) = 1;
    sent.clear(), pressed = 0x20, think();
    check(boss->seats[1].player == *reinterpret_cast<unsigned*>(player + 0x358) && boss->seats[1].group == 5 && boss->seats[1].move == 2 && parents == "player 2;", "takes the nearest place");
    check(acted == "LadderIdleEochaid" && !shown && sent.find("cl_predict 0;scaleform_fade_in 1.5;cc_camera_to_entity_attachment_on 30 ValveBiped.Anim_Attachment_CAM") == 0 &&
              sent.find("cc_pestis_minigame_ui 0;") != std::string::npos && mission == "title_eochaid_climb", "holds, sees and counts");
    event("AE_EOCHAID_MOUNTING", "off 0"), event("AE_EOCHAID_DISMOUNTING", "on");
    think(), check(boss->seats[1].player != 0xffffffff, "the same press does not take them off");
    now += 1, sent.clear(), parents.clear(), think();
    check(boss->seats[1].player == 0xffffffff && acted == "LadderFallingDropBegin" && given == "status_eochaid_invincible" && parents == "player free;" && shown &&
              sent == "cl_predict 1;cc_camera_to_entity_attachment_off;;", "another does");
    event("AE_EOCHAID_MOUNTING", "on 550"), think(), check(boss->seats[1].player != 0xffffffff, "on again");
    event("AE_EOCHAID_THROW_AWAY_RIDERS", "");
    check(boss->seats[1].player == 0xffffffff && thrown_players == 1 && up_speed == 200 && moved_to.z == -304 && moved_to.x == 27, "thrown to the ledge");
    places[0].at = {150, 0, 0}, think(), check(boss->seats[1].player != 0xffffffff, "and on");
    player[0x9c] = 1, brought_to = {}, think(), check(boss->seats[1].player == 0xffffffff && brought_to.z == -1392, "the dead do not stay"), player[0x9c] = 0;
    pressed = 0;

    // The tail
    void(__fastcall* const spawn)(void*, void*) = method<void(__fastcall*)(void*, void*)>(raw, 26);
    spawn(raw, nullptr);
    auto* tail = *reinterpret_cast<unsigned char**>(raw + npc::SNATCH);
    check(tail != nullptr, "the tail that holds");
    if (tail) {
        attack = "eochaid_attack_tail_snatch", snatches = true;
        effects.clear(), thrown_players = 0;
        answer(0x400d44a0, reinterpret_cast<void*>(one_attachment));
        *reinterpret_cast<unsigned*>(tail + 4) = *reinterpret_cast<unsigned*>(raw + 0x358);
        *reinterpret_cast<unsigned*>(player + 0xf8) = *reinterpret_cast<unsigned*>(raw + 0x358);
        method<bool(__fastcall*)(void*, void*, void*, bool)>(tail, 21)(tail, nullptr, the_player, true);
        check(thrown_players == 1 && up_speed == 500, "shoots the player");
        answer(0x40767820, reinterpret_cast<void*>(around)), blast_radius = 0;
        think(), check(blast_radius == 0, "in the air");
        *reinterpret_cast<unsigned*>(player + 0xf8) = 0xffffffff;
        think(), think(), check(blast_radius == 200 && effects == "effects/monster/S3_eochaid/shot_during.efx;effects/monster/S3_eochaid/shot_hit.efx;", "who explodes on landing");
    }

    // The hook of the cliff, for three minutes
    run_command("cc_set_sub_weapon_time");
    check(lent == "hookshot_eochaid" && ammunition == 1 && player[0x21e6] == 1, "the hook is lent");
    static unsigned char animation[0x200];
    answer(0x400cac90, reinterpret_cast<void*>(the_owner));
    auto frame = [&] { at<void(__fastcall*)(void*, void*)>(0x40830690)(animation, nullptr); };
    static void* conditions[64];
    for (auto& entry : conditions) entry = reinterpret_cast<void*>(two);
    *reinterpret_cast<void**>(animation + 0x94) = conditions;
    in_hand = create("weapon_linkrope");
    ours(in_hand, 409, reinterpret_cast<void*>(ammunition_type));
    answer(0x4076c430, reinterpret_cast<void*>(any_action));
    now += 170, frame(), check(ammunition == 1, "still there");
    now += 11, frame(), check(ammunition == 0, "and taken back");
}
