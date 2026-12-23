// The rubble that falls from the sky (sky_arrow.cpp) in the patched DLL. Part of entities.cpp, after the Eochaid.
#pragma once
#include "../include/sky_arrow.h"

namespace rubble {
static unsigned char *manager, *launchers[3], *last;
static void* __fastcall by_name(void*, void*, void* after, const char* name, void*, void*, void*, void*) {
    if (!std::strcmp(name, "eochaid_sky_manager")) return after ? nullptr : manager;
    if (!std::strcmp(name, "eochaid_climb_sky")) return after ? nullptr : last;
    if (std::strcmp(name, "eochaid_ground_sky")) return nullptr;
    for (int i = 0; i < 2; ++i)
        if (after == launchers[i]) return launchers[i + 1];
    return after ? nullptr : launchers[0];
}
static const char* words[4];
static int said;
static const char* __fastcall word(void*, void*, int which) { return words[which]; }
static int __fastcall word_count(void*, void*) { return said; }
static void* thinking;
static void* __fastcall set_think(void*, void*, void* think, float, const char*) { return thinking = think; }
static void* launched[8];
static int launches;
static void __fastcall launch(void* self, void*) { launched[launches++ % 8] = self; }
static Vec turned_to;
static void __fastcall turn_to(void*, void*, const Vec* angles) { turned_to = *angles; }
static int removed, marks, shakes, stopped;
static void __cdecl remove_it(void*) { ++removed; }
static void __cdecl mark(const void*, int, const char*) { ++marks; }
static void __cdecl shake(const Vec*, float force, float, float, float, int, bool air) { shakes += force == 800 && air; }
static void __fastcall stop(void*, void*) { ++stopped; }
static std::string sound, wave;
static void __fastcall play(void*, void*, const char* name, float, void*) { sound = name; }
static void* wave_owner;
static Vec wave_at;
static void* __cdecl grow(const char* name, void* owner, const Vec* at) { return wave = name, wave_owner = owner, wave_at = *at, nullptr; }
static bool friends;
static bool __cdecl no_friends(int) { return friends; }
static bool combat;
static void* __cdecl cast(void* what, int, const void*, const void*, int) { return combat ? what : nullptr; }
static int index;
static int __fastcall index_of(void*, void*, void*) { return index; }
static int solid;
static int __fastcall how_solid(void*, void*) { return solid; }
static bool immune;
static bool __fastcall is_immune(void*, void*) { return immune; }
}  // namespace rubble

