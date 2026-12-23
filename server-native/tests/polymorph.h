// The transformation into a character of the story: the status effect played on the host with a small sheet, in a battle.
// Part of entities.cpp, before the tests that replace the KeyValues of the DLL; its own stand-ins are taken away at the end.
#pragma once
#include <map>
#include <string>
#include "../../client-native/include/polymorph.h"

namespace transformed {
static std::map<std::string, int> did;
static std::string skills, slots, items, csf;
static int question[32], state_now, health_max;

template <int Which> static int __fastcall game_answer(void*, void*) { return question[Which]; }
static int __fastcall game_state(void*, void*) { return state_now; }

// The file, in the KeyValues of the DLL.
static void* child(void* keys, const char* name) { return at<void*(__fastcall*)(void*, void*, const char*, int)>(0x408b53c0)(keys, nullptr, name, 1); }
static void value(void* keys, const char* name, const char* text) { at<void(__fastcall*)(void*, void*, const char*, const char*)>(0x408b5930)(keys, nullptr, name, text); }
static bool __fastcall load(void* root, void*, void*, const char* path, const char*, int) {
    if (std::strcmp(path, "scripts/change_csf_info.txt")) return false;
    void* base = child(root, "one_base");
    value(base, "health", "1300"), value(base, "stamina", "120"), value(base, "DEF", "500"), value(base, "csfClass", "evy");
    void* lady = child(root, "npc_lady");
    value(lady, "base", "one_base"), value(lady, "csfName", "csf/lady.csf"), value(lady, "csfClass", "fiona"), value(lady, "health", "9000");
    value(lady, "ATK", "26000"), value(lady, "ATKSpeed", "80"), value(lady, "SubWeaponType", "SHIELD"), value(lady, "playerLevel", "90");
    void* own = child(lady, "skill");
    value(own, "skill_a", "10"), value(own, "skill_b", "6");
    void* quick = child(lady, "quickSlot");
    value(quick, "skill_b", "2"), value(quick, "potion", "3,20"), value(quick, "unknown", "4,1");
    return true;
}

static int __cdecl id_of(const char* name) { return !std::strcmp(name, "skill_b") ? 77 : !std::strcmp(name, "potion") ? 500 : -1; }
static void __fastcall skill(void*, void*, const char* name, int rank) { skills += std::string(name) + "=" + std::to_string(rank) + ";"; }
static void __fastcall slot(void*, void*, int where, int what) { if (what != -1) slots += std::to_string(where) + "=" + std::to_string(what) + ";"; }
static void __fastcall item(void*, void*, int where, int what, int many, int) { items += std::to_string(where) + "=" + std::to_string(what) + "x" + std::to_string(many) + ";"; }
static bool __cdecl dress(void*, const char* path, int, int, int, int, int, int) { return csf = path, true; }
static void __fastcall scrambled(void* at_, void*, int amount) { if (at_ == static_cast<char*>(the_player) + 0x88) health_max = amount; }
static const char* __fastcall sheet_name(void*, void*, const char* name, const char* other) { return !std::strcmp(name, "typeName") ? "npc_lady" : other; }
static void __fastcall costume_class(void*, void*, int look) { did["class"] = look; }
static void* __cdecl local() { return the_player; }
static void* __fastcall the_effect_player(void*, void*, int) { return the_player; }
static void __fastcall none_1(void*, void*, int) {}
static void __fastcall none_2(void*, void*, int, int) {}
static void* __fastcall none_0(void*, void*) { return nullptr; }
template <int What> static void __fastcall note(void*, void*, int amount) { did[std::to_string(What)] = amount; }
static void* made_as;
static char kind[80];
static void* __cdecl new_player(const char* name, void*) { return strncpy_s(kind, name, _TRUNCATE), made_as = the_player; }
static int __fastcall first_edict(void*, void*, void*) { return 1; }

static int mode_seen, look_chosen;
static int __fastcall mode_one(void*, void*) { return 1; }
static void __fastcall mode_set(void*, void*, int mode) { mode_seen = mode; }
static int __fastcall choose(void* player, void*, int look) { return look_chosen = *reinterpret_cast<int*>(static_cast<char*>(player) + 0x1400) == -1 ? look : -2; }
struct Standins {
    std::map<unsigned, std::string> before;
    void operator()(unsigned address, void* function) {
        before.emplace(address, std::string(at<char*>(address), 5));
        answer(address, function);
    }
    ~Standins() {
        for (const auto& [address, bytes] : before) std::memcpy(at<char*>(address), bytes.data(), 5);
    }
};
}  // namespace transformed

