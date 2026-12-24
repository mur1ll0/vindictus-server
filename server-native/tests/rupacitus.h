// Rupacitus, the points of his maps, his swimming and the hole in his mouth in the patched DLL. Part of entities.cpp. The
// engine, the scripts and the base class are answered here; everything of server-native/src/rupacitus*.cpp runs for real.
#pragma once
#include <cmath>
#include <map>
#include <string>
#include <vector>
#include "../include/rupacitus.h"

namespace serpent {
// --- The scripts of the NPC ---
struct Keys {
    std::string name, value;
    std::vector<Keys> children;
    Keys* next = nullptr;
};
static Keys script{"npc_rupacitus", "", {
    {"gimic_count", "2", {}},
    {"swim_property", "", {{"speed", "900", {}}, {"dir_lerp", "2", {}}}},
    {"ai_mode", "", {
        {"mode", "", {{"name", "other", {}}}},
        {"group", "", {{"name", "swimming_waterdrop", {}}, {"weight", "2", {}}, {"swim_duration", "30", {}}, {"deactive_time", "120", {}}, {"activate_action", "ready", {}},
                       {"action", "waterdrop", {}}, {"action", "unknown", {}}, {"action", "escape", {}}}},
        {"group", "", {{"name", "swimming_area_attack", {}}, {"weight", "0", {}}, {"swim_duration", "30", {}}, {"deactive_time", "120", {}}, {"activate_action", "ready", {}},
                       {"action", "area", {}}, {"action", "escape", {}}}},
    }},
}};
static std::map<std::string, Keys> actions = {
    {"ready", {"ready", "", {{"type", "swimming_ready", {}}, {"wait_duration", "0.4", {}}}}},
    {"waterdrop", {"waterdrop", "", {{"type", "swimming_zone_projectile", {}}, {"weight", "1", {}}, {"duration", "30", {}}, {"swim_property_revise", "1 0.8", {}}, {"up_speed_revise", "0.9", {}},
                                     {"down_speed_revise", "1.1", {}}, {"path_entity", "rupacitus_waterdrop_track", {}}, {"projectile_class", "rupacitus_bubble", {}}, {"projectile_period", "0.7", {}},
                                     {"projectile_max_count", "20", {}}, {"rush_ground_period", "10", {}}, {"rush_ground_max_count", "2", {}}}}},
    {"area", {"area", "", {{"type", "swimming_zone_area_attack", {}}, {"weight", "1", {}}, {"duration", "30", {}}, {"swim_property_revise", "1 2", {}}, {"up_speed_revise", "1.2", {}},
                           {"down_speed_revise", "1.2", {}}, {"path_entity", "rupacitus_area_attack_track", {}}}}},
    {"escape", {"escape", "", {{"type", "escape_water", {}}, {"swim_property_revise", "1.5 1.5", {}}, {"path_entity", "rupacitus_escape_water_track", {}}}}},
};
static void link(Keys& keys) {
    for (size_t i = 0; i < keys.children.size(); ++i) {
        keys.children[i].next = i + 1 < keys.children.size() ? &keys.children[i + 1] : nullptr;
        link(keys.children[i]);
    }
}
static Keys* child(Keys* keys, const char* name) {
    for (Keys& one : keys->children)
        if (name && one.name == name) return &one;
    return nullptr;
}
static void* __cdecl scripts() { return &script; }
static Keys* __fastcall script_of(void*, void*, const char*, const char*) { return &script; }
static Keys* __fastcall action_script(void*, void*, const char* name) {
    const auto found = actions.find(name);
    return found == actions.end() ? nullptr : &found->second;
}
static Keys* __fastcall find_key(Keys* keys, void*, const char* name, int) { return child(keys, name); }
static int __fastcall key_integer(Keys* keys, void*, const char* name, int other) { Keys* one = child(keys, name); return one ? std::atoi(one->value.c_str()) : other; }
static float __fastcall key_float(Keys* keys, void*, const char* name, float other) { Keys* one = child(keys, name); return one ? static_cast<float>(std::atof(one->value.c_str())) : other; }
static const char* __fastcall key_text(Keys* keys, void*, const char* name, const char* other) { Keys* one = name ? child(keys, name) : keys; return one ? one->value.c_str() : other; }
static Keys* __fastcall first_key(Keys* keys, void*) { return keys->children.empty() ? nullptr : &keys->children[0]; }
static Keys* __fastcall next_key(Keys* keys, void*) { return keys->next; }
static const char* __fastcall key_name(Keys* keys, void*) { return keys->name.c_str(); }

// --- The map ---
struct Point { const char *entity, *name, *type, *links, *direction; Vec at; void* made; };
static Point points[] = {
    {"rupacitus_enter_water_jump_point", "", nullptr, nullptr, nullptr, {500, 0, 0}, nullptr},
    {"rupacitus_enter_water_jump_facing_point", "", nullptr, nullptr, nullptr, {900, 0, 0}, nullptr},
    {"ground_center_point", "", nullptr, nullptr, nullptr, {0, 10, 64}, nullptr},
    {"rupacitus_teleport_point_enter_ground_end_left", "west", nullptr, nullptr, nullptr, {-700, 0, 0}, nullptr},
    {"rupacitus_teleport_point_enter_ground_end_right", "North", nullptr, nullptr, nullptr, {0, 700, 0}, nullptr},
    {"rupacitus_teleport_point_enter_ground_end_right", "west", nullptr, nullptr, nullptr, {-701, 0, 0}, nullptr},
    {"rupacitus_swim_fade_out_point", "east", nullptr, nullptr, nullptr, {5000, 0, 0}, nullptr},
    {"rupacitus_swim_fade_out_point", "north", nullptr, nullptr, nullptr, {0, 5000, 0}, nullptr},
    {"rupacitus_swim_fade_out_point", "west", nullptr, nullptr, nullptr, {-9000, 0, 0}, nullptr},
    {"rupacitus_waterdrop_track", "1", "start", "2,3", nullptr, {1000, 0, 0}, nullptr},
    {"rupacitus_waterdrop_track", "2", "", "3", nullptr, {2000, 0, 0}, nullptr},
    {"rupacitus_waterdrop_track", "3", "end", "1", nullptr, {1000, -3000, 0}, nullptr},
    {"rupacitus_waterdrop_track", "4", "START", "1", nullptr, {-900, 0, 0}, nullptr},
    {"rupacitus_area_attack_track", "7", "start", "8", nullptr, {1000, 0, 0}, nullptr},
    {"rupacitus_area_attack_track", "8", "area_attack", "7", "left", {2000, 0, 0}, nullptr},
};
static unsigned char *boss, *pit;
static Vec boss_at, boss_forward = {1, 0, 0}, boss_right = {0, -1, 0}, boss_angles;
static const Vec* __fastcall where(void* entity, void*) {
    for (Point& point : points)
        if (point.made == entity) return &point.at;
    return entity == boss ? &boss_at : position_of(entity, nullptr);
}
static const Vec* __fastcall turned(void*, void*) { return &boss_angles; }
static void __fastcall vectors(void*, void*, Vec* forward, Vec* right, Vec*) {
    if (forward) *forward = boss_forward;
    if (right) *right = boss_right;
}
static void* __fastcall by_class(void*, void*, void* after, const char* name) {
    bool found = !after;
    for (Point& point : points) {
        if (std::strcmp(point.entity, name)) continue;
        if (found) return point.made;
        found = point.made == after;
    }
    return nullptr;
}

// --- What he does to the others ---
static std::string log;  // In order
static void add(const std::string& what) { log += what + ";"; }
static std::string flush() { std::string all; return all.swap(log), all; }
static void __cdecl everybody(void*, const char* format, ...) {
    char text[128];
    va_list list;
    va_start(list, format), std::vsnprintf(text, sizeof(text), format, list), va_end(list);
    add(text);
}
static void __cdecl mission(int, const char* what) { add(what); }
static void __cdecl center_text(const char* text, void*, float) { add(text); }
static void __cdecl head_text(const char*, const char* value, const char*, const char*) { add(std::string("left ") + value); }
static void* mode = &mode;
static void* __fastcall mode_now(void*, void*) { return mode; }
static void __fastcall attack(void*, void*, const char* name, float) { add(std::string("attack ") + name); }
static int move_kind, group = 5, tasks, played;
static void __fastcall movement(void*, void*, int type, int) { move_kind = type; }
static void __fastcall solid(void*, void*, int which) { group = which; }
static void __fastcall task_over(void*, void*, int) { ++tasks; }
static std::string failure;
static void __fastcall failed(void*, void*, const char* why) { failure = why; }
static int base_failure;
static void __fastcall base_failed(void*, void*, int why) { base_failure = why; }
static void __fastcall play(void*, void*, int which) { played = which; }
static bool over;
static bool __fastcall is_over(void*, void*) { return over; }
static Vec gone_to, gone_angles, speed, set_angles, target;
static bool __fastcall schedule_now(void*, void*, int, bool) { return false; }
static void __fastcall goes(void*, void*, const Vec* at, const Vec* angles, const Vec*) { gone_to = *at, gone_angles = angles ? *angles : Vec{}; add("teleport"); }
static void __fastcall flies(void* who, void*, const Vec* v) {
    speed = *v;
    if (who != boss) *reinterpret_cast<Vec*>(static_cast<unsigned char*>(who) + 0x250) = *v;
}
static void __fastcall turns(void*, void*, const Vec* v) { set_angles = *v; }
static void __fastcall wants_direction(void*, void*, const Vec* to) { target = *to; }
static int turning;
static void __fastcall turn_now(void*, void*, bool) { ++turning; }
static void __cdecl to_forward(const Vec* angles, Vec* forward) {
    const double yaw = angles->y * 0.017453292519943295;
    *forward = {static_cast<float>(std::cos(yaw)), static_cast<float>(std::sin(yaw)), 0};
}
static void __cdecl to_angles(const Vec* way, Vec* angles) { *angles = {0, static_cast<float>(std::atan2(way->y, way->x) / 0.017453292519943295), 0}; }
static Vec bone_at, bone_angles;
static void __fastcall bone(void*, void*, int, Vec* at, Vec* angles) { *at = bone_at, *angles = bone_angles; }
static std::string words_now;
static bool __cdecl split(const char* text, const char*, void*) { return words_now = text, true; }
static void __fastcall event_for(void*, void*, int event, void*, void* who) {
    add((event == 0x7f ? "throw" : event == 0x7b ? "create " : "? ") + words_now + (who == the_player ? "" : " at nobody"));
}
static void __fastcall base_event(void*, void*, const anim_event::Event* event) { add("base " + std::to_string(event->id) + " " + event->options); }
static const char* blow = "javelin";
static const char* __fastcall blow_name(void*, void*) { return blow; }
static int __fastcall suffers(void*, void*, void*) { return add("hurt"), 1; }
static float paid;
static int paid_to;
static void* __fastcall make_damage(unsigned char* damage, void*, void*, void*, float amount, int, const char* attack, int) {
    std::memset(damage, 0, 0x140), *reinterpret_cast<float*>(damage + 0x30) = amount;
    return add(attack), damage;
}
static void __fastcall facts(void* player, void*, int what, void*, void*, unsigned char* told_facts) {
    const auto* damage = *reinterpret_cast<unsigned char**>(told_facts + 4);
    if (what == 1 && told_facts[0] == 1 && told_facts[1] == 0x20 && *reinterpret_cast<unsigned short*>(told_facts + 0x84) == 77 && *reinterpret_cast<void**>(told_facts + 0xc4) == at<void*>(0x40e07508))
        paid = *reinterpret_cast<const float*>(damage + 0x30), paid_to += player == the_player;
}
static void* __fastcall name_id(unsigned short* id, void*, const char*) { return *id = 77, id; }

// --- The players and the hole ---
static unsigned char* other;
static void* __cdecl number(int index) { return index == 1 ? the_player : index == 2 ? other : nullptr; }
static bool __fastcall a_player(void* entity, void*) { return entity == the_player || entity == other; }
static std::map<void*, std::string> doing;
static bool __fastcall acts(void* player, void*, const char* what) { return doing[player] = what, true; }
static const char* __fastcall does(void* player, void*) { return doing[player].c_str(); }
static void* __fastcall same_one(void* self, void*) { return self; }
static std::map<void*, int> locked, held;
static void __fastcall lock(void* player, void*, bool on) { locked[player] = on; }
static bool __fastcall is_held(void* player, void*, unsigned) { return held[player] != 0; }
static void __fastcall hold(void* player, void*, unsigned flag) { held[player] = flag == 2; }
static void __fastcall release(void* player, void*, unsigned flag) { held[player] = held[player] && flag != 2; }
static void __cdecl release_of_others(void* player) { held[player] = 0; }
static bool* __fastcall has_it(bool* sent, void*, const bool* value) { return *sent = *value, sent; }
static bool has_pace(void* player) { return static_cast<bool*>(player)[0x3a31]; }
static bool dodging, protected_now;
static bool __cdecl dodges(void*) { return dodging; }
static bool __fastcall untouchable(void*, void*, int) { return protected_now; }
static float* __fastcall pace(float* sent, void*, const float* value) { return *sent = *value, sent; }
static float pace_of(void* player) { return *reinterpret_cast<float*>(static_cast<unsigned char*>(player) + 0x3a34); }
static Vec pushed;
static void __fastcall push(void*, void*, const Vec* v) { pushed = *v; }
static bool __fastcall mouth(void*, void*, int, Vec* at, Vec* angles) { return *at = {0, 0, 80}, *angles = {}, true; }
static void* made_owner;
static void __fastcall owned(unsigned char* self, void*, void* owner) { made_owner = owner, *reinterpret_cast<unsigned*>(self + 0x210) = *reinterpret_cast<unsigned*>(static_cast<unsigned char*>(owner) + 0x358); }
static void* __cdecl create_one(const char* name, int) { return std::strcmp(name, "ent_rupacitus_pulling") ? nullptr : pit; }
static int __cdecl spawn_it(void* entity) { return method<void(__fastcall*)(void*, void*)>(entity, 26)(entity, nullptr), 0; }
static void __cdecl remove_it(void* entity) { add(entity == pit ? "hole removed" : "removed"); }
static void* thinks;
static void* __fastcall set_think(void*, void*, void* function, float, const char*) { return thinks = function; }
static float next_think;
static void __fastcall think_at(void*, void*, float when, const char*) { next_think = when; }
static bool __fastcall captures(void*, void*, const char* action) { return !std::strcmp(action, "rupacitus_attack_absorb"); }
static std::string taken;
static bool __fastcall take(void*, void*, void*, const char* by, const char* attachment) { return taken = std::string(by) + " " + attachment, true; }
static int told_of_change, screen_texts, captures_gone;
static unsigned char boss_edict[64];
static void __fastcall field_changed(void* edict, void*, unsigned offset) { told_of_change += edict == boss_edict && offset >= npc::BASE_SIZE && offset < npc::BASE_SIZE + 48; }
static int __fastcall lines_of_text(void*, void*) { return 4; }
static int __fastcall not_the_lines(void*, void*) { return 99; }  // The slot before, of another function
static void __fastcall over_him(void*, void*, int line, const char* what, float seconds, int red, int green, int blue, int alpha) {
    screen_texts += line == 5 && !std::strcmp(what, "Select Path Fail") && seconds == 3 && red == 255 && !green && !blue && alpha == 255;
}
static void __fastcall capture_goes(void*, void*, int flags) { captures_gone += flags; }
static bool __fastcall base_let_go(void*, void*, void*, bool last) { return add("let go"), last; }
static void __fastcall damage_name(void*, void*, const char* name) { add(name); }
static unsigned short damage_flags;
static float damage_force;
static void __fastcall suffer(void* who, void*, unsigned char* damage, const Vec* way, void*) {
    damage_flags = *reinterpret_cast<unsigned short*>(damage + 0x88), damage_force = *reinterpret_cast<float*>(damage + 0x0c);
    add(who == the_player && way->z == -100 ? "player suffers" : "?");
}
static void* __fastcall plain_damage(unsigned char* damage, void*, void*, void*, float, int) { return std::memset(damage, 0, 0x140), damage; }
static void __fastcall one_float(void*, void*, float, float) {}
static void __fastcall duel_base(void*, void*) { add("duel"); }
static bool base_moves;
static void __fastcall base_stuck(void*, void*) { base_moves = true; }
static void* __fastcall base_filter(void*, void*) { return &base_moves; }
static int destroyed;
static void* __fastcall base_destroy(void* self, void*, int) { return ++destroyed, self; }
static void listed(void* entity, int index) {
    const unsigned serial = 9;
    auto* line = *at<unsigned char**>(0x40cb3740) + index * 0x10 + 4;
    *reinterpret_cast<void**>(line) = entity, *reinterpret_cast<unsigned*>(line + 4) = serial;
    *reinterpret_cast<unsigned*>(static_cast<unsigned char*>(entity) + 0x358) = index | serial << 14;
}
}  // namespace serpent

