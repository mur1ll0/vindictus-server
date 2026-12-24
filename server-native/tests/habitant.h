// The Abomination in the patched DLL: its mind, its events, its cocoon and its minigame. Part of entities.cpp.
#pragma once
#include "../include/habitant.h"

static const char* __fastcall next_word(void*, void*, const char* text, char* word, int most) {  // As the engine splits the schedules.
    const auto alone = [](char c) { return c && std::strchr("{}()':", c); };
    while (text && *text && static_cast<unsigned char>(*text) <= ' ') ++text;
    *word = 0;
    if (!text || !*text) return nullptr;
    int used = 0;
    do {
        if (used + 1 < most) word[used++] = *text;
        ++text;
    } while (static_cast<unsigned char>(*text) > ' ' && !alone(*text) && !alone(text[-1]));
    word[used] = 0;
    return text;
}
static void* __fastcall as_it_is(void* self, void*) { return self; }

static char told_all[8][96];
static int told_count;
static void __cdecl tell_everybody(void*, const char* format, ...) {
    va_list words;
    va_start(words, format);
    vsprintf_s(told_all[told_count++ % 8], format, words);
    va_end(words);
}
static bool was_told(const char* text) {
    for (auto& line : told_all)
        if (!std::strcmp(line, text)) return true;
    return false;
}
static const char* boss_mode = "";
static void __fastcall change_mode(void*, void*, const char* name) { boss_mode = name; }
static float damage_taken;
static int __fastcall damaged(void*, void*, float* damage) { return damage_taken = damage[12], 1; }
static void* __cdecl only_player(int index) { return index == 1 ? the_player : nullptr; }
static void __fastcall nothing_8(void*, void*, int, int) {}
static void __fastcall nothing_12(void*, void*, void*, int, int) {}
static int grabbed;
static bool __fastcall take(void*, void*, void* player, const char*, const char* attachment) { return grabbed += player == the_player && !std::strcmp(attachment, "Attachment_Hang_00_Target"), true; }
static int __fastcall one_sequence(void*, void*, int) { return 5; }
static int wanted, tasks_done;
static void __fastcall want(void*, void*, int activity) { wanted = activity; }
static void __fastcall task_done(void*, void*, int) { ++tasks_done; }
static bool __fastcall finished(void*, void*) { return true; }
static Vec brought_to;
static void __fastcall bring(void*, void*, Vec to, Vec) { brought_to = to; }
static int delayed;
static void __fastcall delay(void*, void*, float, const char*, bool) { ++delayed; }
static bool __fastcall no_schedule(void*, void*, int, bool) { return false; }
static int __fastcall some_schedule(void*, void*) { return 0x55; }

static void* monster_found;
static const char* class_asked = "";
static void* __fastcall the_monster(void*, void*, void* after, const char* name) { return class_asked = name, after ? nullptr : monster_found; }
static int freed;
static void __fastcall count_freed(void*, void*, void*) { ++freed; }

static void run_command(const char* name) {
    struct Command { void** table; Command* next; bool registered; const char* name; };
    int run = 0;
    for (Command* c = *at<Command**>(0x40f7b024); c; c = c->next)
        if (c->name && !std::strcmp(c->name, name)) ++run, reinterpret_cast<void(__cdecl*)()>(reinterpret_cast<void**>(c)[6])();
    check(run == 1, name);
}

static int __fastcall attachment_of(void*, void*, const char* name) {
    return !std::strcmp(name, "chest") ? 1 : !std::strcmp(name, "Attachment_Hang_01") ? 4 : !std::strcmp(name, "Attachment_Hang_03") ? 6 : !std::strncmp(name, "anim_", 5) ? 9 : -1;
}
static bool __fastcall attachment_at(void*, void*, int which, Vec* at, Vec* angles) {
    *at = which == 9 ? position_of(the_player, nullptr)[0] : which == 4 ? Vec{1100, 0, 820} : which == 6 ? Vec{2100, 0, 820} : Vec{1500, 0, 800};
    return *angles = {}, true;
}
static int stuck;
static int __fastcall stick(void*, void*) { return ++stuck; }