static void polymorph_effect() {
    using namespace transformed;
    Standins stand;
    int where = 0, many = 0;
    check(polymorph::slot_and_count("3,20", &where, &many) && where == 3 && many == 20 && !polymorph::slot_and_count("3", &where, &many) && !polymorph::slot_and_count("a,1", &where, &many), "slot and count");

    void*(__cdecl* make)() = nullptr;
    auto* nodes = *at<unsigned char**>(0x40e1a834);
    for (int i = 0; nodes && i < *at<int*>(0x40e1a838); ++i) {
        const char* name = *reinterpret_cast<const char**>(nodes + i * 0x1c + 8);
        if (name && !std::strcmp(name, "polymorph_csf")) make = *reinterpret_cast<void*(__cdecl**)()>(nodes + i * 0x1c + 0x18);
    }
    check(make != nullptr, "effect polymorph_csf");
    if (!make) return;

    static void* game_methods[32];
    for (auto& m : game_methods) m = reinterpret_cast<void*>(none_0);
    game_methods[2] = reinterpret_cast<void*>(transformed::game_state), game_methods[10] = reinterpret_cast<void*>(game_answer<10>), game_methods[13] = reinterpret_cast<void*>(game_answer<13>);
    game_methods[14] = reinterpret_cast<void*>(game_answer<14>), game_methods[20] = reinterpret_cast<void*>(game_answer<20>);
    static void* game_object[] = {game_methods};
    *at<void**>(0x40f5a0dc) = game_object;

    auto* player = static_cast<unsigned char*>(the_player);
    static unsigned char skill_book[0x100], target[0x80], key_bytes[2][8];
    *reinterpret_cast<void**>(player + 0x2ee0) = skill_book;
    *reinterpret_cast<void**>(player + 0x90) = key_bytes[0], *reinterpret_cast<void**>(player + 0x94) = key_bytes[1];
    *reinterpret_cast<int*>(player + 0x1400) = 4;
    *reinterpret_cast<int*>(player + 0x2eb8) = 1;
    ours(player, 138, reinterpret_cast<void*>(none_1)), ours(player, 140, reinterpret_cast<void*>(none_1)), ours(player, 402, reinterpret_cast<void*>(note<402>));
    ours(player, 448, reinterpret_cast<void*>(note<448>)), ours(player, 290, reinterpret_cast<void*>(none_0)), ours(player, 584, reinterpret_cast<void*>(none_0));

    stand(0x402f9c30, reinterpret_cast<void*>(local)), stand(0x404f5930, reinterpret_cast<void*>(the_effect_player)), stand(0x404f5c50, reinterpret_cast<void*>(sheet_name));
    stand(0x408b4a10, reinterpret_cast<void*>(load)), stand(0x4081bae0, reinterpret_cast<void*>(costume_class)), stand(0x4056a140, reinterpret_cast<void*>(dress));
    stand(0x40819360, reinterpret_cast<void*>(none_2)), stand(0x4040e8e0, reinterpret_cast<void*>(none_1)), stand(0x405465d0, reinterpret_cast<void*>(none_0));
    stand(0x4081e130, reinterpret_cast<void*>(none_0)), stand(0x4002aa90, reinterpret_cast<void*>(scrambled)), stand(0x400f2b00, reinterpret_cast<void*>(note<9>));
    stand(0x407c4510, reinterpret_cast<void*>(note<1>)), stand(0x407c46d0, reinterpret_cast<void*>(none_0)), stand(0x407c51d0, reinterpret_cast<void*>(skill));
    stand(0x405380a0, reinterpret_cast<void*>(none_0)), stand(0x40540910, reinterpret_cast<void*>(none_1)), stand(0x407de430, reinterpret_cast<void*>(none_1));
    stand(0x407ded60, reinterpret_cast<void*>(slot)), stand(0x407deee0, reinterpret_cast<void*>(none_0)), stand(0x405270a0, reinterpret_cast<void*>(id_of));
    stand(0x405473f0, reinterpret_cast<void*>(none_0)), stand(0x4055a190, reinterpret_cast<void*>(choose));
    stand(0x40532660, reinterpret_cast<void*>(item)), stand(0x405301b0, reinterpret_cast<void*>(new_player)), stand(0x405395d0, reinterpret_cast<void*>(none_1));

    auto class_now = [&] { return at<int(__fastcall*)(void*, void*)>(0x40539060)(player, nullptr); };
    auto stat = [&](int which) { return at<int(__fastcall*)(void*, void*, int)>(0x40532920)(player, nullptr, which); };
    auto* effect = static_cast<unsigned char*>(make());
    *reinterpret_cast<void**>(effect + 4) = target;
    auto play = [&](int which) { target[0x6c] = 0, method<void(__fastcall*)(void*, void*)>(effect, which)(effect, nullptr); };

    check(class_now() == 4 && value_sent("m_polymorphSheet") == 0, "himself before");
    question[20] = 1, play(1), check(target[0x6c] && class_now() == 4, "not while leaving");
    question[20] = 0, question[10] = 1, state_now = 0x17, play(1);
    check(!target[0x6c] && class_now() == 1 && did["class"] == 1 && did["1"] == 1 && csf == "csf/lady.csf", "class and look of the sheet");
    check(health_max == 9000 && *reinterpret_cast<int*>(player + 0x80) == 9000 && *reinterpret_cast<int*>(player + 0x84) == 9000 && did["402"] == 120 && did["9"] == 120, "health of the sheet, stamina of its base");
    check(stat(0) == 26000 && stat(2) == 500 && stat(14) == 80 && stat(16) == 0 && stat(8) == 9000, "numbers of the sheet");
    check(skills == "skill_a=10;skill_b=6;", "skills of the sheet");
    check(slots == "2=77;" && items == "2=77x1;3=500x20;", "quick slots of the sheet");
    check(value_sent("m_polymorphSheet") == 2, "number of the sheet on the network");
    skills.clear(), play(1), check(skills.empty(), "the same sheet is not put on twice");
    play(3), check(class_now() == 1, "stays until the battle is over");

    // The next map: the host is made with the class of the sheet, the others with their own.
    void* const count_edicts = engine_methods[20];
    engine_methods[20] = reinterpret_cast<void*>(first_edict);
    at<void(__cdecl*)(void*, const char*)>(0x403712c0)(player, "host");
    check(made_as == the_player && !std::strcmp(kind, "player_fiona"), "born with the class of the sheet");
    void** const own_methods = *reinterpret_cast<void***>(player);
    static void* chosen_methods[512];
    chosen_methods[489] = reinterpret_cast<void*>(mode_one), chosen_methods[486] = reinterpret_cast<void*>(mode_set);
    *reinterpret_cast<void***>(player) = chosen_methods;
    const int own_class = *reinterpret_cast<int*>(player + 0x1400);
    at<void(__fastcall*)(void*, void*)>(0x4055a270)(player, nullptr);
    check(look_chosen == 1 && mode_seen == 1, "class chosen from the sheet");
    *reinterpret_cast<int*>(player + 0x1400) = own_class, *reinterpret_cast<void***>(player) = own_methods;
    engine_methods[20] = count_edicts;
    question[13] = 1, check(class_now() == 4, "himself in a replay");
    *at<void**>(0x40f5a0dc) = nullptr;
    method<void*(__fastcall*)(void*, void*, int)>(effect, 0)(effect, nullptr, 1);
}
