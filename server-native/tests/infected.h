// The worm, the infected (morbus.cpp), the ones of ice (death_freeze.cpp) and the guard two of them share. Part of entities.cpp.
#pragma once
#include "../include/death_freeze.h"
#include "../include/morbus.h"
#include "../include/strong_guard.h"

namespace infected {
static const char* const SEQUENCES[] = {"during", "fail", "success", "melee", "range"};
static int __fastcall sequence_named(void*, void*, const char* name) {
    for (int i = 0; i < 5; ++i)
        if (std::strlen(name) > std::strlen(SEQUENCES[i]) && !std::strcmp(name + std::strlen(name) - std::strlen(SEQUENCES[i]), SEQUENCES[i])) return 10 + i;
    return -1;
}
static std::string said, story, given, state_words;
static void __cdecl say(void*, void*, const char* format, ...) {
    char line[200];
    va_list words;
    va_start(words, format);
    vsprintf_s(line, format, words);
    va_end(words);
    said += std::string(line) + "|";
}
static bool did(const char* what) { return said.find(what) != std::string::npos; }
static const char* blow = "";
static const char* __fastcall name_of_blow(void*, void*) { return blow; }
static void* __fastcall make_damage(unsigned char* damage, void*, void*, void*, float amount, int, const char* attack, int) {
    std::memset(damage, 0, 0x94), *reinterpret_cast<float*>(damage + 0x30) = amount, blow = attack;
    return damage;
}
static float strength;
static void __fastcall measure(unsigned char* damage, void*, void*) { *reinterpret_cast<float*>(damage + 0x30) = strength; }
static float hurt;
static Vec hurt_at;
static bool own_place;
static void __fastcall take(void*, void*, unsigned char* damage) { hurt += *reinterpret_cast<float*>(damage + 0x30), hurt_at = *reinterpret_cast<Vec*>(damage + 0x10), own_place = damage[0x82]; }
static bool __fastcall captured(void*, void*, void*, const char*, const char*) { return true; }
static void* taken;
static bool __fastcall take_player(void*, void*, void* player, const char* bone, const char* sequence) { return taken = std::strcmp(bone, "ValveBiped.Bip01") || std::strcmp(sequence, "snatch") ? nullptr : player, true; }
static bool snatches = true;
static bool __fastcall snatch_attack(void*, void*, const char*) { return snatches; }
static bool __fastcall released(void*, void*, void*, bool tell) { return !tell; }
static int ends;
static void __fastcall end(void*, void*) { ++ends; }
static void __cdecl tell_story(void*, const char* who, const char* what) { story = std::string(who) + " " + what; }
static void __fastcall status(void*, void*, const char* name, int level, void*, int, int) { given += std::string(name) + " " + std::to_string(level) + ";"; }
static int immortal = -1;
static void __fastcall cannot_die(void*, void*, bool on) { immortal = on; }
static float last_blow, last_most;
static Vec last_force;
static int __fastcall harmed(void*, void*, unsigned char* damage) { return last_blow = *reinterpret_cast<float*>(damage + 0x30), last_most = *reinterpret_cast<float*>(damage + 0x4c), last_force = *reinterpret_cast<Vec*>(damage + 4), 7; }
static void* __fastcall copy_damage(void* to, void*, const void* from) { return std::memcpy(to, from, 0x94); }
static int played = -1, special = -1;
static void __fastcall play(void*, void*, int sequence, int) { played = sequence; }
static void __fastcall special_is(void*, void*, int sequence) { special = sequence; }
static void* foe;
static void* __fastcall the_foe(void*, void*) { return foe; }
static Vec stands, looks;
static void __fastcall stand(void* who, void*, const Vec* at) { if (who == the_player) stands = *at; }
static void __fastcall look(void*, void*, const Vec* angles) { looks = *angles; }
static Vec box[2] = {{-16, -16, 0}, {16, 16, 72}};
static const Vec* __fastcall least(void*, void*) { return &box[0]; }
static const Vec* __fastcall most(void*, void*) { return &box[1]; }
static int rays, point_hits, box_hits;
static Vec ray_from, ray_box;
static void __fastcall trace(void*, void*, const float* ray, unsigned mask, void* filter, float* out) {
    ++rays;
    const bool point = reinterpret_cast<const bool*>(ray)[0x30];
    ray_from = {ray[0] + ray[6], ray[1] + ray[7], ray[2] + ray[8]};
    if (!point) ray_box = {ray[9], ray[10], ray[11]};
    const bool hit = (point ? point_hits : box_hits) && mask == 0x200400b && !method<bool(__fastcall*)(void*, void*, void*, int)>(filter, 0)(filter, nullptr, the_player, 0);
    out[11] = hit ? 0.5f : 1.0f, out[13] = 0;
    for (int i = 0; i < 3; ++i) out[3 + i] = ray_from.x * !i + ray_from.y * (i == 1) + ray_from.z * (i == 2) + ray[3 + i] * out[11];
}
static void __fastcall begin_damage(void*, void*, void*, void*, bool) {}
static bool __fastcall act(void*, void*, const char* name, void* words, bool) { return state_words = std::string(name) + (words ? "+" : ""), true; }
static void __fastcall write_text(void*, void*, const char*, const char*) {}
static void __fastcall write_number(void*, void*, const char*, float) {}
static unsigned char words[0x28];
static void* __cdecl make_words(unsigned) { return words; }
static void* __fastcall name_words(void* self, void*, const char*) { return self; }
static bool over = true;
static bool __fastcall is_over(void*, void*) { return over; }
static int last_task;
static void __fastcall base_task(void*, void*, const int* task) { last_task = *task; }
static const Vec* __fastcall seen(void*, void*) { static Vec at; return &at; }
static void __fastcall turns(void*, void*, const Vec*, float) {}
static unsigned effects;
static void __fastcall add_effects(void*, void*, unsigned which) { effects |= which; }
static void __fastcall as_moved(void*, void*, void*) {}

// Of the ice
static std::string context;
static void* thought;
static float when;
static void* __fastcall think_later(void*, void*, void* function, float time, const char* name) { return thought = function, when = time, context = name ? name : "", nullptr; }
static float pushed, faded;
static Vec push_now;
static int broke;
static void __fastcall break_now(void*, void*, bool, const char*) {
    ++broke;
    const Vec hard = {10, 0, 0};
    push_now = hard;
}
static unsigned char arm[0x1000];
static std::string arm_model;
static int arm_at;
static void* __cdecl make_arm(const char* name, int) { return std::strcmp(name, "ent_attach") ? nullptr : arm; }
static int __cdecl load_model(const char* model, bool) { return arm_model = model, 3; }
static int __fastcall attachment(void*, void*, const char* name) { return !std::strcmp(name, "weapon_bow") ? 8 : !std::strcmp(name, "weapon_sword") ? 9 : -1; }
static void __fastcall hang(void*, void*, void*, int at, int) { arm_at = at; }
static int removed;
static void __cdecl remove(void* what) { removed += what == arm; }
static int __cdecl spawned(void*) { return 0; }
static bool __cdecl late() { return false; }
static void __cdecl set_late(bool) {}
static int guard = -1;
static void __fastcall guard_is(void*, void*, bool on) { guard = on; }
static bool stops;
static bool __fastcall stops_blow(void*, void*, void*) { return stops; }
static void* guard_data;
static void* __fastcall its_guard(void*, void*) { return guard_data; }
static bool hit_in_guard;
static bool __fastcall has_condition(void*, void*, int) { return hit_in_guard; }
static int __fastcall usual_schedule(void*, void*) { return 77; }
static int activity;
static void __fastcall does(void*, void*, int which) { activity = which; }

// Of the stone
static int woken = -1;
static void* __fastcall wakes(void*, void*, int group) { return woken = group, nullptr; }
static const char* __fastcall group_two(void*, void*, int which) { return which == 1 ? "12" : ""; }
static int __fastcall two_words(void*, void*) { return 2; }
static void* __fastcall beam_of(void* self, void*, void*, const char*) { return self; }
}  // namespace infected

