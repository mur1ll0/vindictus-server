// The Aes Sidhe, what she calls, her spears and the debris of the wide area attacks in the patched DLL. Part of entities.cpp.
#pragma once
#include "../include/aessidhe.h"

namespace sidhe {
static const char* TRIGGERS[] = {"trig_potal_warning_a_1", "trig_potal_warning_b_1", "trig_potal_warning_c_1", "trig_potal_warning_d_1", "trig_potal_normal_a_1",
                                 "trig_potal_normal_b_1", "trig_potal_normal_c_1", "trig_potal_normal_d_1", "trig_vacuum_run_success_a", "trig_vacuum_run_success_b",
                                 "trig_vacuum_run_success_c", "trig_vacuum_run_success_d", "trig_hook_up", "trig_hook_down", "trig_npc_wall_on", "trig_npc_wall_off",
                                 "trig_potal_plane_a_on", "trig_potal_plane_a_off"};
constexpr int COUNT = 18;
static unsigned char triggers[COUNT][0x400];
static void *trigger_methods[700], *prop_methods[400];
static std::string seen;  // What was done to the triggers, in order
static const char* name_of(void* trigger) {
    for (int i = 0; i < COUNT; ++i)
        if (trigger == triggers[i]) return TRIGGERS[i];
    return "?";
}
static void __fastcall touched(void* self, void*, void*) { seen += std::string(name_of(self)) + ";"; }
static void __fastcall enabled(void* self, void*) { seen += std::string("+") + name_of(self) + ";"; }
static void __fastcall disabled(void* self, void*) { seen += std::string("-") + name_of(self) + ";"; }
static void* __fastcall in_the_map(void*, void*, void*, const char* name, void*, void*, void*, void*) {
    for (int i = 0; i < COUNT; ++i)
        if (!std::strcmp(TRIGGERS[i], name)) return triggers[i];
    return nullptr;
}
static unsigned char *boss, *summon, maker[0x600], prop[0x1000];
static void* __fastcall by_class(void*, void*, void* after, const char* name) {
    if (after) return nullptr;
    return !std::strcmp(name, "npc_aessidhe") ? boss : !std::strcmp(name, "npc_template_maker") ? maker : !std::strcmp(name, "npc_aessidhe_summon") ? summon : nullptr;
}
static int made;
static void __fastcall make_npc(void* self, void*, void*) { made += self == maker; }
static int mode;
static int __fastcall mode_now(void*, void*) { return mode; }
static int number_of(const char* name) { return !std::strcmp(name, "mode_attack_1") ? 1 : !std::strcmp(name, "mode_attack_2") ? 2 : !std::strcmp(name, "mode_vaccum") ? 3 : 9; }
static int __fastcall mode_named(void*, void*, const char* name) { return number_of(name); }
static void __fastcall enter_mode(void*, void*, const char* name) { mode = number_of(name); }
static std::string done;
static void __cdecl tell_mission(int, const char* what) { done += std::string(what) + ";"; }
static void* enemy;
static void __fastcall enemy_set(void*, void*, void* who, bool) { enemy = who; }
static bool breaking;
static bool __fastcall is_breaking(void*, void*) { return breaking; }
static std::string spear_moves, spear_model;
static void* __cdecl create_one(const char* name, int) { return std::strcmp(name, "prop_aessidhe_spear") ? nullptr : prop; }
static int __fastcall sequence_named(void*, void*, const char* name) { return spear_moves += std::string(name) + ";", 5; }
static void __fastcall model_set(void*, void*, const char* name) { spear_model = name; }
static int attached, off, on;
static void __fastcall parent_set(void*, void*, void* parent, int, int) { attached += parent ? 1 : -1; }
static void __fastcall turned_off(void* self, void*, void*) { ++off, static_cast<unsigned char*>(self)[0x990] = 1; }
static void __fastcall turned_on(void* self, void*, void*) { ++on, static_cast<unsigned char*>(self)[0x990] = 0; }
static unsigned char raze[0x800];
static float width_of(const unsigned char* beam) { return *reinterpret_cast<const float*>(beam + 0x76c); }
static std::string who_plays = "CHeroesPlayer";  // Class of the player
static const char* class_of_player() { return who_plays.c_str(); }
static int spears_let_go, counters;
static void __fastcall let_spear_go(void*, void*) { ++spears_let_go; }
static void __fastcall count_scars(void*, void*) { ++counters; }
static std::string recorded;
static void __cdecl record(void* player, int event, void* attacker, void* victim, unsigned char* arguments) {
    unsigned short name;
    at<void*(__fastcall*)(void*, void*, const char*)>(0x4076de70)(&name, nullptr, "TakeDamageInfo");
    const bool named = arguments[0] == 1 && *reinterpret_cast<unsigned short*>(arguments + 0x84) == name && *reinterpret_cast<void**>(arguments + 0xc4) == at<void*>(0x40e07508);
    if (player == the_player && attacker == the_player && victim == boss && event == 1 && named) recorded += std::to_string(static_cast<int>((*reinterpret_cast<float**>(arguments + 4))[12])) + ";";
}
static std::string asked_client;
static void __cdecl ask_client(void*, void*, const char* format, ...) { asked_client = format; }
static unsigned raze_handle;
static int beams_made, beams_fired, beams_stopped, beams_traced;
static void* __fastcall make_beam(unsigned char* self, void*, void*, const char*) { return ++beams_made, std::memset(self, 0, 0x9c), *reinterpret_cast<unsigned*>(self + 0x54) = raze_handle, self[0x5c] = 0, self; }
static void __fastcall fire_beam(unsigned char* self, void*, int) { ++beams_fired, self[0x5c] = 1; }
static void __fastcall stop_beam(unsigned char* self, void*) { ++beams_stopped, self[0x5c] = 0; }
static void __fastcall trace_beam(void*, void*) { ++beams_traced; }
static std::string beam_text;
static void __fastcall beam_word(void*, void*, const char* text) { beam_text += std::string(text) + ";"; }
static std::string player_action = "BattleIdle";
static void* __fastcall itself(void* self, void*) { return self; }
static const char* __fastcall action_name(void*, void*) { return player_action.c_str(); }
static bool __fastcall force(void*, void*, const char* name, int, bool) { return player_action = name, true; }
static Vec pushed;
static void __fastcall push(void*, void*, const Vec* speed) { pushed = *speed; }
static int locked;
static void __fastcall lock(void*, void*, bool yes) { locked += yes ? 1 : -1; }
static bool __fastcall untouchable(void*, void*, int) { return false; }
static int schedule_set, group;
static bool __fastcall set_schedule(void*, void*, int which) { return schedule_set = which, true; }
static void __fastcall set_group(void*, void*, int which) { group = which; }
static unsigned effects_on, flags_on;  // Of the last one: what is drawn, and FL_*
static void __fastcall effects_added(void*, void*, unsigned which) { effects_on |= which; }
static void __fastcall effects_removed(void*, void*, unsigned which) { effects_on &= ~which; }
static void __fastcall flags_added(void*, void*, unsigned which) { flags_on |= which; }
static float next_think = -2;
static void __fastcall set_think(void*, void*, float when, const char*) { next_think = when; }
static Vec gone_to;
static void __fastcall goes(void*, void*, const Vec* at, const Vec*, const Vec*) { gone_to = *at; }
static int activity;
static void __fastcall play(void*, void*, int which, bool) { activity = which; }
static float suffered;
static int __fastcall suffer(void*, void*, float* damage) { return suffered = damage[12], 1; }
static Vec floor_at;
static Vec* __fastcall floor_of(void*, void*, Vec* at) { return *at = floor_at, at; }
static int lifted;
static void __fastcall lift(void*, void*, const Vec*, bool, bool) { ++lifted; }
static int __cdecl drop(void*, unsigned) { return 1; }
static int captured;
static bool __fastcall captures(void*, void*, const char* action) { return !std::strcmp(action, "aessidhe_attack_float_dash_front"); }
static bool __fastcall base_take(void*, void*, void*, const char* bone, const char* attachment) { return captured += !std::strcmp(bone, "ValveBiped.Bip01") && !std::strcmp(attachment, "snatch"), true; }
static const char* __fastcall damage_action(void*, void*) { return "aessidhe_attack_float_dash_front"; }
static void listed(void* entity, int index) {
    const unsigned serial = 7;
    auto* line = *at<unsigned char**>(0x40cb3740) + index * 0x10 + 4;
    *reinterpret_cast<void**>(line) = entity, *reinterpret_cast<unsigned*>(line + 4) = serial;
    *reinterpret_cast<unsigned*>(static_cast<unsigned char*>(entity) + 0x358) = index | serial << 14;
}
}  // namespace sidhe

