// The Dullahan, his ghost and the soul bomb (dullahan.cpp, spirit_bomb.cpp) in the patched DLL. Part of entities.cpp.
#pragma once
#include "../include/dullahan.h"

namespace headless {
static const char* MODES[] = {"mode_attack", "mode_attack_hp_lv1", "mode_attack_hp_lv2", "mode_attack_ice", "mode_attack_low", "mode_attack_last_lv1", "mode_attack_last_lv2"};
static int mode;
static int number_of(const char* name) {
    for (int i = 0; i < 7; ++i)
        if (!std::strcmp(MODES[i], name)) return i;
    return -1;
}
static int __fastcall mode_now(void*, void*) { return mode; }
static int __fastcall mode_named(void*, void*, const char* name) { return number_of(name); }
static void __fastcall enter_mode(void*, void*, const char* name) { mode = number_of(name); }
static int down;
static int __fastcall how_down(void*, void*) { return down; }
static void __fastcall stand_up(void*, void*) { down = 0; }
static bool breaking;
static bool __fastcall is_breaking(void*, void*) { return breaking; }
static bool __fastcall never(void*, void*) { return false; }
static void *seal, *points[2];
static void* __fastcall in_the_map(void*, void*, void*, const char* name, void*, void*, void*, void*) {
    return !std::strcmp(name, "icehead") ? seal : !std::strcmp(name, "ghost_spawn_01") ? points[0] : !std::strcmp(name, "ghost_spawn_02") ? points[1] : nullptr;
}
static void* enemy;
static bool any_enemy;
static void __fastcall enemy_as_usual(void*, void*, void* who, bool) { enemy = who, any_enemy = true; }
static void __fastcall enemy_given(void*, void*, void* who, bool) { enemy = who, any_enemy = false; }
static int called;
static void __fastcall call_monsters(void*, void*, int which, int how_many, float, float) { called += !which && how_many == 1; }
static Vec ghost_at;
static void __fastcall ghost_goes(void*, void*, const Vec* at, const Vec*, const Vec*) { ghost_at = *at; }
static std::string done, message;
static void __cdecl tell_mission(int, const char* what) { done += std::string(what) + ";"; }
static void __cdecl tell_game(const char* text, const char* words, int, int) { message = std::string(text) + " " + words; }
static unsigned char area[0x40], area_info[0x80];
static void* __fastcall find_area(void*, void*, const char* name) { return std::strcmp(name, "blizzard") ? nullptr : area; }
static void* projectile;
static std::string projectile_name;
static void* __cdecl make_projectile(const char* name, const void*, const void*, void*, int, int, int, int, int, int) { return projectile_name = name, projectile; }
static Vec aimed, thrown_from;
static void __fastcall aim(void*, void*, Vec at) { aimed = at; }
static void __fastcall move_to(void* what, void*, const Vec* at) { if (what == projectile) thrown_from = *at; }
static int thrown_times;
static void __cdecl throw_it(void*, Vec, Vec) { ++thrown_times; }
static int group;
static void __fastcall change_group(void* self, void*, int to) { *reinterpret_cast<int*>(static_cast<unsigned char*>(self) + 0x218) = group = to; }
static int schedule_now;
static bool __fastcall in_schedule(void*, void*, int schedule, bool) { return schedule == schedule_now; }
static std::string server_ran;
static void __fastcall server_command(void*, void*, const char* text) { server_ran = text; }
static void* struck;
static int struck_part;
static void __cdecl trace_bomb(const Vec*, const Vec*, unsigned, void*, int, unsigned char* trace) {
    *reinterpret_cast<float*>(trace + 0x2c) = struck ? 0.5f : 1.0f, *reinterpret_cast<int*>(trace + 0x44) = struck_part, *reinterpret_cast<void**>(trace + 0x4c) = struck;
}
static int exploded;
static void __fastcall explode(void*, void*) { ++exploded; }
static Vec bounced;
static void __fastcall bounce(void*, void*, const Vec* speed, void*) { bounced = *speed; }
}  // namespace headless