static void cretas() {
    using namespace infected;
    static unsigned char creta[0x2400];
    static void* methods[900];
    *reinterpret_cast<void**>(creta) = methods, methods[449] = reinterpret_cast<void*>(nothing);
    const short guardian = *at<short*>(0x40d78100), captain = *at<short*>(0x40d780f8);
    const auto as = [&](const char* name) {  // Only the base of the spawn runs: the attacks are of nobody here.
        strcpy_s(reinterpret_cast<char*>(creta + 0x1764), 32, name), *reinterpret_cast<short*>(creta + 0x1794) = 0x7abc;
        at<void(__fastcall*)(void*, void*)>(0x401fd280)(creta, nullptr);
        return *reinterpret_cast<short*>(creta + 0x1794);
    };
    answer(0x402b2730, reinterpret_cast<void*>(beam_of)), answer(0x401d8080, reinterpret_cast<void*>(wakes));
    check(guardian != captain, "names of the Cretas");
    check(as("ice") == guardian && as("guardian_tower") == guardian && as("ice_boss") == captain && as("capitan_tower") == captain && as("actor") == 0x7abc, "the ones of ice do what the others do");
    engine_methods[52] = reinterpret_cast<void*>(two_words), engine_methods[53] = reinterpret_cast<void*>(group_two);
    unsigned& made = *at<unsigned*>(0x40d1c9d8);
    made = 0, run_command("creta_group_wake"), check(woken == -1, "no group yet");
    made = 1, run_command("creta_group_wake"), check(woken == 12, "a map wakes a group"), made = 0;
}