// To turn is answered for by the tests that come before: this one gives the function of the DLL back for a while.
constexpr unsigned TURN = 0x4010cfe0, TURNED_IN_THE_MAP = 0x401164e0, ACTIVATE_BASE = 0x403ab640;
static unsigned char turn_of_the_dll[5];
static void keep_turn_of_the_dll() { std::memcpy(turn_of_the_dll, at<void*>(TURN), 5); }
static void turned_for_good(unsigned char* one) {
    constexpr unsigned ANSWERED[] = {TURN, TURNED_IN_THE_MAP, ACTIVATE_BASE};
    unsigned char kept[std::size(ANSWERED)][5];
    for (size_t i = 0; i < std::size(ANSWERED); ++i) std::memcpy(kept[i], at<void*>(ANSWERED[i]), 5);
    std::memcpy(at<void*>(TURN), turn_of_the_dll, 5);
    answer(TURNED_IN_THE_MAP, reinterpret_cast<void*>(nothing_4)), answer(ACTIVATE_BASE, reinterpret_cast<void*>(nothing));
    const Vec angles[] = {{0, 90, 0}, {0, 45, 0}};
    std::string before(reinterpret_cast<char*>(one), 0x500);
    const auto changed = [&] { return std::memcmp(one, before.data(), before.size()) != 0; };
    const auto turn = [&](const Vec& to) { at<void(__fastcall*)(void*, void*, const Vec*)>(TURN)(one, nullptr, &to); };
    turn(angles[0]);
    check(changed(), "it turns until it is active");
    method<void(__fastcall*)(void*, void*)>(one, 35)(one, nullptr);
    before.assign(reinterpret_cast<char*>(one), 0x500);
    turn(angles[1]);
    check(!changed(), "and not any more afterwards");
    for (size_t i = 0; i < std::size(ANSWERED); ++i) std::memcpy(at<void*>(ANSWERED[i]), kept[i], 5);
}

