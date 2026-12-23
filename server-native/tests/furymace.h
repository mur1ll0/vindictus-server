// The ogre that takes the blows in (furymace.cpp) in the patched DLL. Part of entities.cpp, after the Abomination.
#pragma once

namespace fury {
static float blast_radius, blast_share, blow;
static bool blast_flags;
static std::string blast_attack;
static void* __cdecl around(int*, unsigned char* damage, const Vec*, float radius, void*, unsigned char* rules, void*, unsigned mask) {
    blast_radius = radius, blast_flags = mask == 0x80002080 && rules[2] && rules[3] && !rules[0] && !rules[4] && rules[10] && rules[0x29] && damage[0x81];
    float hit[32] = {};
    hit[12] = 50;
    at<void(__fastcall*)(void*, void*, void*, void*, void*)>(0x40115020)(the_player, nullptr, hit, nullptr, nullptr);
    return blast_share = hit[12] - 50, nullptr;
}
static void __fastcall attack_name(void*, void*, const char* name) { if (name) blast_attack = name; }
static bool __fastcall not_now(void*, void*, void*) { return false; }
static bool __fastcall touched(void*, void*, int) { return false; }
static float paid;
static void* __fastcall make_damage(float* damage, void*, void*, void*, float amount, int) { return damage[12] = amount, damage; }
static void __fastcall take(void*, void*, float* damage) { paid = damage[12]; }
static void __fastcall about_to_take(void*, void*, float* damage) { blow = damage[12]; }
static int titles;
static void __cdecl title(void*, const char* name) { titles += !std::strcmp(name, "furymace_stop_charge"); }
}  // namespace fury

static void furymace() {
    using namespace fury;
    answer(0x403dc340, reinterpret_cast<void*>(as_it_is));
    unsigned char* ogre = create("npc_ogre");
    if (!ogre) return;
    static void* methods[npc::SLOTS];  // The table of the DLL can not be written.
    std::memcpy(methods, *reinterpret_cast<void**>(ogre), sizeof(methods));
    *reinterpret_cast<void**>(ogre) = methods;
    auto id_of = [](unsigned finder, const char* name) { return at<int(__cdecl*)(const char*)>(finder)(name); };
    auto event = [&](const char* name, const char* options) {
        const struct { int id; const char* options; } said = {id_of(0x401683e0, name), options};
        method<void(__fastcall*)(void*, void*, const void*)>(ogre, npc::ANIM_EVENT)(ogre, nullptr, &said);
    };
    auto choose = [&] { return method<int(__fastcall*)(void*, void*)>(ogre, npc::SELECT_SCHEDULE)(ogre, nullptr); };
    auto start = [&](int task) { method<void(__fastcall*)(void*, void*, const int*)>(ogre, npc::START_TASK)(ogre, nullptr, &task); };
    auto run = [&](int task) { method<void(__fastcall*)(void*, void*, const int*)>(ogre, npc::RUN_TASK)(ogre, nullptr, &task); };
    auto hit = [&](float amount) {
        float damage[32] = {};
        damage[12] = amount;
        method<void(__fastcall*)(void*, void*, void*)>(ogre, 69)(ogre, nullptr, damage);
        return damage[12];
    };
    const int ABSORB = npc::FIRST_SCHEDULE, DURING = npc::FIRST_TASK, END = DURING + 1;
    check(at<int(__fastcall*)(void*, void*, int)>(0x400886d0)(at<unsigned char*>(0x40e11178) + 4, nullptr, ABSORB) != -1, "schedule of the ogre");

    answer(0x403b2b80, reinterpret_cast<void*>(about_to_take)), answer(0x40767820, reinterpret_cast<void*>(around)), answer(0x402c98b0, reinterpret_cast<void*>(attack_name));
    answer(0x402cac40, reinterpret_cast<void*>(make_damage)), answer(0x4010ff30, reinterpret_cast<void*>(fury::take)), answer(0x4035faa0, reinterpret_cast<void*>(title));
    answer(0x403cc780, reinterpret_cast<void*>(nothing_4)), answer(0x4003d580, reinterpret_cast<void*>(nothing)), answer(0x40537ed0, reinterpret_cast<void*>(nothing));
    ours(the_player, 63, reinterpret_cast<void*>(not_now)), ours(the_player, 387, reinterpret_cast<void*>(touched));
    ours(ogre, 18, reinterpret_cast<void*>(position_of)), ours(ogre, npc::TASK_COMPLETE, reinterpret_cast<void*>(task_done)), ours(ogre, 140, reinterpret_cast<void*>(nothing_4));
    ours(ogre, npc::IS_ACTIVITY_FINISHED, reinterpret_cast<void*>(finished)), ours(ogre, npc::AUTO_MOVEMENT, reinterpret_cast<void*>(nothing_8));
    place(ogre, 22, {});
    unsigned life = 0, most = 100000 ^ 0x5a5a5a5a;
    unsigned char life_key = 0x5a, most_key = 0x5a;
    *reinterpret_cast<unsigned**>(ogre + npc::HEALTH) = &life, *reinterpret_cast<unsigned char**>(ogre + npc::HEALTH + 4) = &life_key;
    *reinterpret_cast<unsigned**>(ogre + npc::MAX_HEALTH) = &most, *reinterpret_cast<unsigned char**>(ogre + npc::MAX_HEALTH + 4) = &most_key;
    at<void*(__fastcall*)(void*, void*, int)>(0x4002aa90)(ogre + npc::HEALTH, nullptr, 50000);
    auto alive = [&] { return static_cast<int>(life ^ life_key * 0x01010101u); };
    float& now = *reinterpret_cast<float*>(globals + 0x0c);
    now = 200;

    check(hit(700) == 700 && blow == 700 && choose() == 0x55, "an ordinary ogre");
    event("AE_OGRE_SET_ABSORB_DAMAGE", "0.1 1.0 1.0 10.0");
    check(choose() == ABSORB, "begins to take the blows in");
    start(DURING), check(wanted == id_of(0x40002fb0, "ACT_HEROES_OGRE_ABSORB_DAMAGE_DURING") && was_told("cc_absorb_damage 22 1 10000 0"), "the clients know");
    check(hit(6000) == 0 && blow == 0 && alive() == 56000 && was_told("cc_absorb_damage 22 1 10000 6000"), "the blow becomes life");
    tasks_done = 0, run(DURING), check(!tasks_done, "goes on");
    now = 211, run(DURING), check(tasks_done == 1 && paid == 0 && was_told("cc_absorb_damage 22 0 10000 6000"), "the time ends");
    start(END), check(wanted == id_of(0x40002fb0, "ACT_HEROES_OGRE_ABSORB_DAMAGE_RETURN") && !titles, "gives it back");
    event("AE_OGRE_ABSORB_DAMAGE_EXPLOSION", "0.5 600 ogre2_absorb_end");
    check(blast_flags && blast_radius == 600 && blast_share == 3000 && blast_attack == "ogre2_absorb_end", "the blast");
    run(END), check(tasks_done == 2 && choose() == 0x55, "and is an ordinary ogre again");
    event("AE_OGRE_SET_ABSORB_DAMAGE", "0.1 1.0 0.5 10.0"), start(DURING), hit(60000), run(DURING);
    check(alive() == 100000 && paid == 30000 && tasks_done == 3, "too many blows break it");
    start(END), check(wanted == id_of(0x40002fb0, "ACT_HEROES_OGRE_ABSORB_DAMAGE_FAIL") && titles == 1, "and count for the title");
    run(END), check(hit(10) == 10, "blows hurt again");
}