static void headless_knight() {
    using namespace headless;
    using namespace dullahan;
    answer(0x40489760, reinterpret_cast<void*>(as_it_is));
    unsigned char *raw = create("npc_dullahan"), *raw_ghost = create("npc_ghost"), *bomb = create("spiritbomb");
    if (!raw || !raw_ghost || !bomb) return;
    auto* boss = reinterpret_cast<Dullahan*>(raw);
    auto* ghost = reinterpret_cast<Ghost*>(raw_ghost);
    check(!std::strcmp(method<const char*(*)()>(raw, 9)(), "CNPC_Dullahan") && !std::strcmp(method<const char*(*)()>(raw_ghost, 9)(), "CNPC_Ghost"), "class names");
    check(!std::strcmp(method<const char*(*)()>(bomb, 9)(), "CHeroesSpiritBomb") && !std::strcmp(*reinterpret_cast<char**>(bomb + 0x9c0), "models/monster/dullahan/spirit_bomb.mdl"), "the bomb");
    for (void* one : {raw, raw_ghost}) check(method<bool(__fastcall*)(void*, void*)>(one, npc::SCHEDULES_LOADED)(one, nullptr), "schedules of the Dullahan and of his ghost");

    auto id_of = [](unsigned finder, const char* name) { return at<int(__cdecl*)(const char*)>(finder)(name); };
    auto event = [&](void* one, const char* name, const char* options) {
        const struct { int id; const char* options; } said = {id_of(0x401683e0, name), options};
        method<void(__fastcall*)(void*, void*, const void*)>(one, npc::ANIM_EVENT)(one, nullptr, &said);
    };
    auto shared = [&](int id) {  // Of the whole game, known by number
        const struct { int id; const char* options; } said = {id, ""};
        method<void(__fastcall*)(void*, void*, const void*)>(raw, npc::ANIM_EVENT)(raw, nullptr, &said);
    };
    auto think = [&] { method<void(__fastcall*)(void*, void*)>(raw, npc::THINK)(raw, nullptr); };
    auto choose = [&](void* one) { return method<int(__fastcall*)(void*, void*)>(one, npc::SELECT_SCHEDULE)(one, nullptr); };
    auto start = [&](void* one, int task) { method<void(__fastcall*)(void*, void*, const int*)>(one, npc::START_TASK)(one, nullptr, &task); };
    auto run = [&](void* one, int task) { method<void(__fastcall*)(void*, void*, const int*)>(one, npc::RUN_TASK)(one, nullptr, &task); };
    auto set_enemy = [&](void* one, void* who) { method<void(__fastcall*)(void*, void*, void*, bool)>(one, npc::SET_ENEMY)(one, nullptr, who, true); };
    auto has = [&](void* one, int condition) { return at<bool(__fastcall*)(void*, void*, int)>(0x4002e740)(one, nullptr, condition); };
    auto clear = [&](void* one, int condition) { at<void(__fastcall*)(void*, void*, int)>(0x4002e820)(one, nullptr, condition); };

    answer(0x403a5860, reinterpret_cast<void*>(mode_now)), answer(0x403cebc0, reinterpret_cast<void*>(mode_named)), answer(0x403acb70, reinterpret_cast<void*>(how_down));
    answer(0x403c32e0, reinterpret_cast<void*>(stand_up)), answer(0x40654540, reinterpret_cast<void*>(is_breaking)), answer(0x403caeb0, reinterpret_cast<void*>(never));
    answer(0x401523e0, reinterpret_cast<void*>(in_the_map)), answer(0x403c6680, reinterpret_cast<void*>(enemy_as_usual)), answer(0x40039c80, reinterpret_cast<void*>(enemy_given));
    answer(0x403d7160, reinterpret_cast<void*>(call_monsters)), answer(0x400332b0, reinterpret_cast<void*>(ghost_goes)), answer(0x4035faa0, reinterpret_cast<void*>(tell_mission));
    answer(0x4038c130, reinterpret_cast<void*>(tell_game)), answer(0x405ff060, reinterpret_cast<void*>(find_area)), answer(0x405e82d0, reinterpret_cast<void*>(make_projectile));
    answer(0x405cdc50, reinterpret_cast<void*>(throw_it)), answer(0x4010ceb0, reinterpret_cast<void*>(move_to)), answer(0x40118370, reinterpret_cast<void*>(change_group));
    answer(0x4006fa50, reinterpret_cast<void*>(in_schedule)), answer(0x4010d900, reinterpret_cast<void*>(nothing_4)), answer(0x403d7a90, reinterpret_cast<void*>(nothing_4));
    answer(0x403b2b80, reinterpret_cast<void*>(nothing_4)), answer(0x403ac650, reinterpret_cast<void*>(mode_named)), answer(0x403e1db0, reinterpret_cast<void*>(nothing));
    answer(0x403da840, reinterpret_cast<void*>(some_schedule)), answer(0x403c1040, reinterpret_cast<void*>(nothing)), answer(0x40027ec0, reinterpret_cast<void*>(trace_bomb));
    answer(0x405c0900, reinterpret_cast<void*>(explode)), answer(0x405c35c0, reinterpret_cast<void*>(nothing)), answer(0x40029f70, reinterpret_cast<void*>(want));
    answer(0x403d1580, reinterpret_cast<void*>(nothing));
    engine_methods[38] = reinterpret_cast<void*>(server_command);
    ours(raw, 18, reinterpret_cast<void*>(position_of)), ours(raw, 449, reinterpret_cast<void*>(nothing)), ours(raw, npc::CHANGE_MODE, reinterpret_cast<void*>(enter_mode));
    ours(raw, npc::TASK_COMPLETE, reinterpret_cast<void*>(task_done)), ours(raw, npc::IS_ACTIVITY_FINISHED, reinterpret_cast<void*>(finished)), ours(raw, npc::AUTO_MOVEMENT, reinterpret_cast<void*>(nothing_8));
    ours(raw_ghost, npc::TASK_COMPLETE, reinterpret_cast<void*>(task_done)), ours(raw_ghost, npc::IS_ACTIVITY_FINISHED, reinterpret_cast<void*>(finished)), ours(raw_ghost, 449, reinterpret_cast<void*>(nothing));

    static void *simple_methods[400], *physics_methods[60];
    static unsigned char blocks[4][0x1000], physics[16];
    for (auto& block : blocks) *reinterpret_cast<void**>(block) = simple_methods;
    simple_methods[2] = reinterpret_cast<void*>(handle_at), simple_methods[18] = reinterpret_cast<void*>(position_of), simple_methods[19] = reinterpret_cast<void*>(angles_of), simple_methods[317] = reinterpret_cast<void*>(aim);
    seal = blocks[0], points[0] = blocks[1], points[1] = blocks[2], projectile = blocks[3];
    placed = 1, places[0] = {the_player, {1000, 0, 0}};
    place(raw, 24, {0, 0, 0}), place(raw_ghost, 25, {0, 0, 0}), place(seal, 26, {10, 20, 30}), place(points[0], 27, {500, 0, 0}), place(points[1], 28, {-500, 0, 0}), place(bomb, 29, {0, 0, 900});
    const auto handle = [](void* one) { return *reinterpret_cast<unsigned*>(static_cast<unsigned char*>(one) + 0x358); };
    float& now = *reinterpret_cast<float*>(globals + 0x0c);
    now = 1000, *reinterpret_cast<int*>(globals + 0x14) = 4;
    static unsigned life, most = 160000 ^ 0x5a5a5a5a;
    static unsigned char scramble = 0x5a;
    auto set_life = [&](unsigned value) { life = value ^ 0x5a5a5a5a; };
    *reinterpret_cast<unsigned**>(raw + npc::HEALTH) = &life, *reinterpret_cast<unsigned char**>(raw + npc::HEALTH + 4) = &scramble;
    *reinterpret_cast<unsigned**>(raw + npc::MAX_HEALTH) = &most, *reinterpret_cast<unsigned char**>(raw + npc::MAX_HEALTH + 4) = &scramble;
    for (auto& line : told_all) line[0] = 0;

    for (void* one : {raw, raw_ghost}) method<void(__fastcall*)(void*, void*)>(one, 26)(one, nullptr);
    check(boss->seal == handle(seal), "finds the seal of the map");

    // His life takes him from mode to mode, one a second.
    auto a_second_later = [&] { now += 1.5f, think(); };
    set_life(160000), a_second_later(), check(mode == 0 && choose(raw) == 0x55, "full life");
    set_life(140000), down = 2, a_second_later(), check(mode == 1 && !down && has(raw, 0x24), "under 90 %, and gets up");
    set_life(124000), breaking = true, a_second_later(), check(mode == 1, "not while a part of him breaks"), breaking = false;
    a_second_later(), check(mode == 2, "under 80 %");
    set_life(111000), a_second_later(), check(mode == 3, "under 70 %, the ice");

    // The seal, until it is gone.
    event(raw, "AE_DULLAHAN_ATTACK_SEAL_START", "");
    check(choose(raw) == ATTACK_SEAL && boss->attacks_seal, "goes to the seal");
    start(raw, 0x1a), check(*reinterpret_cast<unsigned*>(raw + 0xd5c) == handle(seal), "the way to the seal");
    set_enemy(raw, the_player), check(enemy == seal && !any_enemy, "nothing else is his enemy");
    clear(raw, COND_ATTACK_SEAL);
    *reinterpret_cast<unsigned*>(*at<unsigned char**>(0x40cb3740) + 26 * 0x10 + 8) = 0;  // Broken by the players
    think();
    check(!boss->attacks_seal && choose(raw) == SHIELD, "the seal breaks");
    set_enemy(raw, the_player), check(enemy == the_player && any_enemy, "and the players are his enemies again");
    clear(raw, COND_EQUIP_SHIELD);
    mode = 2, start(raw, EQUIP_SHIELD), check(mode == 3, "takes the shield");

    // The shield is a line of his life.
    mode = 2, event(raw, "AE_DULLAHAN_SHIELD_CREATE", ""), check(!boss->shield, "no shield before the ice");
    mode = 3, event(raw, "AE_DULLAHAN_SHIELD_CREATE", ""), think();
    check(boss->shield && was_told("cocoon_gauge_visible 1") && was_told("cocoon_gauge_update 15000 16000"), "life with the shield");
    event(raw, "AE_DULLAHAN_SHIELD_REMOVE", ""), check(!boss->shield && was_told("cocoon_gauge_visible 0"), "without the shield");

    // The bomb: against a wall, and on his head.
    static void* bomb_physics[] = {physics_methods};
    physics_methods[41] = reinterpret_cast<void*>(bounce);
    std::memcpy(physics, bomb_physics, sizeof(void*));
    auto fly = [&] { method<void(__fastcall*)(void*, void*)>(bomb, 333)(bomb, nullptr); };
    *reinterpret_cast<void**>(bomb + 0x21c) = physics, *reinterpret_cast<unsigned*>(bomb + 0x210) = handle(the_player);
    *reinterpret_cast<Vec*>(bomb + 0x250) = {300, -40, 20};
    ours(bomb, 18, reinterpret_cast<void*>(position_of));
    fly(), check(!exploded && bounced.x == 0, "still in the air");
    struck = seal, struck_part = 0, fly(), check(!exploded && bounced.x == -300 && bounced.y == 40 && bounced.z == 20, "bounces");
    bounced = {}, fly(), check(bounced.x == 0, "only the first time");
    unsigned char* second = create("spiritbomb");
    *reinterpret_cast<unsigned*>(second + 0x210) = handle(the_player);
    struck = raw, struck_part = 2, done.clear();
    ours(second, 18, reinterpret_cast<void*>(position_of)), places[placed - 1].entity = second;
    clear(raw, 0x24);
    method<void(__fastcall*)(void*, void*)>(second, 333)(second, nullptr);
    check(exploded == 1 && done == "spiritbomb_blast;" && message == "GameUI_Heroes_dullahan_bomb_count 1 1" && has(raw, 0x24), "the bomb on his head");
    check(choose(raw) == SPIRIT_BATTLE, "splits him");

    // The ghost comes five seconds after.
    done.clear(), start(raw, SEPARATION);
    check(mode == 4 && raw[0x1ddd] == 1 && done == "spirit_separation;" && wanted == id_of(0x40002fb0, "ACT_DULLAHAN_ESCAPE") && choose(raw) == 0x55, "the ghost leaves the armor");
    tasks_done = 0, run(raw, SEPARATION), check(tasks_done == 1, "the animation ends");
    static unsigned char summoned[24];
    *reinterpret_cast<unsigned*>(summoned + 0xc) = handle(raw_ghost), *reinterpret_cast<unsigned short*>(summoned + 0xc + 8) = 0xffff, *reinterpret_cast<unsigned short*>(summoned + 0xc + 10) = 0xffff;
    *reinterpret_cast<void**>(raw + 0x1dc0) = summoned, *reinterpret_cast<unsigned short*>(raw + 0x1dcc) = 1;
    now += 4, think(), check(!called, "not yet");
    now += 2, think(), think();
    check(called == 1 && (ghost_at.x == 500 || ghost_at.x == -500) && ghost->owner == handle(raw) && boss->ghost == handle(raw_ghost), "the ghost of the armor");
    check(boss->split, "the two fight");

    // The ghost goes after who hurts it more, until it returns.
    auto hurt = [&](void* by, float amount) {
        unsigned char damage[0x80] = {};
        *reinterpret_cast<unsigned*>(damage + 0x2c) = handle(by), *reinterpret_cast<float*>(damage + 0x30) = amount;
        method<void(__fastcall*)(void*, void*, void*)>(raw_ghost, npc::HURT)(raw_ghost, nullptr, damage);
    };
    enemy = nullptr, hurt(raw, 50), check(!enemy, "a monster does not count");
    hurt(the_player, 50), check(enemy == the_player && ghost->most_damage == 50 && any_enemy, "its enemy");
    event(raw_ghost, "AE_GHOST_MOVE_TO_DULLAHAN", ""), set_enemy(raw_ghost, the_player), check(enemy == raw && !any_enemy, "goes back to him");
    event(raw_ghost, "AE_DULLAHAN_GHOST_FUSION", ""), check(choose(raw) == RETURN_NORMAL_BATTLE, "the two meet");
    start(raw, COMBINE);
    check(mode == 3 && !boss->split && !boss->bombs && boss->ghost == 0xffffffff && choose(raw_ghost) == GHOST_FUSION && wanted == id_of(0x40002fb0, "ACT_DULLAHAN_FUSION"), "and are one again");
    start(raw_ghost, DO_GHOST_FUSION), check(wanted == id_of(0x40002fb0, "ACT_GHOST_FUSION") && choose(raw_ghost) == 0x55, "the ghost enters the armor");
    start(raw_ghost, GHOST_DISAPPEAR), check(server_ran == "cc_redirect_command cc_player_set_init_targeting_boss 24;", "the players look at him again");
    ghost->most_damage = 5, method<void(__fastcall*)(void*, void*, const Vec*, const Vec*, const Vec*)>(raw_ghost, 130)(raw_ghost, nullptr, &ghost_at, &ghost_at, &ghost_at);
    check(!ghost->most_damage && !ghost->damage[1], "a teleport makes the ghost forget");

    // The storm in the middle of the room, where nobody stands in his way.
    *reinterpret_cast<int*>(raw + 0x218) = 9;
    event(raw, "AE_DULLAHAN_MOVE_TO_CENTER", ""), check(choose(raw) == MOVE_TO_CENTER, "goes to the middle");
    clear(raw, COND_MOVE_TO_CENTER);
    start(raw, IGNORE_COLLISION), start(raw, IGNORE_COLLISION), check(group == 1 && boss->collision == 9, "through the players");
    auto translate = [&](int schedule) { method<int(__fastcall*)(void*, void*, int)>(raw, npc::TRANSLATE_SCHEDULE)(raw, nullptr, schedule); };
    answer(0x403ac650, reinterpret_cast<void*>(one_sequence));
    translate(0xb), check(!has(raw, COND_ROUTE_BLOCKED), "a way that fails for something else");
    schedule_now = MOVE_TO_CENTER, translate(0xb), check(choose(raw) == ROUTE_BLOCKED_ATTACK && !has(raw, COND_ROUTE_BLOCKED), "the way is blocked");
    start(raw, DO_ROUTE_BLOCKED_ATTACK), run(raw, DO_ROUTE_BLOCKED_ATTACK), check(choose(raw) == MOVE_TO_CENTER, "attacks and tries again");
    clear(raw, COND_MOVE_TO_CENTER);
    static void* actions = &actions;
    *reinterpret_cast<void**>(raw + 0xbf8) = &actions;
    *reinterpret_cast<Vec*>(area + 8) = {100, 200, 300}, *reinterpret_cast<void**>(area + 0x20) = area_info, *reinterpret_cast<float*>(area_info + 0x68) = 400;
    event(raw, "AE_DULLAHAN_STORM_BOLT_START", "blizzard dullahan_special_ghost 1.3"), check(!boss->storm, "no storm without its area");
    shared(0xd0), event(raw, "AE_DULLAHAN_STORM_BOLT_START", "blizzard dullahan_special_ghost 1.3");
    think(), check(!thrown_times, "the storm begins");
    now += 1.4f, think(), think();
    const float from_x = thrown_from.x - 100, from_y = thrown_from.y - 200;
    check(thrown_times == 1 && projectile_name == "dullahan_special_ghost" && aimed.x == 1000 && aimed.z == 50 && thrown_from.z == 350, "a ghost for the player");
    check(from_x * from_x + from_y * from_y > 159000 && from_x * from_x + from_y * from_y < 161000, "from the edge of the storm");
    now += 1.4f, think(), check(thrown_times == 2, "and another");
    shared(0xd3), event(raw, "AE_DULLAHAN_STORM_BOLT_END", ""), now += 5, think();
    check(thrown_times == 2 && group == 9, "the storm ends");
    event(raw, "AE_DULLAHAN_LOOKATTARGET", "dullahan_CAM_set dullahan_CAM 1"), check(!std::strcmp(told, "cc_camera_to_entity_attachment_on 24 dullahan_CAM_set dullahan_"), "the camera of the storm");
    event(raw, "AE_DULLAHAN_STOP_LOOKATTARGET", ""), check(!std::strcmp(told, "cc_camera_to_entity_attachment_off;"), "and back");

    // The end
    mode = 4, set_life(47000), a_second_later(), check(mode == 5, "under 30 %");
    set_life(15000), a_second_later(), check(mode == 6, "under 10 %");
    mode = 3, event(raw, "AE_DULLAHAN_SHIELD_CREATE", ""), think();
    for (auto& line : told_all) line[0] = 0;
    set_life(0), think(), check(was_told("cocoon_gauge_visible 0"), "no life to show");

    // The plates can give the bomb.
    struct Text { char* text; int room, grow, length; } weapon_name;
    struct { void* items; int room, grow, count; void* more; } kinds = {};
    at<void*(__fastcall*)(void*, void*, const char*)>(0x408bcfe0)(&weapon_name, nullptr, "weapon_frag_thrower");
    auto give = [&] { at<void(__fastcall*)(void*, void*, void*, void*, void*, int, void*)>(0x40548550)(the_player, nullptr, nullptr, &weapon_name, &weapon_name, 1, &kinds); };
    give(), check(kinds.count == 1 && !std::strcmp(static_cast<Text*>(kinds.items)->text, "spiritbomb"), "the bomb is one of the launcher");
    at<void*(__fastcall*)(void*, void*, const char*)>(0x408bcec0)(&weapon_name, nullptr, "weapon_snowball");
    give(), check(kinds.count == 1, "and of no other weapon");
}