static void lady_of_the_void() {
    using namespace sidhe;
    using namespace aessidhe;
    answer(0x40489760, reinterpret_cast<void*>(as_it_is));
    const Table* beams_table = table_of("CRazeEntity");
    const unsigned char* sent_width = property(beams_table, "m_hullSize");
    check(beams_table && beams_table->count == 6 && sent_width && property(beams_table, "m_showCycle") && property(beams_table, "baseclass"), "network table of the beams");
    if (unsigned char* beam = create("raze_entity")) check(width_of(beam) == 20, "a beam of the 1.69 keeps its width");
    boss = create("npc_aessidhe"), summon = create("npc_aessidhe_summon");
    unsigned char *spear = create("prop_aessidhe_spear"), *debris = create("prop_wide_atk_debris");
    if (!boss || !summon || !spear || !debris) return;
    auto* lady = reinterpret_cast<Boss*>(boss);
    auto* called = reinterpret_cast<Summon*>(summon);
    const auto name = [](void* one) { return method<const char*(*)()>(one, 9)(); };
    check(!std::strcmp(name(boss), "CNPC_Aessidhe") && !std::strcmp(name(summon), "CNPC_Aessidhe_Summon") && !std::strcmp(name(spear), "CAessidheSpear") &&
              !std::strcmp(name(debris), "CPropWideAreaAttackDebris"), "class names");
    check(method<int(*)()>(debris, 311)() == 1, "the debris is an obstacle");
    for (void* one : {static_cast<void*>(boss), static_cast<void*>(summon)}) check(method<bool(__fastcall*)(void*, void*)>(one, npc::SCHEDULES_LOADED)(one, nullptr), "schedules of the Aes Sidhe");
    std::fflush(stdout);

    auto event = [&](void* one, const char* name, const char* options) {
        const struct { int id; const char* options; } said = {at<int(__cdecl*)(const char*)>(0x401683e0)(name), options};
        method<void(__fastcall*)(void*, void*, const void*)>(one, npc::ANIM_EVENT)(one, nullptr, &said);
    };
    auto task = [&](int slot, int which) { method<void(__fastcall*)(void*, void*, const int*)>(boss, slot)(boss, nullptr, &which); };
    auto call = [&](void* one, int slot) { method<void(__fastcall*)(void*, void*)>(one, slot)(one, nullptr); };
    auto has = [&](int condition) { return at<bool(__fastcall*)(void*, void*, int)>(0x4002e740)(boss, nullptr, condition); };
    auto choose = [&](void* one) { return method<int(__fastcall*)(void*, void*)>(one, npc::SELECT_SCHEDULE)(one, nullptr); };

    const struct { unsigned at; void* to; } answers[] = {
        {0x401523e0, in_the_map}, {0x40151b20, by_class}, {0x401d87e0, make_npc}, {0x403a5860, mode_now}, {0x403cebc0, mode_named}, {0x403cee00, enter_mode}, {0x4035faa0, tell_mission},
        {0x403c6680, enemy_set}, {0x40654540, is_breaking}, {0x406a5920, create_one}, {0x402fac60, one_argument}, {0x400d3430, sequence_named}, {0x40275c80, nothing_4},
        {0x4010d170, nothing_4}, {0x4010d210, nothing_4}, {0x40114940, nothing_c}, {0x402b2730, make_beam}, {0x402b2690, fire_beam}, {0x402b26e0, stop_beam}, {0x402b3210, trace_beam},
        {0x402b2030, beam_word}, {0x402b2050, beam_word}, {0x402b2060, beam_word}, {0x405380a0, itself}, {0x407e3330, itself}, {0x407e3240, action_name}, {0x407ef540, force},
        {0x405511d0, lock}, {0x40116850, push}, {0x407214a0, nothing_4}, {0x4004a000, set_schedule}, {0x40118370, set_group}, {0x401181b0, set_think}, {0x403deb40, suffer},
        {0x403a6830, floor_of}, {0x403d4170, lift}, {0x402fb650, drop}, {0x4065c440, captures}, {0x4065c4a0, base_take}, {0x408bcca0, damage_action}, {0x403a4440, nothing_8},
        {0x403e1db0, nothing}, {0x403b8f50, nothing_4}, {0x403b9de0, nothing_4}, {0x403c1040, nothing}, {0x403da840, some_schedule}, {0x403d7a90, nothing_4}, {0x403baae0, nothing},
        {0x403bab10, nothing_4}, {0x40136190, nothing_4}, {0x40135f40, nothing_4}, {0x40029f70, want}, {0x400d3ca0, one_sequence}, {0x400d3cc0, nothing_12}, {0x400fd1b0, itself},
        {0x400d26d0, nothing_c}, {0x40842200, nothing_4}, {0x4001ab40, nothing_4}, {0x4010cb60, nothing_8}, {0x400d44a0, attachment_of},
        {0x40117a30, effects_added}, {0x400381a0, effects_removed}, {0x401178b0, flags_added},
    };
    for (const auto& a : answers) answer(a.at, a.to);
    for (void* one : {static_cast<void*>(boss), static_cast<void*>(summon)}) {
        ours(one, 18, reinterpret_cast<void*>(position_of)), ours(one, 19, reinterpret_cast<void*>(angles_of)), ours(one, 449, reinterpret_cast<void*>(nothing));
        ours(one, npc::TASK_COMPLETE, reinterpret_cast<void*>(task_done)), ours(one, npc::IS_ACTIVITY_FINISHED, reinterpret_cast<void*>(finished));
        ours(one, npc::AUTO_MOVEMENT, reinterpret_cast<void*>(nothing_8)), ours(one, npc::SELECT_SEQUENCE, reinterpret_cast<void*>(one_sequence));
        ours(one, npc::TELEPORT, reinterpret_cast<void*>(goes)), ours(one, npc::PLAY_ACTIVITY, reinterpret_cast<void*>(play));
    }
    trigger_methods[2] = reinterpret_cast<void*>(handle_at), trigger_methods[18] = reinterpret_cast<void*>(position_of), trigger_methods[npc::TOUCH] = reinterpret_cast<void*>(touched);
    trigger_methods[244] = reinterpret_cast<void*>(enabled), trigger_methods[245] = reinterpret_cast<void*>(disabled);
    prop_methods[2] = reinterpret_cast<void*>(handle_at), prop_methods[28] = reinterpret_cast<void*>(model_set), prop_methods[21] = prop_methods[110] = reinterpret_cast<void*>(nothing_4);
    prop_methods[35] = reinterpret_cast<void*>(nothing), prop_methods[37] = reinterpret_cast<void*>(parent_set), prop_methods[321] = reinterpret_cast<void*>(turned_off);
    prop_methods[322] = reinterpret_cast<void*>(turned_on);
    placed = 1, places[0] = {the_player, {1000, 0, 0}};
    ours(the_player, 387, reinterpret_cast<void*>(untouchable));
    ours(the_player, 9, reinterpret_cast<void*>(class_of_player));
    for (int i = 0; i < COUNT; ++i) *reinterpret_cast<void**>(triggers[i]) = trigger_methods, listed(triggers[i], 30 + i);
    *reinterpret_cast<void**>(prop) = prop_methods, *reinterpret_cast<void**>(maker) = trigger_methods, *reinterpret_cast<void**>(raze) = trigger_methods;
    listed(prop, 50), listed(maker, 51), listed(raze, 52);
    raze_handle = *reinterpret_cast<unsigned*>(raze + 0x358);
    place(boss, 24, {0, 0, 0}), place(summon, 25, {48, -1128, 752});
    for (int i = 8; i < 12; ++i)
        if (placed < 8) places[placed++] = {triggers[i], {i == 8 ? 1100.0f : -1000.0f, 0, 0}};
    *reinterpret_cast<const char**>(maker + 0xc0) = "summon_npc_template_maker_2";
    *reinterpret_cast<unsigned*>(summon + 0x210) = *reinterpret_cast<unsigned*>(maker + 0x358);
    float& now = *reinterpret_cast<float*>(globals + 0x0c);
    now = 2000, *reinterpret_cast<int*>(globals + 0x14) = 4;
    static unsigned life = 1000 ^ 0x5a5a5a5a, most = 1000 ^ 0x5a5a5a5a, own = 50 ^ 0x5a5a5a5a;
    static unsigned char scramble = 0x5a;
    *reinterpret_cast<void**>(boss + 0x90) = &life, *reinterpret_cast<void**>(boss + 0x94) = &scramble, *reinterpret_cast<void**>(boss + 0x88) = &most, *reinterpret_cast<void**>(boss + 0x8c) = &scramble;
    *reinterpret_cast<void**>(summon + 0x90) = &own, *reinterpret_cast<void**>(summon + 0x94) = &scramble;
    static int health_set;
    static void* health_of;
    struct Set { static void* __fastcall it(unsigned char* scrambled, void*, int value) { return health_of = scrambled - 0x90, health_set = value, nullptr; } };
    unsigned char set_health_of_the_dll[5];  // The tests that follow need it
    std::memcpy(set_health_of_the_dll, at<void*>(0x4002aa90), 5);
    answer(0x4002aa90, reinterpret_cast<void*>(Set::it));
    ours(boss, 140, reinterpret_cast<void*>(nothing_4)), ours(summon, 140, reinterpret_cast<void*>(nothing_4));

    static unsigned char summon_motor[0x200];
    *reinterpret_cast<void**>(summon + npc::MOTOR) = summon_motor;
    call(summon, 26);
    check(effects_on == 0x30 && summon_motor[0x5c] == 1 && !summon_motor[0x70], "not drawn, without a shadow, and it never turns");
    check(called->boss == *reinterpret_cast<unsigned*>(boss + 0x358) && !called->active && called->beams.count == 3 && schedule_set == 0x56 && group == 0, "what she calls waits hidden");
    call(boss, 26);
    check(lady->beams.count == 4 && made == 1 && lady->summons[2] == *reinterpret_cast<unsigned*>(summon + 0x358) && lady->summons[0] == 0xffffffff, "the makers give the monsters");
    check(near_to(called->place.y, -1128) && beams_made == 7, "place of each");
    std::fflush(stdout);

    call(summon, npc::THINK);
    check(next_think == -1.0f && choose(summon) == 0x56, "hidden, it does nothing");
    event(boss, "AE_AESSIDHE_SUMMON", "2");
    check(called->active && near_to(gone_to.y, -1128) && group == 9 && next_think == 2000 && activity == *at<int*>(0x40e06218) && choose(summon) == 0x8d, "called, it appears where it was");
    check(effects_on == 0x10 && !flags_on, "it is drawn again, and nothing holds it");
    float damage[32] = {};
    damage[12] = 80;
    answer(0x40685bc0, reinterpret_cast<void*>(record));
    auto& attacker = reinterpret_cast<unsigned&>(damage[11]);
    attacker = 0xffffffff;
    method<int(__fastcall*)(void*, void*, void*)>(summon, 347)(summon, nullptr, damage);
    check(health_of != boss && recorded.empty(), "what no player did does not hurt her");
    attacker = *reinterpret_cast<unsigned*>(static_cast<unsigned char*>(the_player) + 0x358);
    std::strcpy(reinterpret_cast<char*>(summon + 0x1764), "kraken");
    method<int(__fastcall*)(void*, void*, void*)>(summon, 347)(summon, nullptr, damage);
    check(near_to(suffered, 10) && health_of == boss && health_set == 990 && recorded == "10;" && near_to(damage[12], 80), "an eighth of the blow on a kraken goes to her");
    own = 0 ^ 0x5a5a5a5a;
    method<int(__fastcall*)(void*, void*, void*)>(summon, 347)(summon, nullptr, damage);
    check(health_of == summon && health_set == 1, "it does not die");
    event(summon, "AE_AESSIDHE_SUMMON_LAZER_FIRE", "act model.mdl bone lazer 1");
    check(beams_fired == 1 && width_of(raze) == 70 && beam_text == "model.mdl;bone;lazer;", "laser of what she calls");
    call(summon, npc::THINK);
    check(beams_traced == 1, "it goes on");
    event(summon, "AE_AESSIDHE_SUMMON_LAZER_END", "");
    // The player is Arisha, with the spear on it; then Lynn, who scarred it and another one.
    auto* player = static_cast<unsigned char*>(the_player);
    const unsigned target = *reinterpret_cast<unsigned*>(summon + 0x358);
    void* const usual_command = engine_methods[40];
    engine_methods[40] = reinterpret_cast<void*>(ask_client);
    answer(0x40564e50, reinterpret_cast<void*>(let_spear_go)), answer(0x40590a90, reinterpret_cast<void*>(count_scars));
    who_plays = "CHeroesPlayerArisha";
    *reinterpret_cast<unsigned*>(player + 0x3bd4) = target, player[0x3be8] = 1;
    event(summon, "AE_AESSIDHE_SUMMON_END_SUMMON_ACTION", "0");
    check(beams_stopped == 1 && !called->active && group == 0 && effects_on == 0x30, "and it hides again");
    check(spears_let_go == 1, "Arisha lets go of who hides");
    *reinterpret_cast<unsigned*>(player + 0x3bd4) = target + 1;
    event(summon, "AE_AESSIDHE_SUMMON_END_SUMMON_ACTION", "0");
    check(spears_let_go == 1, "but not of another one");
    player[0x3be8] = 0;
    who_plays = "CHeroesPlayerLynn";
    static struct { unsigned who; unsigned char rest[0x18]; unsigned short before, next; } scars[2];
    static_assert(sizeof(scars[0]) == 0x20);
    scars[0] = {*reinterpret_cast<unsigned*>(boss + 0x358), {}, 0xffff, 1}, scars[1] = {target, {}, 0, 0xffff};
    *reinterpret_cast<void**>(player + 0x3bd0) = scars;
    auto* list = reinterpret_cast<unsigned short*>(player + 0x3bdc);  // First, last, free, number, room
    list[0] = 0, list[1] = 1, list[2] = 0xffff, list[3] = 2, list[4] = 2;
    event(summon, "AE_AESSIDHE_SUMMON_END_SUMMON_ACTION", "0");
    check(list[0] == 0 && list[1] == 0 && list[2] == 1 && list[3] == 1 && scars[0].next == 0xffff, "the scar of who hides is gone, the other stays");
    check(asked_client == "cc_lynn_scar_delete %d" && counters == 1, "her client and her counter know it");
    event(summon, "AE_AESSIDHE_SUMMON_END_SUMMON_ACTION", "0");
    check(counters == 1, "once");
    *reinterpret_cast<void**>(player + 0x3bd0) = nullptr, list[0] = 0xffff;
    engine_methods[40] = usual_command;
    std::fflush(stdout);

    event(boss, "AE_AESSIDHE_LAZER_FIRE", "act model.mdl bone lazer 0 80");
    event(boss, "AE_AESSIDHE_LAZER_FIRE", "act model.mdl bone lazer 0 90");
    check(beams_fired == 2 && width_of(raze) == 80, "her laser is not fired twice");
    event(boss, "AE_AESSIDHE_LAZER_END", "");
    check(beams_stopped == 2, "her laser ends");

    event(boss, "AE_AESSIDHE_CREATE_SPEAR", "spear_1 models/a.mdl portal_01 1 0 0 0 0 0 0");
    check(lady->spear_count == 1 && spear_model == "models/a.mdl" && attached == 0 && on == 1 && spear_moves == "idle;", "a spear stays where its portal was");
    event(boss, "AE_AESSIDHE_ATTACK_SPEAR", "spear_1 stab"), event(boss, "AE_AESSIDHE_ATTACK_SPEAR", "spear_2 stab"), event(boss, "AE_AESSIDHE_ATTACK_ALL_SPEARS", "end");
    check(spear_moves == "idle;stab;end;", "spears strike by name and all together");
    event(boss, "AE_AESSIDHE_REMOVE_ALL_SPEARS", ""), event(boss, "AE_AESSIDHE_ATTACK_ALL_SPEARS", "again");
    check(off == 1 && spear_moves == "idle;stab;end;", "spears put away do not strike");
    event(boss, "AE_AESSIDHE_CREATE_SPEAR", "spear_1 models/b.mdl portal_01 0");
    check(lady->spear_count == 1 && on == 2 && spear_model == "models/b.mdl", "the same spear comes back");
    std::fflush(stdout);

    seen.clear();
    event(boss, "AE_AESSIDHE_PORTAL_WARNING_EFFECT", "5"), event(boss, "AE_AESSIDHE_PORTAL_NORMAL_EFFECT", "3"), event(boss, "AE_AESSIDHE_ACTIVATE_ANCHORS", ""), event(boss, "AE_AESSIDHE_ACTIVATE_CLIPS", "");
    check(seen == "trig_potal_warning_b_1;trig_potal_normal_d_1;trig_hook_up;trig_npc_wall_on;", "effects of the map");

    mode = 3;
    call(boss, npc::THINK);
    seen.clear();
    event(boss, "AE_AESSIDHE_ACTIVATE_VACUUM", "");
    check(lady->vacuum && lady->portal >= 0 && lady->portal < 4 && seen == std::string("+") + TRIGGERS[8 + lady->portal] + ";", "the void marks a portal");
    lady->portal = 0;
    event(boss, "AE_AESSIDHE_FIND_CHASING_TARGET", "");
    check(enemy == the_player && lady->chased == *reinterpret_cast<unsigned*>(static_cast<unsigned char*>(the_player) + 0x358), "she goes after the nearest to the portal");
    method<void(__fastcall*)(void*, void*, void*, bool)>(boss, npc::SET_ENEMY)(boss, nullptr, nullptr, true);
    check(enemy == the_player, "and after nobody else");
    event(boss, "AE_AESSIDHE_SET_VACUUM_FAIL_CONDITION", "");
    seen.clear(), done.clear();
    run_command("aessidhe_notify_enter_portal");
    check(done == "vacuum_success;vacuum_success_individual;" && has(COND_SUCCESS) && !has(COND_FAIL) && lady->portal == -1 && seen.find("trig_potal_normal_a_1;-trig_vacuum") == 0, "a player reaches it");
    check(choose(boss) == VACUUM_SUCCESS && choose(boss) == 0x55, "she suffers once");
    seen.clear();
    task(npc::START_TASK, DO_SUCCESS);
    check(mode == 1 && !lady->vacuum && seen.find("trig_potal_plane_a_off;") != std::string::npos, "the void ends");
    event(boss, "AE_AESSIDHE_SET_VACUUM_FAIL_CONDITION", "");
    check(choose(boss) == VACUUM_FAIL, "nobody reaches it");
    life = 100 ^ 0x5a5a5a5a;
    task(npc::START_TASK, DO_FAIL);
    check(mode == 2, "her last fury");
    *reinterpret_cast<int*>(boss + 0xd2c) = *at<int*>(0x40e061e8);
    answer(0x403d43c0, reinterpret_cast<void*>(nothing_4));
    task(npc::RUN_TASK, 0xd2);
    check(has(COND_FAIL), "to win the duel is the same as to win the void");
    method<void(__fastcall*)(void*, void*)>(boss, 840)(boss, nullptr);
    check(!has(COND_FAIL), "a new duel forgets it");
    std::fflush(stdout);

    pushed = {}, player_action = "BattleIdle", locked = 0;
    engine_methods[40] = reinterpret_cast<void*>(tell);
    places[0].at = {100, 0, 0};
    event(boss, "AE_AESSIDHE_ACTIVATE_STORM", "downresist nothing 690 500 1");
    call(boss, npc::THINK);
    check(near_to(pushed.x, 500) && player_action == "downresist" && locked == 1 && !std::strcmp(told, "cl_predict 0"), "the storm pushes who is inside");
    call(boss, npc::THINK);
    check(locked == 1, "once inside, it stays so");
    places[0].at = {900, 0, 0};
    call(boss, npc::THINK);
    check(player_action == "BattleIdle" && locked == 0 && !std::strcmp(told, "cl_predict 1"), "outside it lets go");
    event(boss, "AE_AESSIDHE_DEACTIVATE_STORM", "");
    check(!lady->storm.on, "the storm ends");

    floor_at = {0, 0, 40};
    call(boss, npc::THINK);
    check(lifted == 1 && near_to(*reinterpret_cast<float*>(boss + 0x1684), 0), "under the floor she comes back");
    floor_at = {};
    static unsigned char hit[0x100];
    method<void(__fastcall*)(void*, void*, void*, void*)>(boss, 70)(boss, nullptr, hit, the_player);
    check(captured == 1, "the dash captures");
    void* capture = *reinterpret_cast<void**>(boss + 0xbdc);
    auto holds = [&] { return method<bool(__fastcall*)(void*, void*, void*, const char*, const char*)>(capture, 20)(capture, nullptr, the_player, nullptr, "chest"); };
    void*& own_capture = *reinterpret_cast<void**>(static_cast<unsigned char*>(the_player) + 0xbdc);
    ours(the_player, 37, reinterpret_cast<void*>(parent_set)), attached = 0, own_capture = nullptr;
    check(!holds() && !attached, "nobody who cannot be captured is held");
    own_capture = the_player;
    check(holds() && attached == 1, "the captured one hangs from her");
    own_capture = nullptr;
    breaking = true;
    event(boss, "AE_AESSIDHE_SET_VACUUM_FAIL_CONDITION", "");
    check(choose(boss) == 0x55, "struck in the weak point she does not go on");
    breaking = false;
    std::memcpy(at<void*>(0x4002aa90), set_health_of_the_dll, 5);
    std::fflush(stdout);
    turned_for_good(create("npc_aessidhe_summon"));
}