static void infected_ones() {
    using namespace infected;
    const struct { unsigned address; void* function; } answers[] = {
        {0x400d3430, reinterpret_cast<void*>(sequence_named)}, {0x408bcca0, reinterpret_cast<void*>(name_of_blow)}, {0x402cacc0, reinterpret_cast<void*>(make_damage)},
        {0x402ca0b0, reinterpret_cast<void*>(measure)}, {0x4010ff30, reinterpret_cast<void*>(infected::take)}, {0x4003d580, reinterpret_cast<void*>(nothing)}, {0x400383c0, reinterpret_cast<void*>(copy_damage)},
        {0x4065dae0, reinterpret_cast<void*>(infected::captured)}, {0x4065c440, reinterpret_cast<void*>(snatch_attack)}, {0x4065d740, reinterpret_cast<void*>(released)},
        {0x4065c310, reinterpret_cast<void*>(nothing)}, {0x40467590, reinterpret_cast<void*>(tell_story)}, {0x403b32f0, reinterpret_cast<void*>(cannot_die)}, {0x403deb40, reinterpret_cast<void*>(harmed)},
        {0x403a43f0, reinterpret_cast<void*>(special_is)}, {0x403a4440, reinterpret_cast<void*>(nothing_8)}, {0x40842200, reinterpret_cast<void*>(as_moved)}, {0x40025810, reinterpret_cast<void*>(seen)},
        {0x40081160, reinterpret_cast<void*>(turns)}, {0x4010ceb0, reinterpret_cast<void*>(stand)}, {0x4010cfe0, reinterpret_cast<void*>(nothing_4)}, {0x4010d210, reinterpret_cast<void*>(nothing_4)},
        {0x407214a0, reinterpret_cast<void*>(infected::look)}, {0x405511d0, reinterpret_cast<void*>(nothing_4)}, {0x400f2b90, reinterpret_cast<void*>(nothing_4)}, {0x407e3cf0, reinterpret_cast<void*>(begin_damage)},
        {0x407ef540, reinterpret_cast<void*>(infected::act)}, {0x408b5930, reinterpret_cast<void*>(write_text)}, {0x408b5aa0, reinterpret_cast<void*>(write_number)}, {0x408b4870, reinterpret_cast<void*>(make_words)},
        {0x408b4990, reinterpret_cast<void*>(name_words)}, {0x408b5fb0, reinterpret_cast<void*>(nothing)}, {0x403cc780, reinterpret_cast<void*>(infected::base_task)}, {0x403d43c0, reinterpret_cast<void*>(infected::base_task)},
        {0x40117a30, reinterpret_cast<void*>(add_effects)}, {0x40118100, reinterpret_cast<void*>(think_later)}, {0x401180a0, reinterpret_cast<void*>(nothing_4)}, {0x403d2de0, reinterpret_cast<void*>(nothing)},
        {0x403d5550, reinterpret_cast<void*>(nothing)}, {0x400243a0, reinterpret_cast<void*>(nothing_4)}, {0x404b9420, reinterpret_cast<void*>(nothing)}, {0x404b9be0, reinterpret_cast<void*>(break_now)},
        {0x406a5920, reinterpret_cast<void*>(make_arm)}, {0x40114940, reinterpret_cast<void*>(load_model)}, {0x400d44a0, reinterpret_cast<void*>(infected::attachment)}, {0x402f9b60, reinterpret_cast<void*>(infected::remove)},
        {0x402fac60, reinterpret_cast<void*>(spawned)}, {0x40114ff0, reinterpret_cast<void*>(late)}, {0x40115000, reinterpret_cast<void*>(set_late)}, {0x400d00a0, reinterpret_cast<void*>(nothing)},
        {0x40103050, reinterpret_cast<void*>(nothing)}, {0x4010d170, reinterpret_cast<void*>(nothing_4)}, {0x4010cb60, reinterpret_cast<void*>(nothing_8)}, {0x40118320, reinterpret_cast<void*>(nothing_4)},
        {0x40396ca0, reinterpret_cast<void*>(guard_is)}, {0x403973b0, reinterpret_cast<void*>(its_guard)}, {0x4002e740, reinterpret_cast<void*>(has_condition)}, {0x40399f70, reinterpret_cast<void*>(usual_schedule)},
        {0x4039a1c0, reinterpret_cast<void*>(infected::base_task)}, {0x40029f70, reinterpret_cast<void*>(does)}, {0x40994755, reinterpret_cast<void*>(_stricmp)},
    };
    for (const auto& one : answers) answer(one.address, one.function);
    engine_methods[40] = reinterpret_cast<void*>(say);
    static void *trace_methods[8], *collision_methods[8];
    static void* tracer[] = {trace_methods};
    static void* files_methods[8];
    static void* files[] = {files_methods};
    files_methods[6] = reinterpret_cast<void*>(one_argument), *at<void**>(0x40d6eee0) = files;
    trace_methods[4] = reinterpret_cast<void*>(infected::trace);
    collision_methods[1] = reinterpret_cast<void*>(least), collision_methods[2] = reinterpret_cast<void*>(most);
    *at<void**>(0x40d6ee78) = tracer;
    auto* player = static_cast<unsigned char*>(the_player);
    void* const collision_before = *reinterpret_cast<void**>(player + 0x104);
    *reinterpret_cast<void**>(player + 0x104) = collision_methods;
    ours(player, 224, reinterpret_cast<void*>(infected::status)), ours(player, 140, reinterpret_cast<void*>(nothing_4));
    auto is_variation = [](unsigned char* one, const char* name) { strcpy_s(reinterpret_cast<char*>(one + 0x1764), 32, name); };
    auto spawn = [](unsigned char* one) { ours(one, 449, reinterpret_cast<void*>(nothing)), method<void(__fastcall*)(void*, void*)>(one, 26)(one, nullptr); };
    auto kind = [](unsigned char* one) { return method<int(__cdecl*)()>(one, 58)(); };
    auto start = [](void* one, int task) { method<void(__fastcall*)(void*, void*, const int*)>(one, npc::START_TASK)(one, nullptr, &task); };
    auto run = [](void* one, int task) { method<void(__fastcall*)(void*, void*, const int*)>(one, npc::RUN_TASK)(one, nullptr, &task); };
    static unsigned lives[2];
    static unsigned char scramble[2] = {0x5a, 0x5a};
    auto set_life = [&](unsigned char* one, int which, unsigned value) {
        scramble[which] = 0x5a, lives[which] = value ^ 0x5a5a5a5a;
        *reinterpret_cast<unsigned**>(one + npc::HEALTH) = &lives[which], *reinterpret_cast<unsigned char**>(one + npc::HEALTH + 4) = &scramble[which];
    };
    float& now = *reinterpret_cast<float*>(globals + 0x0c);
    now = 5000, *reinterpret_cast<int*>(globals + 0x14) = 1, player[0x9c] = 0, player_angles = {};

    // The worm
    unsigned char *worm = create("npc_worm"), *raw = create("npc_morbus"), *ice = create("npc_deathfreeze");
    if (!worm || !raw || !ice) return;
    check(!std::strcmp(method<const char*(*)()>(worm, 9)(), "CNPC_Worm") && kind(worm) == 0x6f, "the worm");
    is_variation(worm, "sperma_red"), effects = 0, spawn(worm), check(!worm[0x2074] && effects == 0x50, "is an enemy without a shadow");
    is_variation(worm, "sperma"), spawn(worm), check(worm[0x2074] == 1, "or nobody's");

    // The giant holds a player.
    auto* giant = reinterpret_cast<morbus::Morbus*>(raw);
    check(!std::strcmp(method<const char*(*)()>(raw, 9)(), "CNPC_Morbus") && kind(raw) == 0x6c && method<bool(__fastcall*)(void*, void*)>(raw, npc::SCHEDULES_LOADED)(raw, nullptr), "the infected");
    is_variation(raw, "normal"), spawn(raw), check(!*reinterpret_cast<void**>(raw + npc::SNATCH), "the common ones hold nobody");
    is_variation(raw, "PESTIS"), spawn(raw);
    auto* capture = *reinterpret_cast<morbus::Capture**>(raw + npc::SNATCH);
    check(capture && giant->during == 10 && giant->fail == 11 && giant->success == 12 && giant->melee == 13 && giant->range == 14, "the giant does");
    if (!capture) return;
    placed = 1, places[0] = {the_player, {100, 0, 0}};
    place(raw, 40, {0, 0, 0});
    ours(raw, 18, reinterpret_cast<void*>(position_of)), ours(raw, 19, reinterpret_cast<void*>(angles_of)), ours(raw, 114, reinterpret_cast<void*>(the_foe)), ours(raw, 770, reinterpret_cast<void*>(play));
    ours(raw, npc::TASK_COMPLETE, reinterpret_cast<void*>(task_done)), ours(raw, npc::IS_ACTIVITY_FINISHED, reinterpret_cast<void*>(infected::is_over)), ours(raw, npc::AUTO_MOVEMENT, reinterpret_cast<void*>(nothing_8));
    void** const holds = *reinterpret_cast<void***>(capture);
    holds[2] = reinterpret_cast<void*>(take_player), holds[17] = reinterpret_cast<void*>(infected::end);
    *reinterpret_cast<unsigned*>(capture->base + 4) = *reinterpret_cast<unsigned*>(raw + 0x358);
    int& count_held = *reinterpret_cast<int*>(capture->base + 0x14);
    count_held = 0;
    set_life(raw, 0, 50000), set_life(player, 1, 3000);
    raw[0x9c] = 0;
    static unsigned char damage[0x100];
    auto& amount = *reinterpret_cast<float*>(damage + 0x30);
    auto lands = [&](const char* name) { blow = name, taken = nullptr, method<void(__fastcall*)(void*, void*, void*, void*)>(raw, 70)(raw, nullptr, damage, the_player); };
    tasks_done = 0, amount = 100;
    lands("morbus_pestis_attack_front"), check(!taken, "another blow does not hold");
    amount = 3000, lands("morbus_pestis_attack_snatch_begin"), check(!taken, "nor one that kills");
    amount = 100, lands("morbus_pestis_attack_snatch_begin");
    check(taken == the_player && did("cc_camera_to_entity_attachment_on ") && did("Attachment_CAM Attachment_CAM_TARGET;") && tasks_done == 1, "takes the player");
    said.clear();
    auto held = [&] { return method<bool(__fastcall*)(void*, void*, void*, const char*, const char*)>(capture, 16)(capture, nullptr, the_player, "snatch", "x"); };
    auto think = [&] { method<void(__fastcall*)(void*, void*)>(capture, 5)(capture, nullptr); };
    auto let_go = [&] { said.clear(), story.clear(), given.clear(), state_words.clear(); return method<bool(__fastcall*)(void*, void*, void*, bool)>(capture, 21)(capture, nullptr, the_player, true); };
    check(held() && did("cc_pestis_disable_input_start") && did("cc_pestis_minigame_ui 1"), "who sees the keys");
    count_held = 1, strength = 200, hurt = 0;
    now += 0.5f, think(), check(hurt == 0, "not yet hurt");
    now += 0.6f, think(), check(hurt == 200 && own_place && near_to(hurt_at.x, 100), "hurt each second");
    run_command("pestis_key_input"), think(), check(!capture->freed, "one key is not enough");
    for (int i = 0; i < 9; ++i) run_command("pestis_key_input");
    now += 1, think(), check(capture->freed && hurt == 200, "ten are");
    static unsigned char motor[0x100];
    *reinterpret_cast<void**>(raw + npc::MOTOR) = motor;
    int &sequence = *reinterpret_cast<int*>(raw + npc::SEQUENCE), &does_now = *reinterpret_cast<int*>(raw + npc::ACTIVITY);
    sequence = giant->during, does_now = 5, run(raw, 0xe0), check(!does_now && special == -1, "holds for three seconds");
    now += 1, said.clear(), run(raw, 0xe0), check(special == giant->fail && activity == 0x461 && did("cc_pestis_minigame_ui 0") && did("attachment_off"), "and fails");
    sequence = giant->fail, tasks_done = 0, run(raw, 0xe0), check(ends == 1 && tasks_done == 1, "until the end");
    check(let_go() && given == "status_weakness 2;" && story == "npc_idiot pestis_snatch_fail" && state_words.empty(), "the player broke free");
    // Not free: thrown to the ground in front of it.
    held(), special = -1, sequence = giant->during, now += 3.1f, run(raw, 0xe0), check(special == giant->success, "or does not fail");
    box_hits = point_hits = 0, rays = 0, hurt = 0, strength = 500;
    check(let_go() && story == "npc_idiot pestis_snatch_success" && state_words == "DamageDownBegin+" && hurt == 500 && given.empty(), "thrown down");
    check(rays == 2 && near_to(stands.x, 0) && near_to(stands.z, 10) && near_to(ray_box.x, 16) && near_to(ray_box.z, 36), "no ground in front, stays with it");
    held(), box_hits = 1, rays = 0, let_go(), check(rays == 1 && near_to(stands.x, 100) && near_to(stands.z, -25), "on the ground in front");
    held(), box_hits = 0, point_hits = 1, rays = 0, let_go(), check(rays == 2 && near_to(stands.x, 100) && near_to(ray_from.z, 30) && near_to(looks.y, 0), "or on what a line finds");
    // Two blows more than the player has: left with one point.
    held(), said.clear(), strength = 9000, hurt = 0, now += 1.1f, think(), check(hurt == 0 && (lives[1] ^ scramble[1] * 0x1010101u) == 1 && did("disable_input_finish") && !capture->hurts, "left with one point of life");
    // The hook that would kill it waits until it lets go.
    auto harm = [&](const char* name) { blow = name; return method<int(__fastcall*)(void*, void*, void*)>(raw, 347)(raw, nullptr, damage); };
    *reinterpret_cast<unsigned*>(damage + 0x2c) = *reinterpret_cast<unsigned*>(player + 0x358);
    immortal = -1, amount = 60000, harm("x"), check(immortal == -1 && !capture->owner_dies, "dies of a common blow");
    *reinterpret_cast<unsigned*>(damage + 0x3c) = 0x8000000, harm("x"), check(immortal == 1 && capture->owner_dies, "not yet of a hook");
    let_go(), check(immortal == 0, "then it can die");
    // The pillar
    auto begins = [&] { method<void(__fastcall*)(void*, void*, void*)>(raw, 293)(raw, nullptr, nullptr); };
    foe = the_player, sequence = giant->melee, played = -1, begins(), check(played == -1, "swings at who is near");
    places[0].at = {500, 0, 0}, begins(), check(played == giant->range, "throws at who is far");
    // A small one, kicked
    is_variation(raw, "mini"), given.clear(), amount = 10, set_life(raw, 0, 800), places[0].at = {300, 0, 0};
    check(harm("lann_attack_1") == 7 && last_blow == 10, "a common blow");
    check(harm("lann_kick_01") == 7 && last_blow == 800 && near_to(last_most, 6.5f) && near_to(last_force.x, 1) && given == "status_tabes_def 1;" && amount == 10, "a kick breaks it and protects who is near");
    places[0].at = {600, 0, 0}, given.clear(), harm("lann_kick_01"), check(given.empty(), "not who is far");
    static unsigned char navigator[0x100];
    *reinterpret_cast<void**>(raw + npc::NAVIGATOR) = navigator, *reinterpret_cast<unsigned*>(raw + 0xe7c) = 7, tasks_done = 0, last_task = 0;
    start(raw, 0x2f), check(tasks_done == 1 && *reinterpret_cast<unsigned*>(raw + 0xe7c) == 5 && !last_task, "it walks");
    is_variation(raw, "normal"), start(raw, 0x2f), check(last_task == 0x2f, "the others run");

    // The guard that stays up
    is_variation(raw, "strong_ice");
    auto* mind = method<unsigned char*(__fastcall*)(void*, void*, const char*)>(raw, 759)(raw, nullptr, "npc_morbus");
    check(mind && !std::strcmp(method<const char*(*)()>(mind, 33)(), "CAI_ScriptBehaviorStrongGuard") && method<bool(__fastcall*)(void*, void*)>(mind, 67)(mind, nullptr), "guards again");
    if (mind) {
        *reinterpret_cast<void**>(mind + 4) = raw;
        auto choose = [&] { return method<int(__fastcall*)(void*, void*)>(mind, 26)(mind, nullptr); };
        ours(raw, 386, reinterpret_cast<void*>(stops_blow)), ours(raw, npc::SELECT_SEQUENCE, reinterpret_cast<void*>(one_sequence));
        hit_in_guard = true, guard_data = nullptr, check(choose() == 77, "without a guard, as the others");
        guard_data = mind, check(choose() == strong_guard::HIT_TO_DURING, "a blow in the guard");
        raw[0x204c] = 1, check(choose() == 77, "not when it is off"), raw[0x204c] = 0;
        hit_in_guard = false, check(choose() == 77, "nor without a blow");
        auto begin = [&](int task) { method<void(__fastcall*)(void*, void*, const int*)>(mind, 28)(mind, nullptr, &task); };
        stops = true, begin(0x186a9), check(guard == 1 && activity == 0x55f, "stops it and stays up");
        stops = false, begin(0x186a9), check(guard == 0, "or not, from behind");
        begin(0x186aa), check(last_task == 0x186aa, "the rest as the others");
    }

    // The ice
    auto* frozen_one = reinterpret_cast<death_freeze::DeathFreeze*>(ice);
    check(!std::strcmp(method<const char*(*)()>(ice, 9)(), "CNPC_DeathFreeze") && kind(ice) == 0x75, "the one of ice");
    place(ice, 41, {0, 0, 0}), place(arm, 42, {});
    is_variation(ice, "valiant"), spawn(ice), check(frozen_one->pieces.keeps_body && frozen_one->shoulder == 0xffffffff, "whole");
    method<void(__fastcall*)(void*, void*)>(ice, 27)(ice, nullptr), check(frozen_one->pieces.owner == ice, "its pieces");
    static void* arm_methods[60];
    *reinterpret_cast<void**>(arm) = arm_methods;
    arm_methods[2] = reinterpret_cast<void*>(handle_at), arm_methods[8] = reinterpret_cast<void*>(nothing_4), arm_methods[27] = arm_methods[35] = reinterpret_cast<void*>(nothing), arm_methods[37] = reinterpret_cast<void*>(hang);
    auto event = [&](const char* name) {
        const struct { int id; const char* options; } what = {at<int(__cdecl*)(const char*)>(0x401683e0)(name), ""};
        method<void(__fastcall*)(void*, void*, const void*)>(ice, npc::ANIM_EVENT)(ice, nullptr, &what);
    };
    event("AE_DEATHFREEZE_SHOULDER_BOW"), check(arm_at == 8 && arm_model == "models/weapon/_monster/bow/bow_deathfreeze_valiant.mdl" && !removed && frozen_one->shoulder != 0xffffffff, "the bow on the shoulder");
    event("AE_DEATHFREEZE_SHOULDER_SWORD"), check(arm_at == 9 && arm_model == "models/weapon/_monster/sword/sword_deathfreeze_valiant.mdl" && removed == 1, "then the sword");
    is_variation(ice, "shaman"), arm_model.clear(), event("AE_DEATHFREEZE_SHOULDER_BOW"), check(arm_model.empty(), "only of the valiant");
    auto legal = [&](Vec from, Vec to) { return method<bool(__fastcall*)(void*, void*, const Vec*, const Vec*, const Vec*)>(ice, 595)(ice, nullptr, &from, &from, &to); };
    check(legal({0, 0, 300}, {300, 0, 0}) && !legal({0, 0, 0}, {300, 0, 300}) && !legal({0, 0, 50}, {300, 0, 0}) && !legal({0, 0, 600}, {300, 0, 0}) && !legal({0, 0, 300}, {100, 0, 0}) && !legal({0, 0, 300}, {900, 0, 0}), "jumps only down");
    auto dies = [&] { context.clear(), thought = nullptr, method<void(__fastcall*)(void*, void*, void*)>(ice, 75)(ice, nullptr, damage); };
    ice[0x1b04] = 1, dies(), check(!thought && removed == 2, "a boss does not break"), ice[0x1b04] = 0;
    dies(), check(thought && context == "DiePropThink" && near_to(when, now + 1), "breaks a second later");
    auto gone = [&] { effects = 0, method<void(__fastcall*)(void*, void*)>(ice, 788)(ice, nullptr); return effects == 0x20; };
    check(!gone(), "still there");
    if (thought) reinterpret_cast<void(__fastcall*)(void*, void*)>(thought)(ice, nullptr);
    check(broke == 1 && frozen_one->broken && gone(), "in pieces");
    *reinterpret_cast<void**>(player + 0x104) = collision_before;
}