static void rubble_from_the_sky() {
    using namespace rubble;
    const struct { unsigned address; void* function; } answers[] = {
        {0x401523e0, reinterpret_cast<void*>(by_name)}, {0x40118100, reinterpret_cast<void*>(set_think)}, {0x40688f00, reinterpret_cast<void*>(launch)},
        {0x4010cfe0, reinterpret_cast<void*>(turn_to)}, {0x402f9b60, reinterpret_cast<void*>(remove_it)}, {0x402fde10, reinterpret_cast<void*>(mark)},
        {0x402fbc60, reinterpret_cast<void*>(shake)}, {0x40758f60, reinterpret_cast<void*>(play)}, {0x4088cdb0, reinterpret_cast<void*>(grow)},
        {0x4071a700, reinterpret_cast<void*>(no_friends)}, {0x40993f57, reinterpret_cast<void*>(cast)}, {0x405b31a0, reinterpret_cast<void*>(nothing)},
        {0x405b30b0, reinterpret_cast<void*>(nothing)}, {0x4010ceb0, reinterpret_cast<void*>(dragon::move_to)},
    };
    for (const auto& one : answers) answer(one.address, one.function);
    void* const before[] = {engine_methods[20], engine_methods[52], engine_methods[53]};
    engine_methods[20] = reinterpret_cast<void*>(index_of), engine_methods[52] = reinterpret_cast<void*>(word_count), engine_methods[53] = reinterpret_cast<void*>(word);
    placed = 0;

    // The launchers of the map and their manager
    manager = create("env_ballista_manager"), last = create("env_ballista");
    for (auto& one : launchers) one = create("env_ballista");
    if (!manager || !last || !launchers[2]) return;
    place(manager, 40, {}), place(last, 41, {});
    for (int i = 0; i < 3; ++i) place(launchers[i], 42 + i, {});
    words[1] = "eochaid_sky_manager", words[2] = "eochaid_ground_sky", words[3] = "1", said = 4;
    run_command("cc_env_ballista_manager_regist_in_eochaid");
    check(*reinterpret_cast<int*>(manager + 0x3d8) == 3 && !manager[0x3dc], "three launchers, and it waits");
    words[2] = "eochaid_climb_sky", said = 3;
    run_command("cc_env_ballista_manager_regist_in_eochaid_end");

    unsigned char* boss = create("npc_eochaid");
    auto event = [&](const char* name) {
        const struct { int id; const char* options; } heard = {at<int(__cdecl*)(const char*)>(0x401683e0)(name), ""};
        method<void(__fastcall*)(void*, void*, const void*)>(boss, npc::ANIM_EVENT)(boss, nullptr, &heard);
    };
    float& now = *reinterpret_cast<float*>(globals + 0x0c);
    *reinterpret_cast<float*>(manager + 0x3e0) = 1.5f;
    event("AE_EOCHAID_NORMAL_ENV_BALISTA_ON");
    check(manager[0x3dc] && thinking && near_to(*reinterpret_cast<float*>(manager + 0x3e8), now + 1.5f), "the sky opens");
    auto choose = [&] { return at<void*(__fastcall*)(void*, void*)>(0x40688d00)(manager, nullptr); };
    void* round[] = {choose(), choose(), choose()};
    check(round[0] && round[1] && round[2] && round[0] != round[1] && round[1] != round[2] && round[0] != round[2], "the first round goes over all");
    check(choose() && choose(), "and goes on at random");
    launches = 0, now += 2, reinterpret_cast<void(__fastcall*)(void*, void*)>(thinking)(manager, nullptr);
    check(launches == 1 && launched[0] != last, "one each time");
    event("AE_EOCHAID_NORMAL_ENV_BALISTA_OFF");
    check(launches == 2 && launched[1] == last && !manager[0x3dc] && !thinking && *reinterpret_cast<unsigned*>(last + 0x468) == *reinterpret_cast<unsigned*>(manager + 0x358), "the last one when it closes");
    event("AE_EOCHAID_HARD_ENV_BALISTA_ON");
    check(!manager[0x3dc], "the hard one is another");

    // What falls
    unsigned char* arrow = create("eochaid_env_arrow");
    if (!arrow) return;
    check(!std::strcmp(method<const char*(*)()>(arrow, 9)(), "CEochaidEnvArrow"), "the rubble");
    const char* model = nullptr;
    method<const char**(__fastcall*)(void*, void*, const char**)>(arrow, 7)(arrow, nullptr, &model);
    check(model && std::strstr(model, "building_props_dbr_"), "a piece of building");
    method<void(__fastcall*)(void*, void*)>(arrow, 26)(arrow, nullptr);
    const Vec first = turned_to;
    const bool lying = std::strstr(model, "dbr_a") != nullptr;
    check(lying ? first.x == 0 && first.z >= 80 && first.z <= 100 : first.x < 360 && first.z < 360, "turned any way");
    turned_to = {}, method<void(__fastcall*)(void*, void*)>(arrow, 335)(arrow, nullptr);
    check(turned_to.x == first.x && turned_to.y == first.y && turned_to.z == first.z, "keeps it while it falls");

    static void *other_table[400], *collision[20];
    static unsigned char other[0x1000], trace[0x100];
    *reinterpret_cast<void**>(other) = other_table, *reinterpret_cast<void**>(other + 0x104) = collision;
    other_table[238] = reinterpret_cast<void*>(is_immune), collision[12] = reinterpret_cast<void*>(how_solid);
    place(arrow, 45, {100, 200, 300});
    ours(arrow, 18, reinterpret_cast<void*>(position_of)), ours(arrow, 343, reinterpret_cast<void*>(stop));
    *reinterpret_cast<Vec*>(trace + 0x0c) = {100, 200, 50};
    auto touch = [&] { method<void(__fastcall*)(void*, void*, void*, void*)>(arrow, 333)(arrow, nullptr, other, trace); };
    auto nothing_happened = [&] { return !removed && !marks && !dragon::blast_radius; };
    removed = 0, dragon::blast_radius = 0, dragon::effects.clear();
    solid = 8, index = 5, combat = true, touch(), check(nothing_happened(), "goes through what is not solid");
    solid = 0, combat = false, touch(), check(nothing_happened(), "and through things");
    combat = true, touch(), check(removed == 1 && dragon::blast_radius == 200 && dragon::effects == "effects/monster/S3_eochaid/meteo_explosion.efx;", "breaks on a player");
    immune = friends = true, dragon::blast_radius = 0, touch(), check(removed == 2 && !dragon::blast_radius, "not on the ones it cannot hurt"), immune = false;
    trace[0x42] = 4, touch(), check(removed == 3 && !dragon::blast_radius, "goes with the sky"), trace[0x42] = 0;
    index = 0, thinking = nullptr, dragon::effects.clear(), touch();
    check(stopped == 1 && marks == 1 && shakes == 1 && sound == "explosion_lv6" && !dragon::effects.empty() && thinking, "breaks on the ground");
    check(wave == "eochaid_wave_ground" && wave_owner && !std::strcmp(method<const char*(*)()>(wave_owner, 9)(), "CNPC_Eochaid") && near_to(dragon::moved_to.z, 50), "and the wave is of the Eochaid");
    engine_methods[20] = before[0], engine_methods[52] = before[1], engine_methods[53] = before[2];
}