// The rope takes the player to the Abomination while it hangs from the bell.
template <typename Event>
static void rope_to_monster(unsigned char* boss, Event event) {
    unsigned char *weapon = create("weapon_linkrope"), *trigger = create("trigger_usable_hook");
    auto* player = static_cast<unsigned char*>(the_player);
    ours(weapon, 442, reinterpret_cast<void*>(owner)), ours(weapon, 486, reinterpret_cast<void*>(nothing)), ours(weapon, 492, reinterpret_cast<void*>(nothing)), ours(weapon, 496, reinterpret_cast<void*>(nothing));
    place(weapon, 21, {});
    *reinterpret_cast<unsigned*>(player + 0xa24) = *reinterpret_cast<unsigned*>(weapon + 0x358);
    ours(boss, 171, reinterpret_cast<void*>(position_of)), ours(boss, 99, reinterpret_cast<void*>(is_the_player));
    answer(0x400d44a0, reinterpret_cast<void*>(attachment_of)), answer(0x400cfce0, reinterpret_cast<void*>(attachment_at)), answer(0x4086d450, reinterpret_cast<void*>(stick));
    key(trigger, "max_rope_distance", "1500"), key(trigger, "direct", "1"), key(trigger, "cancel_enable", "1"), key(trigger, "target_class", "npc_habitant");
    auto enter = [&] { for (int i = 0; i < 6; ++i) method<void(__fastcall*)(void*, void*, void*)>(trigger, 259)(trigger, nullptr, player); };
    bool* flags = reinterpret_cast<bool*>(weapon + 0x8e4);
    for (auto& known : places) if (known.entity == player) known.at = {0, 0, 790};
    player_angles = {};
    enter();
    check(!flags[1] && !std::strcmp(told, "cc_clear_rope_hitbox_effect"), "the monster can not be the target yet");
    event("AE_NPC_ROPE_TARGET_STATE", "1"), enter();
    check(flags[1] && flags[2] && flags[3] && std::strstr(told, " 19") && std::strstr(told, "cc_show"), "the nearest place to hold is the target");
    method<void(__fastcall*)(void*, void*)>(weapon, 484)(weapon, nullptr);
    std::printf("rope to the monster at %.0f %.0f %.0f, scale %.2f, height %.0f\n", thrown.x, thrown.y, thrown.z, *reinterpret_cast<float*>(player + 0x3a34), value_sent("m_ropeTargetHeight"));
    check(thrown.x > 1990 && thrown.z > 0 && near_to(*reinterpret_cast<float*>(player + 0x3a34), 2) && value_sent("m_ropeTargetHeight") == 820 && !flags[3], "the rope goes there");

    unsigned char monster_flags[2] = {boss[0x134], boss[0x139]};
    boss[0x134] = 0, boss[0x139] = 1;
    float hit[40] = {};
    *reinterpret_cast<void**>(hit) = boss;
    answer(0x4086b340, reinterpret_cast<void*>(nothing_4));
    *reinterpret_cast<int*>(weapon + 0x818) = -1;  // Holds nothing, as after every throw.
    method<void(__fastcall*)(void*, void*, void*)>(weapon, 490)(weapon, nullptr, hit);
    boss[0x134] = monster_flags[0], boss[0x139] = monster_flags[1];
    check(stuck == 1 && !std::strcmp(action, "RopeDashToTarget") && value_sent("m_isRopeMoving") == 1, "the rope holds it and pulls");

    auto scale = [&](const char* options) {
        const struct { int id; const char* options; } said = {0x133, options};
        at<int(__fastcall*)(void*, void*, const void*)>(0x40560e10)(player, nullptr, &said);
        return player[0x3a31];
    };
    check(scale("1") == 1 && scale("0") == 0, "only part of the movement is stretched");
    event("AE_NPC_ROPE_TARGET_STATE", "0"), enter();
    check(!flags[1], "until the monster moves again");
}