static void serpent_of_the_lake() {
    using namespace serpent;
    using namespace rupacitus;
    using npc::ANIM_EVENT;
    // What is answered here goes back to what it was, for the tests that follow.
    std::vector<std::pair<unsigned, std::string>> before;
    const auto stand = [&](unsigned address, auto function) {
        before.push_back({address, std::string(at<const char*>(address), 5)});
        answer(address, reinterpret_cast<void*>(function));
    };
    stand(0x40489760, as_it_is);
    boss = create("npc_rupacitus"), pit = create("ent_rupacitus_pulling");
    if (!boss || !pit) return;
    auto* self = reinterpret_cast<Boss*>(boss);
    const auto name = [](void* one) { return std::string(method<const char*(__fastcall*)(void*, void*)>(one, 9)(one, nullptr)); };
    check(name(boss) == "CNPC_Rupacitus" && name(pit) == "CEntBlackholeForRupacitus" && method<int(*)()>(boss, 58)() == 0x7e, "names of Rupacitus and of the hole");
    check(method<bool(__fastcall*)(void*, void*)>(boss, npc::SCHEDULES_LOADED)(boss, nullptr), "schedules of Rupacitus");
    std::fflush(stdout);

    int index = 60;
    for (Point& point : points) {
        auto* made = create(point.entity);
        if (!made) return;
        point.made = made;
        key(made, "targetname", point.name);
        if (point.type) check(key(made, "type", point.type) && key(made, "linked_nodes", point.links) && key(made, "direction", point.direction ? point.direction : ""), "keys of a node");
        else check(!key(made, "linked_nodes", "1"), "a point has no links");
        ours(made, 18, reinterpret_cast<void*>(where));
        listed(made, index++);
    }
    check(name(points[0].made) == "CEnterWaterJumpPoint" && name(points[2].made) == "CGroundCenter" && name(points[6].made) == "CSwimFadeOutPoint" && name(points[14].made) == "CAreaAttackTrack" &&
              !std::strcmp(static_cast<Track*>(points[14].made)->direction, "left") && !std::strcmp(name_of(points[4].made), "North"), "points of the map");
    std::fflush(stdout);

    link(script);
    for (auto& [_, one] : actions) link(one);
    const struct { unsigned at; void* to; } answers[] = {
#define TO(address, function) {address, reinterpret_cast<void*>(function)}
        TO(0x401b0b60, scripts), TO(0x401b0ac0, script_of), TO(0x401b0b10, action_script), TO(0x408b53c0, find_key), TO(0x408b5570, key_integer), TO(0x408b56b0, key_float),
        TO(0x408b66a0, key_text), TO(0x408b4700, first_key), TO(0x408b4710, next_key), TO(0x408b44d0, key_name), TO(0x40151b20, serpent::by_class), TO(0x4035faa0, mission),
        TO(0x402fb1f0, center_text), TO(0x4038c130, head_text), TO(0x403a5860, serpent::mode_now), TO(0x403938c0, attack), TO(0x4010cb60, movement), TO(0x40118370, solid),
        TO(0x403ac650, base_failed), TO(0x40029f70, serpent::play), TO(0x4006fa50, schedule_now), TO(0x4010a270, flies), TO(0x4010cfe0, turns), TO(0x403a5bc0, wants_direction),
        TO(0x403acbc0, turn_now), TO(0x408ef790, to_forward), TO(0x408efad0, to_angles), TO(0x400d3ca0, one_sequence), TO(0x400d3cc0, bone), TO(0x40768f00, split), TO(0x400e6680, nothing),
        TO(0x400fbbc0, event_for), TO(0x403d7a90, base_event), TO(0x408bcca0, blow_name), TO(0x403deb40, suffers), TO(0x402cacc0, make_damage), TO(0x405334c0, facts), TO(0x4076de70, name_id),
        TO(0x4003d580, nothing), TO(0x402f9b80, serpent::number), TO(0x407ec1d0, acts), TO(0x407e3240, does), TO(0x405380a0, same_one), TO(0x405380f0, same_one), TO(0x407e3330, same_one),
        TO(0x405511d0, serpent::lock), TO(0x408209f0, is_held), TO(0x40824ea0, serpent::hold), TO(0x40824ef0, release), TO(0x403fd160, release_of_others), TO(0x4054aa80, has_it), TO(0x400ff660, over_him), TO(0x403fd230, dodges), TO(0x403fdae0, pace), TO(0x40116850, serpent::push),
        TO(0x400cfce0, mouth), TO(0x400d44a0, one_sequence), TO(0x406a5920, serpent::create_one), TO(0x402fac60, spawn_it), TO(0x402f9b60, remove_it), TO(0x40118100, serpent::set_think),
        TO(0x401181b0, think_at), TO(0x4065c440, serpent::captures), TO(0x4065d740, base_let_go), TO(0x402c98b0, damage_name), TO(0x402ca0b0, nothing_4), TO(0x40115020, serpent::suffer),
        TO(0x402cac40, plain_damage), TO(0x402c9e10, nothing_c), TO(0x402ca380, nothing_c), TO(0x40230f60, same_one), TO(0x40107430, nothing), TO(0x4010ceb0, nothing_4),
        TO(0x400e9d10, nothing), TO(0x40136190, nothing_4), TO(0x40135f40, nothing_4), TO(0x40117a30, nothing_4), TO(0x40114ff0, nothing_c), TO(0x40115000, nothing_c), TO(0x40114940, nothing_c),
        TO(0x403e1db0, nothing), TO(0x400380e0, nothing_4), TO(0x40080940, one_float), TO(0x401178b0, nothing_4), TO(0x40117900, nothing_4), TO(0x40026510, nothing_4), TO(0x400243a0, nothing_4),
        TO(0x400243c0, nothing_4), TO(0x40234710, nothing_4), TO(0x403b9de0, nothing_4), TO(0x403b9e50, nothing_4), TO(0x403b9d80, nothing_4), TO(0x4003df70, nothing), TO(0x403cc0b0, nothing),
        TO(0x403c1040, nothing), TO(0x403a4f10, nothing), TO(0x403da840, some_schedule), TO(0x403cc780, nothing_4), TO(0x403d43c0, nothing_4), TO(0x40088d00, nothing_4), TO(0x40088cf0, nothing_4),
        TO(0x403baae0, duel_base), TO(0x403a4440, nothing_8), TO(0x403abee0, base_filter), TO(0x40489830, base_destroy), TO(0x4001ab40, field_changed),
#undef TO
    };
    for (const auto& a : answers) stand(a.at, a.to);
    // The three answers to a duel and the way out of a wall are called through the table of the base.
    auto** base = at<void**>(0x40b63e7c);
    stand(0x403a71e0, duel_base), stand(0x403a7220, duel_base), stand(0x403babb0, duel_base);
    before.push_back({0, {}});
    stand(static_cast<unsigned>(static_cast<unsigned char*>(base[784]) - dll + 0x40000000), base_stuck);

    for (void* one : {static_cast<void*>(boss), static_cast<void*>(pit)}) ours(one, 18, reinterpret_cast<void*>(where)), ours(one, 19, reinterpret_cast<void*>(turned)), ours(one, 28, reinterpret_cast<void*>(nothing_4));
    ours(boss, 156, reinterpret_cast<void*>(vectors)), ours(boss, npc::TELEPORT, reinterpret_cast<void*>(serpent::goes)), ours(boss, npc::TASK_COMPLETE, reinterpret_cast<void*>(task_over));
    ours(boss, npc::IS_ACTIVITY_FINISHED, reinterpret_cast<void*>(is_over)), ours(boss, npc::AUTO_MOVEMENT, reinterpret_cast<void*>(nothing_8)), ours(boss, 449, reinterpret_cast<void*>(nothing));
    ours(boss, 766, reinterpret_cast<void*>(nothing)), ours(boss, 140, reinterpret_cast<void*>(nothing_4)), ours(boss, 42, reinterpret_cast<void*>(lines_of_text)), ours(boss, 40, reinterpret_cast<void*>(not_the_lines));
    ours(pit, 21, reinterpret_cast<void*>(owned)), ours(pit, 35, reinterpret_cast<void*>(nothing));
    auto* player = static_cast<unsigned char*>(the_player);
    void* const old_answer = (*static_cast<void***>(the_player))[99];
    ours(the_player, 99, reinterpret_cast<void*>(a_player)), ours(the_player, 387, reinterpret_cast<void*>(serpent::untouchable)), ours(the_player, 18, reinterpret_cast<void*>(where));
    other = static_cast<unsigned char*>(std::calloc(1, 0x8000));
    *reinterpret_cast<void**>(other) = *reinterpret_cast<void**>(player);
    listed(boss, 40), listed(pit, 41), listed(other, 42), listed(player, 1);
    placed = 2, places[0] = {player, {1000, 0, 0}}, places[1] = {other, {600, 600, 0}};
    player[0xf4] = other[0xf4] = 2, player[0x9c] = other[0x9c] = 0;
    *reinterpret_cast<unsigned*>(player + 0xb8) = *reinterpret_cast<unsigned*>(other + 0xb8) = 0;
    void* const told_everybody = engine_methods[41];
    engine_methods[40] = reinterpret_cast<void*>(tell), engine_methods[41] = reinterpret_cast<void*>(everybody);
    static unsigned char motor[0x200];
    static void* navigator_methods[16];
    static void* navigator[] = {navigator_methods};
    navigator_methods[6] = reinterpret_cast<void*>(nothing_8);
    *reinterpret_cast<void**>(boss + npc::MOTOR) = motor, *reinterpret_cast<void**>(boss + npc::NAVIGATOR) = navigator;
    static unsigned life = 1000 ^ 0x5a5a5a5a, most = 1000 ^ 0x5a5a5a5a;
    static unsigned char scramble = 0x5a, scramble_of_most = 0x5a;
    *reinterpret_cast<void**>(boss + 0x90) = &life, *reinterpret_cast<void**>(boss + 0x94) = &scramble, *reinterpret_cast<void**>(boss + 0x88) = &most, *reinterpret_cast<void**>(boss + 0x8c) = &scramble_of_most;
    float &clock = *reinterpret_cast<float*>(globals), &now = *reinterpret_cast<float*>(globals + 0x0c), &tick = *reinterpret_cast<float*>(globals + 0x1c);
    int& players = *reinterpret_cast<int*>(globals + 0x14);
    clock = 100, now = 3000, tick = 0.05f, players = 3;  // The last number is never looked at, as in the NA

    // The event both DLLs know may still not be in client-native/include/anim_events.h.
    const auto number_of = [](const char* what) {
        const int place = at<int(__fastcall*)(void*, void*, const char*)>(0x402c6ff0)(at<void*>(0x40d6c210), nullptr, what);
        const int* known = place < 0 ? nullptr : *at<int**>(0x40d6c1fc) + place * 3;
        return known && !reinterpret_cast<const short*>(known)[5] ? *known : -1;
    };
    constexpr const char* AREA_EVENT = "AE_RUPACITUS_SWIM_CREATE_ANIMATING_AREA_ATTACK";
    if (number_of(AREA_EVENT) < 0) at<int(__cdecl*)(const char*, int, unsigned)>(0x40168370)(AREA_EVENT, 0x2000, anim_event::BOTH_SIDES);
    check(number_of("AE_CREATE_PROJECTILE") == 0x7b && number_of("AE_THROW_PROJECTILE") == 0x7f && number_of(AREA_EVENT) > 0x11a, "events both DLLs know");
    const auto event = [&](const char* what, const char* options) {
        const int both = number_of(what);
        const anim_event::Event said = {both < 0 ? at<int(__cdecl*)(const char*)>(0x401683e0)(what) : both, options};
        method<void(__fastcall*)(void*, void*, const void*)>(boss, ANIM_EVENT)(boss, nullptr, &said);
    };
    const auto begin = [&](int which) { method<void(__fastcall*)(void*, void*, const int*)>(boss, npc::START_TASK)(boss, nullptr, &which); };
    const auto go_on = [&](int which) { return tasks = 0, method<void(__fastcall*)(void*, void*, const int*)>(boss, npc::RUN_TASK)(boss, nullptr, &which), tasks == 1; };
    const auto call = [&](void* one, int slot) { method<void(__fastcall*)(void*, void*)>(one, slot)(one, nullptr); };
    const auto has = [&](int condition) { return at<bool(__fastcall*)(void*, void*, int)>(0x4002e740)(boss, nullptr, condition); };
    const auto choose = [&] { return method<int(__fastcall*)(void*, void*)>(boss, npc::SELECT_SCHEDULE)(boss, nullptr); };
    const auto activity = [&](const char* text) { return played == at<int(__cdecl*)(const char*)>(0x40002fb0)(text); };
    const auto moves = [&](float seconds) { return method<bool(__fastcall*)(void*, void*, float)>(boss, 603)(boss, nullptr, seconds); };
    static unsigned char damage[0x140];
    const auto strike = [&] { return method<int(__fastcall*)(void*, void*, void*)>(boss, 347)(boss, nullptr, damage); };
    *reinterpret_cast<unsigned*>(damage + 0x2c) = *reinterpret_cast<unsigned*>(player + 0x358);

    // --- What the clients know of him ---
    {
        auto* const sent = method<Class*(__cdecl*)()>(boss, 10)();
        const auto* table = static_cast<Table*>(sent->table);
        const auto prop = [&](int i) { return std::string(*reinterpret_cast<char**>(table->props + i * 0x4c + 0x2c)); };
        check(!std::strcmp(sent->name, "CNPC_Rupacitus") && !std::strcmp(method<const char*(__cdecl*)()>(boss, 11)(), "CNPC_Rupacitus") && !std::strcmp(table->name, "DT_NPC_Rupacitus") && table->count == 3,
              "network class of Rupacitus");
        check(prop(0) == "baseclass" && prop(1) == "m_areaAttackPos" && prop(2) == "m_areaAttackPos" && !std::strcmp((*reinterpret_cast<Table**>(table->props + 0x40))->name, "DT_Heroes_AI_BaseActor"),
              "what it sends");
        const auto number_at = [&](int i, int offset) { return *reinterpret_cast<int*>(table->props + i * 0x4c + offset); };
        check(number_at(1, 0x08) == 2 && number_at(1, 0x34) == 4 && number_at(1, 0x44) == npc::BASE_SIZE && number_at(2, 0x08) == 4 && number_at(2, 0x20) == 4 && number_at(2, 0x24) == 12, "four whole vectors");
        const auto* keys = method<const entity::DataMap*(__cdecl*)()>(boss, 13)();
        check(!std::strcmp(keys->name, "CNPC_Rupacitus") && keys->count == 1 && !keys->fields[0].name && keys->base == method<const entity::DataMap*(__cdecl*)()>(at<void*>(0x40b63e7c) ? boss : boss, 13)()->base,
              "no key of its own");
    }

    // --- Spawn ---
    *reinterpret_cast<void**>(boss + 0x178) = boss_edict;
    call(boss, 26);
    *reinterpret_cast<void**>(boss + 0x178) = nullptr;
    check(told_of_change == 4 && near_to(self->area_attack[0].y, 936) && near_to(self->area_attack[1].x, 1032) && near_to(self->area_attack[2].y, -1168) && near_to(self->area_attack[3].x, -1040),
          "the clients know the four edges");
    check(self->group_count == 2 && self->groups[0].count == 2 && self->groups[0].most == 2 && self->groups[0].has_first && self->groups[1].actions[0].kind == AREA_ATTACK, "groups of the script");
    const Action& drop = self->groups[0].actions[0];
    check(drop.kind == PROJECTILE && drop.most == 20 && drop.most_rushes == 2 && near_to(drop.speed, 900) && near_to(drop.turn_by, 0.8f) && near_to(drop.up_by, 0.9f) && near_to(drop.period, 0.7f) &&
              !std::strcmp(drop.projectile, "rupacitus_bubble"), "values of an action");
    check(self->players == 2 && self->facing_count == 1 && self->left_count == 1 && self->right_count == 2 && near_to(self->jump_point.x, 500) && near_to(self->center.z, 64), "points found");
    void* capture = *reinterpret_cast<void**>(boss + npc::SNATCH);
    check(capture && motor[0x70] == 1, "he can capture and turn");
    std::fflush(stdout);

    // --- He runs to the shore and jumps ---
    event("AE_RUPACITUS_START_ENTER_WATER_JUMP", "");
    check(has(COND_JUMP) && choose() == SCHED_JUMP && choose() == 0x55, "he wants to jump, once");
    tasks = 0, begin(0x29);
    check(tasks == 1 && near_to(*reinterpret_cast<float*>(boss + npc::SAVED_POSITION), 500), "way to the shore");
    begin(MOVE_TO_JUMP);
    begin(FACE_JUMP), go_on(FACE_JUMP);
    check(tasks == 0 && motor[0x70] == 0 && near_to(target.x, 900) && turning == 1, "he looks at the lake");
    begin(JUMP);
    check(self->state == DIVING && self->in_water && move_kind == 4 && motor[0x70] == 1 && (activity("ACT_RUPACITUS_ENTER_WATER_LEFT") || activity("ACT_RUPACITUS_ENTER_WATER_RIGHT")), "he jumps");
    check(!moves(0.1f) && !go_on(JUMP), "the animation takes him");
    call(boss, 784);
    void* const filter = method<void*(__fastcall*)(void*, void*)>(boss, 193)(boss, nullptr);
    check(!base_moves && filter != &base_moves && !method<bool(__fastcall*)(void*, void*, void*, int)>(filter, 0)(filter, nullptr, nullptr, 0) && method<int(__fastcall*)(void*, void*)>(filter, 1)(filter, nullptr) == 2,
          "in the water nothing stops him");
    flush();
    over = true;
    check(go_on(JUMP) && self->group == &self->groups[0] && self->state == SWIMMING, "the dive begins");
    check(flush() == "bubble_gauge_visible 1;bubble_gauge_init 2;" && has(COND_READY) && near_to(self->group->available, 220) && near_to(self->group->ends, 130), "the gauge of the bubbles");
    std::fflush(stdout);

    // --- Ready ---
    check(choose() == SCHED_READY && self->group->now == &self->group->first, "first he gets ready");
    boss_angles = {3, 0, 0}, bone_at = {0, 0, 100}, bone_angles = {50, 40, 30}, boss_at = {10, 0, 50};
    tasks = 0, begin(DO_ACTION);
    check(!tasks && near_to(gone_to.z, 100) && near_to(gone_to.x, 10) && near_to(gone_angles.y, 40) && near_to(gone_angles.x, 3) && activity("ACT_RUPACITUS_SWIMMING_VERTICAL"), "his body goes to where the animation left it");
    check(moves(0.1f) && near_to(speed.x, 470), "he goes ahead");
    *reinterpret_cast<unsigned*>(boss + 0x6c) = 8, clock = 101;
    check(!go_on(DO_ACTION), "not while the clients do not follow him");
    *reinterpret_cast<unsigned*>(boss + 0x6c) = 0;
    check(go_on(DO_ACTION), "ready");
    boss_angles = {}, flush();

    // --- Bubbles ---
    boss_at = {0, 0, 0};
    self->group->actions[1].ready = false;
    call(boss, 463);
    check(has(COND_PROJECTILE) && choose() == SCHED_PROJECTILE && self->group->now == &drop, "he chooses the bubbles");
    begin(DO_ACTION);
    check(self->group->bubble && !drop.ready && flush() == "#Heroes_Message_rupacitus_swim_bubble;", "the players are told how to hurt him");
    go_on(DO_ACTION);
    check(self->state == SWIMMING && drop.node == 1 && near_to(drop.to.x, 1000) && activity("ACT_RUPACITUS_SWIMMING_HORIZONTAL"), "to the start of the track ahead");
    moves(0.1f);
    check(near_to(speed.x, 900 * 1.1f) && near_to(set_angles.y, 0), "speed on the track");
    boss_forward = {0, 1, 0};
    moves(0.1f);
    check(speed.x > 0 && speed.y > speed.x && set_angles.y > 70 && set_angles.y < 90, "he turns little by little");
    boss_forward = {1, 0, 0}, boss_at = {1001, 0, 0};
    go_on(DO_ACTION);
    check(drop.node == 2 && near_to(drop.to.x, 2000), "the next node is the one ahead");
    check(flush().empty(), "not yet time to throw");
    clock = 101.8f, places[1].at = {60000, 0, 0};
    go_on(DO_ACTION);
    check(flush() == "create rupacitus_bubble 1 bubble_left;throw;" && drop.thrown == 1, "a bubble from the side of the arena");
    go_on(DO_ACTION);
    check(flush().empty(), "one in each period");
    std::fflush(stdout);

    // --- The rush over the ground ---
    clock = 112, self->center = {0, 10, 64};
    boss_forward = {0.6f, 0.8f, 0};
    go_on(DO_ACTION), go_on(DO_ACTION);
    check(drop.step == AWAY && !_stricmp(drop.side, "north") && near_to(drop.to.y, 5000), "he goes away between two points");
    flush();
    boss_at = {-10, 5010, 0};
    go_on(DO_ACTION);
    check(drop.step == RUSH && near_to(gone_angles.y, 270) && near_to(set_angles.y, 270) && near_to(gone_to.y, 10 + 4200) && near_to(gone_to.z, 95), "and comes back over the surface, facing the center");
    over = false, go_on(DO_ACTION);
    check(self->state == SCRIPTED && activity("ACT_RUPACITUS_SWIMMING_RUSH_GROUND") && moves(0.1f), "he rushes over the ground");
    flush();
    event("AE_RUPACITUS_TELEPORT_TO_RUSH_GROUND_END", "left");
    check(flush() == "teleport;" && near_to(gone_to.x, 0) && near_to(gone_angles.y, 0), "no point of that name: the origin, as in the NA");
    std::strcpy(self->groups[0].actions[0].side, "east");
    event("AE_RUPACITUS_TELEPORT_TO_RUSH_GROUND_END", "right");
    check(near_to(gone_to.x, -701) && near_to(gone_angles.y, -270), "he comes out on the opposite side");
    over = true, go_on(DO_ACTION);
    check(drop.step == RUSH_END && (activity("ACT_RUPACITUS_SWIMMING_RUSH_GROUND_END_LEFT") || activity("ACT_RUPACITUS_SWIMMING_RUSH_GROUND_END_RIGHT")), "end of the rush");
    go_on(DO_ACTION);
    check(drop.step == FIRST_NODE && drop.rushes == 1 && near_to(drop.next_rush, 122), "back to the track");
    boss_forward = {1, 0, 0}, boss_at = {0, 0, 0}, go_on(DO_ACTION);
    check(self->state == SWIMMING && drop.node == 1, "swimming again");
    std::fflush(stdout);

    // --- The bubbles are broken ---
    flush();
    blow = "sword";
    check(strike() == 0 && self->group->remaining == 2, "only javelins break them");
    blow = "javelin";
    check(strike() == 0 && self->group->remaining == 1 && self->javelins[1] == 1 && flush() == "bubble_gauge_reduce;", "one bubble less");
    strike();
    check(flush() == "bubble_gauge_reduce;rupacitus_out_of_water_success;rupacitus_minigame_judge_success;" && (life ^ scramble * 0x01010101u) == 900 && near_to(paid, 100) && paid_to == 1, "he loses a tenth of his life");
    check(self->group->success && has(COND_ESCAPE), "and has to leave the water");
    call(boss, npc::INTERRUPTS);
    int stops = 0;
    for (int i = 0; i < 8; ++i) stops += *reinterpret_cast<int*>(boss + 0xc94 + 4 * i) != 0;
    check(stops == 1, "which stops what he does");
    check(choose() == SCHED_ESCAPE && self->group->now == &self->group->actions[1] && drop.ready, "he escapes");
    boss_at = {4000, 0, 0};
    begin(DO_ACTION);
    check(!std::strcmp(self->group->now->side, "east") && !self->group->bubble, "the nearest way out");
    boss_at = {5001, 0, 0};
    check(!go_on(DO_ACTION) && near_to(gone_to.x, 4200) && near_to(set_angles.y, 180), "he comes from there");
    over = false;
    check(!go_on(DO_ACTION) && self->state == SCRIPTED && activity("ACT_RUPACITUS_ESCAPE_WATER_LANDING"), "and lands");
    over = true;
    check(go_on(DO_ACTION) && has(COND_OFF) && choose() == SCHED_OFF, "the dive is over");
    flush(), tasks = 0, begin(SWIM_OFF);
    check(tasks == 1 && !self->group && self->state == ON_GROUND && !self->in_water && move_kind == 3 && flush() == "bubble_gauge_visible 0;attack rupacitus_low_health;", "tired on the ground");
    check(!moves(0.1f), "he walks as the others do");
    call(boss, 784);
    check(base_moves, "and can be stuck again");
    std::fflush(stdout);

    // --- From the ground, the group that sweeps the edges ---
    self->groups[0].weight = 0, self->groups[1].weight = 1;
    clock = 150;
    event("AE_RUPACITUS_START_ENTER_WATER_GROUND", "");
    check(choose() == SCHED_GROUND, "he dives from the ground");
    begin(GROUND_BEGIN);
    check(activity("ACT_RUPACITUS_ENTER_WATER_GROUND_BEGIN") && go_on(GROUND_BEGIN) && !self->group, "first half");
    event("AE_RUPACITUS_TELEPORT_TO_ENTER_GROUND_END", "left");
    check(self->state == DIVING && near_to(gone_to.x, -700) && near_to(gone_angles.y, -90), "to the other end");
    begin(GROUND_END);
    check(go_on(GROUND_END) && self->group == &self->groups[1], "second half");
    choose();
    self->group->actions[1].ready = false;
    call(boss, 463);
    check(choose() == SCHED_AREA_ATTACK, "he sweeps the edges");
    boss_at = {0, 0, 0}, begin(DO_ACTION);
    Action& area = self->group->actions[0];
    check(area.node == 7 && self->group->bubble && near_to(area.ends, 180), "from the start of the other track");
    flush();
    event("AE_RUPACITUS_SWIM_CREATE_ANIMATING_AREA_ATTACK", "01 rupacitus_water_wall");
    check(flush() == "base 247 01 rupacitus_water_wall;base 248 set_custom_angle 0 270 0;", "the wall of water looks inside");
    boss_at = {1001, 0, 0}, over = false, go_on(DO_ACTION);
    check(area.node == 8, "to the node of the attack");
    boss_at = {2001, 0, 0}, self->center = {0, 10, 64};
    boss_right = {0, 1, 0}, self->center.y = -10;
    go_on(DO_ACTION);
    check(activity("ACT_RUPACITUS_SWIMMING_TAIL_SWING_LEFT") && area.node == 7, "his tail strikes on the side of the arena");
    self->center = {0, 10, 64}, boss_right = {0, -1, 0};
    boss_at = {999, 0, 0}, area.node = 99, go_on(DO_ACTION);
    check(screen_texts == 1 && area.node == 99, "a node that is not in the map is told on the screen");
    clock = 181, area.node = 7;
    check(go_on(DO_ACTION), "until his time ends");
    call(boss, 463);
    check(has(COND_ESCAPE), "the time of the group too");
    choose();
    flush();
    method<void(__fastcall*)(void*, void*, int)>(boss, npc::TASK_FAILED)(boss, nullptr, 0x0e);
    check(has(COND_ESCAPE) && base_failure == 0x0e, "without a way he leaves");
    choose();
    call(boss, 840);
    check(!self->group && self->state == ON_GROUND && group == 0x1a && self->solid == *reinterpret_cast<int*>(boss + 0x218) && flush() == "duel;bubble_gauge_visible 0;", "a duel takes him out of the water");
    self->solid = 9;
    event("AE_RUPACITUS_DUEL_HOLD_END", "");
    check(group == 9 && self->solid == -1, "he is solid again");
    std::fflush(stdout);

    // --- The mouth ---
    boss_at = {0, 0, 0}, places[0].at = {1000, 0, 0}, places[1].at = {-900, 0, 0};
    doing[player] = doing[other] = "BattleIdle";
    *reinterpret_cast<Vec*>(player + 0x250) = {10, 0, 0};
    *reinterpret_cast<Vec*>(other + 0x250) = {};
    event("AE_RUPACITUS_PULLING_ON", "");
    check(self->hole == *reinterpret_cast<unsigned*>(pit + 0x358) && made_owner == boss && thinks && near_to(next_think, 3000), "the hole opens");
    const auto hole_thinks = [&] { reinterpret_cast<void(__fastcall*)(void*, void*)>(thinks)(pit, nullptr); };
    hole_thinks();
    check(!held[player] && near_to(next_think, 3000.05f), "it waits a little");
    now = 3000.2f, hole_thinks(), hole_thinks();
    check(held[player] && near_to(pace_of(player), 0.9f) && near_to(pushed.x, -55) && near_to(speed.x, 9), "who is in front is dragged");
    check(!held[other], "who is far behind is not");
    *reinterpret_cast<Vec*>(player + 0x250) = {}, hole_thinks();
    check(near_to(pushed.x, -500), "who stands still is torn away");
    places[1].at = {-700, 0, 0}, hole_thinks();
    check(held[other] && near_to(pushed.x, -55), "who is near and beside is pushed out");
    protected_now = true, held[player] = 0, hole_thinks();
    check(!held[player], "who cannot be touched is left alone");
    dodging = true, hole_thinks();
    check(held[player], "but not who only dodges");
    protected_now = dodging = false;
    // The pace of its own and the one of the hole
    const auto own_pace = [&](void* who, float value) { at<void(__fastcall*)(void*, void*, float)>(0x405525a0)(who, nullptr, value); };
    const auto own_switch = [&](void* who, bool on) { at<void(__fastcall*)(void*, void*, bool)>(0x40552570)(who, nullptr, on); };
    check(has_pace(player) && near_to(pace_of(player), 0.9f), "it walks slower");
    own_pace(player, 2);
    check(near_to(pace_of(player), 1.8f), "what changes its own pace meanwhile counts too");
    hole_thinks(), check(near_to(pace_of(player), 1.8f), "and goes on counting");
    own_switch(player, false), check(!has_pace(player), "it can be turned off");
    hole_thinks(), check(has_pace(player) && near_to(pace_of(player), 0.9f), "but the hole turns it on again");
    places[0].at = {1400, 0, 0}, hole_thinks();
    check(!held[player] && !has_pace(player), "out of reach it walks as before");
    own_switch(player, true), own_pace(player, 1.5f), check(has_pace(player) && near_to(pace_of(player), 1.5f), "outside the hole nothing changes");
    places[0].at = {1000, 0, 0}, hole_thinks(), check(near_to(pace_of(player), 1.35f), "the two paces together");
    places[0].at = {1400, 0, 0}, hole_thinks(), check(!held[player] && has_pace(player) && near_to(pace_of(player), 1.5f), "its own pace comes back");
    held[player] = 1, own_pace(player, 3), check(near_to(pace_of(player), 1.5f), "the holes of the 1.69 go on as they were");
    hole_thinks(), check(!held[player], "and let go in their own way");
    own_switch(player, false), held[other] = 0, players = 2, hole_thinks();
    check(!held[other], "the last number is not looked at"), players = 3;
    places[0].at = {150, 0, 0}, hole_thinks();
    check(near_to(pace_of(player), 0) && self->pulled_count == 1 && locked[player] && doing[player] == "TakeSnatchSandStorm" && !std::strcmp(told, "cl_predict 0"), "at the mouth he floats");
    doing[player] = "Hit", hole_thinks();
    check(doing[player] == "TakeSnatchSandStormBreeze" && self->pulled_count == 1, "and goes on floating");
    places[0].at = {400, 0, 0}, hole_thinks();
    check(doing[player] == "BattleIdle" && !locked[player] && !self->pulled_count && !std::strcmp(told, "cl_predict 1"), "farther away he is free");
    places[0].at = {100, 0, 0}, hole_thinks();
    std::fflush(stdout);
    event("AE_RUPACITUS_PULLING_END", "");
    check(flush() == "hole removed;" && !held[player] && !held[other] && self->pulled_count == 1 && self->hole == 0xffffffff, "the hole closes with him still inside");

    void* const own_take = (*static_cast<void***>(capture))[2];
    ours(capture, 2, reinterpret_cast<void*>(serpent::take));
    blow = "rupacitus_attack_absorb";
    method<void(__fastcall*)(void*, void*, void*, void*)>(boss, 70)(boss, nullptr, damage, other);
    check(taken.empty(), "who was not dragged is not swallowed");
    method<void(__fastcall*)(void*, void*, void*, void*)>(boss, 70)(boss, nullptr, damage, player);
    check(taken == "ValveBiped.Bip01_Spine2 absorb_snatch" && !self->pulled_count && !locked[player], "swallowed");
    ours(capture, 2, own_take);
    call(boss, 437);
    check(has(COND_SNATCH) && boss[0x1a8c] == 1 && choose() == SCHED_SNATCH, "he looks at the center with the player");
    begin(FACE_CENTER);
    check(!go_on(FACE_CENTER) && near_to(target.y, 10) && motor[0x70] == 0, "for a while");
    clock += 3;
    check(go_on(FACE_CENTER) && motor[0x70] == 1, "and goes on");
    check(!std::strcmp(method<const char*(__fastcall*)(void*, void*)>(capture, 18)(capture, nullptr), "HangIdle"), "how the captured one hangs");
    locked[player] = 1;
    check(method<bool(__fastcall*)(void*, void*, void*, bool)>(capture, 21)(capture, nullptr, player, true) && flush() == "let go;rupacitus_attack_absorb_success;player suffers;" && damage_flags == 2 &&
              near_to(damage_force, -100) && !locked[player], "spat out with the harm of the attack");
    call(boss, 437), tasks = 0;
    method<void(__fastcall*)(void*, void*, bool)>(boss, 438)(boss, nullptr, true);
    check(!has(COND_SNATCH) && boss[0x1a8c] == 0 && tasks == 1, "the capture ends");
    for (int slot : {842, 843, 844}) call(boss, 437), call(boss, slot), check(!has(COND_SNATCH), "an answer to the duel forgets the capture");
    flush();
    std::fflush(stdout);

    // --- The rage ---
    blow = "javelin";
    event("AE_RUPACITUS_ENABLE_BLOCK_RAGE_MODE", "1 1 10 rage_success rage_fail");
    check(self->remaining == 3 && has(COND_BLOCK_RAGE) && flush() == "left 3;", "three javelins for two players");
    *reinterpret_cast<int*>(boss + 0x878) = 4;
    check(strike() == 1 && self->remaining == 3, "not in any part of the body");
    *reinterpret_cast<int*>(boss + 0x878) = 10;
    flush(), strike(), strike();
    check(flush() == "left 2;hurt;left 1;hurt;" && !self->rage_stopped, "in the marked ones");
    strike();
    check(flush() == "left 0;attack rage_fail;hurt;" && self->rage_stopped && !has(COND_BLOCK_RAGE) && has(0x24), "the rage is stopped");
    event("AE_RUPACITUS_RESERVE_RAGE_MODE", "");
    check(!has(COND_RAGE) && !self->rage_stopped, "so it does not come");
    event("AE_RUPACITUS_RESERVE_RAGE_MODE", ""), over = false, call(boss, npc::THINK);
    check(has(COND_RAGE) && flush().empty(), "not stopped, it waits for the animation");
    over = true, call(boss, npc::THINK);
    check(!has(COND_RAGE) && flush() == "attack rage_success;", "and comes");
    event("AE_RUPACITUS_ENABLE_BLOCK_RAGE_MODE", "1 1 10 a b"), event("AE_RUPACITUS_DISABLE_BLOCK_RAGE_MODE", "");
    check(!has(COND_BLOCK_RAGE), "the time of the javelins ends");
    event("AE_RUPACITUS_TELEPORT_TO_GROUND_CENTER", "");
    check(near_to(gone_to.y, 10) && near_to(gone_to.z, 64), "to the center");
    flush(), event("AE_ANY_OTHER", "x");
    check(flush().find("base ") == 0, "the other events are of the base");
    std::fflush(stdout);

    // --- The end ---
    event("AE_RUPACITUS_PULLING_ON", "");
    now += 1, places[0].at = {100, 0, 0}, hole_thinks(), hole_thinks();
    check(self->pulled_count == 1 && locked[player], "somebody is in his mouth");
    event("AE_RUPACITUS_PULLING_TARGET_UNLOCK", "");
    check(!self->pulled_count && !locked[player], "the animation lets go");
    doing[player] = "BattleIdle", hole_thinks();
    self->state = ON_GROUND, clock = 500, self->groups[1].available = 0, begin(JUMP), go_on(JUMP);
    check(self->group && self->pulled_count == 1, "he dies in the water with somebody caught");
    flush();
    held[player] = held[other] = 1;
    stand(0x400e9830, base_destroy);
    method<void*(__fastcall*)(void*, void*, int)>(pit, 0)(pit, nullptr, 1);
    check(!held[player] && !held[other] && !thinks && destroyed == 1, "the hole gives the paces back when it goes");
    ours(capture, 1, reinterpret_cast<void*>(capture_goes));
    method<void*(__fastcall*)(void*, void*, int)>(boss, 0)(boss, nullptr, 1);
    check(destroyed == 2 && flush() == "hole removed;" && captures_gone == 1 && !*reinterpret_cast<void**>(boss + npc::SNATCH), "he goes with his hole and his capture");

    ours(the_player, 99, old_answer), ours(the_player, 18, reinterpret_cast<void*>(position_of));
    engine_methods[41] = told_everybody;
    for (auto one = before.rbegin(); one != before.rend(); ++one)
        if (one->first) std::memcpy(at<void*>(one->first), one->second.data(), 5);
    std::fflush(stdout);
}