static void abomination() {
    using namespace habitant;
    answer(0x40489760, reinterpret_cast<void*>(as_it_is));    // The constructor of the monsters needs a whole game.
    engine_methods[65] = reinterpret_cast<void*>(next_word);  // The names of their schedules, tasks and conditions do not.
    engine_methods[41] = reinterpret_cast<void*>(tell_everybody);
    at<void(__cdecl*)()>(0x400b5080)();
    at<bool(__fastcall*)(void*, void*)>(0x400b5160)(at<void*>(0x40d1f10c), nullptr);
    *at<int*>(0x40d1f10c) = 1;
    check(at<bool(__cdecl*)()>(0x403cfb70)(), "schedules of the monsters");
    answer(0x40036b20, reinterpret_cast<void*>(nothing_4));
    duels_lost();
    unsigned char* raw = create("npc_habitant");
    if (!raw) return;
    auto* boss = reinterpret_cast<Habitant*>(raw);
    check(!std::strcmp(method<const char*(*)()>(boss, 9)(), "CNPC_Habitant"), "class name of the Abomination");
    check(method<bool(__fastcall*)(void*, void*)>(boss, npc::SCHEDULES_LOADED)(boss, nullptr), "schedules of the Abomination");

    auto id_of = [](unsigned finder, const char* name) { return at<int(__cdecl*)(const char*)>(finder)(name); };
    auto event = [&](const char* name, const char* options) {
        const struct { int id; const char* options; } said = {id_of(0x401683e0, name), options};
        method<void(__fastcall*)(void*, void*, const void*)>(boss, npc::ANIM_EVENT)(boss, nullptr, &said);
    };
    auto think = [&] { method<void(__fastcall*)(void*, void*)>(boss, npc::THINK)(boss, nullptr); };
    auto choose = [&] { return method<int(__fastcall*)(void*, void*)>(boss, npc::SELECT_SCHEDULE)(boss, nullptr); };
    auto start = [&](int task) { method<void(__fastcall*)(void*, void*, const int*)>(boss, npc::START_TASK)(boss, nullptr, &task); };
    auto run = [&](int task) { method<void(__fastcall*)(void*, void*, const int*)>(boss, npc::RUN_TASK)(boss, nullptr, &task); };
    auto move_player = [](Vec to) {
        for (auto& known : places) if (known.entity == the_player) known.at = to;
    };
    answer(0x403c1040, reinterpret_cast<void*>(nothing)), answer(0x400d26d0, reinterpret_cast<void*>(nothing_c)), answer(0x400f8740, reinterpret_cast<void*>(damaged));
    answer(0x402f9b80, reinterpret_cast<void*>(only_player)), answer(0x402fb1f0, reinterpret_cast<void*>(nothing_c)), answer(0x40029f70, reinterpret_cast<void*>(want));
    answer(0x408268c0, reinterpret_cast<void*>(delay)), answer(0x40540170, reinterpret_cast<void*>(bring)), answer(0x4006fa50, reinterpret_cast<void*>(no_schedule));
    answer(0x4010ceb0, reinterpret_cast<void*>(nothing_4)), answer(0x4010cfe0, reinterpret_cast<void*>(nothing_4)), answer(0x405511d0, reinterpret_cast<void*>(nothing_4)), answer(0x403da840, reinterpret_cast<void*>(some_schedule));
    ours(boss, 18, reinterpret_cast<void*>(position_of)), ours(boss, npc::CHANGE_MODE, reinterpret_cast<void*>(change_mode)), ours(boss, npc::SELECT_SEQUENCE, reinterpret_cast<void*>(one_sequence));
    ours(boss, npc::TASK_COMPLETE, reinterpret_cast<void*>(task_done)), ours(boss, npc::IS_ACTIVITY_FINISHED, reinterpret_cast<void*>(finished)), ours(boss, npc::AUTO_MOVEMENT, reinterpret_cast<void*>(nothing_8));
    placed = 1;  // Only the player stays.
    places[0] = {the_player, {1000, 0, 0}};
    place(boss, 20, {});
    ours(the_player, 37, reinterpret_cast<void*>(nothing_12));
    *reinterpret_cast<int*>(globals + 0x14) = 4;

    // Life of 80,000 in ten lines, with a cocoon on the fifth.
    static unsigned life, most;
    static unsigned char scramble = 0x5a;
    auto set_life = [&](unsigned value) { life = value ^ 0x5a5a5a5a, most = 80000 ^ 0x5a5a5a5a; };
    *reinterpret_cast<unsigned**>(raw + npc::HEALTH) = &life, *reinterpret_cast<unsigned char**>(raw + npc::HEALTH + 4) = &scramble;
    *reinterpret_cast<unsigned**>(raw + npc::MAX_HEALTH) = &most, *reinterpret_cast<unsigned char**>(raw + npc::MAX_HEALTH + 4) = &scramble;
    event("AE_COCOONGAUGE_ADD_ACTIVE_LINE", "5"), event("AE_COCOONGAUGE_ADD_ACTIVE_LINE", "5"), event("AE_COCOONGAUGE_ADD_ACTIVE_LINE", "3");
    event("AE_COCOONGAUGE_DAMAGE_PERCENT", "0.02 0.65 0.8"), event("AE_HABITANT_HANG_FACTOR", "350"), event("AE_HABITANT_KEYINPUT_COUNT", "2"), event("AE_HABITANT_SET_ATTACK_HEIGHT", "470");
    check(boss->line_count == 2 && boss->share_count == 3 && near_to(boss->shares[1], 0.65f) && boss->reach == 350 && boss->keys_needed == 2 && boss->high == 470, "what the animation says");
    set_life(80000), think();
    check(!boss->cocoon && was_told("cocoon_gauge_visible 0") && was_told("cocoon_gauge_update 8000 8000") && !*boss_mode && choose() == 0x55, "full life, no cocoon");
    set_life(39000), think();
    check(boss->cocoon && boss->cocoons == 1 && was_told("cocoon_gauge_alpha 1 3") && was_told("cocoon_gauge_update 7000 8000") && !std::strcmp(boss_mode, "mode_attack_cocoon"), "cocoon on the fifth line");
    check(choose() == COCOON_CHANGE && choose() == 0x55, "the cocoon changes what it does, once");
    float damage[32] = {};
    damage[12] = 1000;
    auto hit = [&] { method<int(__fastcall*)(void*, void*, void*)>(boss, npc::TAKE_DAMAGE)(boss, nullptr, damage); };
    hit();
    check(near_to(damage_taken, 800) && damage[12] == 1000, "the cocoon takes part of the blow");
    run_command("habitant_cocoon_break");
    think(), hit();
    check(!boss->cocoon && was_told("cocoon_gauge_visible 0") && !std::strcmp(boss_mode, "mode_attack_normal") && damage_taken == 1000, "the bell breaks the cocoon");

    // The minigame.
    static void* capture_methods[32];
    static unsigned char capture[100];
    capture_methods[2] = reinterpret_cast<void*>(take);
    *reinterpret_cast<void**>(capture) = capture_methods, capture[0x54] = 1;
    *reinterpret_cast<void**>(raw + npc::SNATCH) = capture;
    think();
    check(!grabbed, "nobody is grabbed on the ground");
    *reinterpret_cast<int*>(raw + npc::ACTIVITY) = id_of(0x40002fb0, "ACT_HABITANT_CLIMB_DURING");
    think(), think();
    check(grabbed == 1 && move_type == 4 && !std::strcmp(told, "cc_pestis_minigame_ui 1"), "the player is grabbed once");
    event("AE_HABITANT_MINIGAME_START", "");
    run_command("habitant_key_input"), run_command("habitant_key_input");
    check(boss->keys == 2 && !std::strcmp(action, "HangAttack"), "the player hits it");
    event("AE_HABITANT_MINIGAME_END", "");
    check(boss->set_free && !boss->minigame && !std::strcmp(told, "cc_habitant_minigame_end"), "enough keys set the player free");
    start(CLIMB_BEGIN);
    check(!boss->set_free && !boss->keys && wanted == id_of(0x40002fb0, "ACT_HABITANT_CLIMB_BEGIN"), "the next climb starts again");
    for (unsigned& hung : boss->hung) hung = 0xffffffff;

    // Who falls comes back near where it fell.
    boss->assists[0] = {900, 0, 10}, boss->assists[1] = {-900, 0, 10}, boss->assist_count = 2;
    *reinterpret_cast<int*>(static_cast<unsigned char*>(the_player) + 0x35a4) = 1;
    *reinterpret_cast<float*>(globals + 0x0c) = 100;
    move_player({-700, 0, -500});
    think(), think();
    check(boss->fallen_count == 1 && delayed == 2, "the player who fell, once");
    run_command("habitant_process_teleport");
    check(!boss->fallen_count && brought_to.x == -900 && brought_to.z == 10, "back to the nearest point");

    // The target the map gives (trigger_aggro).
    move_player({1000, 0, 500});
    *reinterpret_cast<float*>(raw + npc::FORCED_UNTIL) = 125, *reinterpret_cast<unsigned*>(raw + npc::FORCED_TARGET) = *reinterpret_cast<unsigned*>(static_cast<unsigned char*>(the_player) + 0x358);
    tasks_done = 0;
    start(SET_INTERRUPT);
    check(tasks_done == 1 && choose() == APPROCH_ATTACK, "goes to a near target");
    move_player({1500, 0, 500});
    start(SET_INTERRUPT);
    check(choose() == PROJECTILE_ATTACK, "throws at a far one");
    start(HEIGHT_ATTACK);
    check(wanted == id_of(0x40002fb0, "ACT_HABITANT_TRACE_ATTACK_2"), "a high target");
    run(HEIGHT_ATTACK);
    check(tasks_done == 3 && *reinterpret_cast<unsigned*>(raw + npc::FORCED_TARGET) == 0xffffffff, "the attack ends and the target is forgotten");
    auto fail = [&](int why) { method<void(__fastcall*)(void*, void*, int)>(boss, npc::TASK_FAILED)(boss, nullptr, why); };
    fail(0xb), check(choose() == ROUTE_BLOCKED_ATTACK, "a blocked way");
    fail(0x19), check(choose() == ROUTE_BLOCKED_ATTACK, "and one it cannot find");

    // The player who enters the trigger is the target for as long as it says.
    if (unsigned char* trigger = create("trigger_aggro")) {
        answer(0x40151b20, reinterpret_cast<void*>(the_monster));
        check(key(trigger, "target_class", "npc_habitant") && key(trigger, "aggro_time", "25"), "keys of the trigger");
        ours(boss, npc::IS_NPC, reinterpret_cast<void*>(finished)), ours(boss, 2, reinterpret_cast<void*>(handle_at));
        monster_found = boss;
        method<void(__fastcall*)(void*, void*, void*)>(trigger, npc::TOUCH)(trigger, nullptr, the_player);
        check(*reinterpret_cast<float*>(raw + npc::FORCED_UNTIL) == 125 && *reinterpret_cast<unsigned*>(raw + npc::FORCED_TARGET) != 0xffffffff && !std::strcmp(class_asked, "npc_habitant"), "the trigger gives the target");
    }

    rope_to_monster(raw, event);

    // Outputs still waiting are forgotten.
    auto* pool = static_cast<unsigned char*>(std::calloc(3, 0x38));
    auto*& head = *at<unsigned char**>(0x40cadc90 + 0x30);
    head = pool, *reinterpret_cast<unsigned char**>(pool + 0x30) = pool + 0x38;
    answer(0x408bf490, reinterpret_cast<void*>(count_freed));
    run_command("eventqueue_clear");
    check(!head && freed == 2, "the queue is empty");

    // The last third of the life.
    set_life(24000), think();
    check(boss->phase && boss->cocoon && !std::strcmp(boss_mode, "mode_attack_phase"), "the last phase, with a cocoon on the third line");
}
