// The local player with the sheet of a character on: the number of the network, a small file, and what the windows of the
// client ask. Part of classes.cpp, last of all: it leaves its stand-ins in the DLL.
#pragma once
#include "../include/polymorph.h"

namespace transformed {
struct Keys {  // The KeyValues of the DLL
    static void* child(void* keys, const char* name) { return reinterpret_cast<void*(__fastcall*)(void*, void*, const char*, int)>(image + 0x916d40)(keys, nullptr, name, 1); }
    static void set(void* keys, const char* name, const char* text) { reinterpret_cast<void(__fastcall*)(void*, void*, const char*, const char*)>(image + 0x9172b0)(keys, nullptr, name, text); }
};
struct String { const char* text; int room, growth, length; };
struct Map { void* less; unsigned char* nodes; int room, growth; unsigned short root, count, free, last; };

static void* player;
static bool town = true, outdoors = true, talking, leaving;
static std::vector<std::string> heard;
static std::string slots_seen, names_seen;
static void* objects[8];
static void** object = objects;

static bool __fastcall load(void* root, void*, void*, const char*, const char*, int) {
    void* first = Keys::child(root, "somebody");
    Keys::set(first, "csfClass", "evy");
    void* lady = Keys::child(root, "npc_lady");
    for (auto [name, text] : std::initializer_list<std::pair<const char*, const char*>>{{"csfClass", "fiona"}, {"playerName", "LADY"}, {"guildName", "GUILD"}, {"playerLevel", "90"}, {"ATK", "26000"}, {"health", "9000"}}) Keys::set(lady, name, text);
    void* own = Keys::child(lady, "skill");
    Keys::set(own, "skill_a", "10"), Keys::set(own, "skill_b", "6"), Keys::set(own, "skill_c", "1");
    void* quick = Keys::child(lady, "quickSlot");
    Keys::set(quick, "skill_b", "2"), Keys::set(quick, "potion", "3,20");
    return true;
}
static void* __cdecl me() { return player; }
static void __fastcall note_class(void* who, void*) { heard.push_back("class " + std::to_string(reinterpret_cast<int(__fastcall*)(void*, void*)>(image + 0x6f1b70)(who, nullptr))); }
static void __fastcall ranks(void*, void*, Map* map, bool) {
    std::string all;
    auto first = reinterpret_cast<unsigned short(__fastcall*)(void*, void*)>(image + 0x14eeb0);
    auto next = reinterpret_cast<unsigned short(__fastcall*)(void*, void*, int)>(image + 0x14ef80);
    int many = 0;
    for (unsigned short i = first(map, nullptr); i < map->room && many < 9; i = next(map, nullptr, i), ++many)
        all += std::string(*reinterpret_cast<const char**>(map->nodes + i * 16 + 8)) + "=" + std::to_string(*reinterpret_cast<int*>(map->nodes + i * 16 + 12)) + ";";
    heard.push_back(all);
}
static void __fastcall take_action(void*, void*, const char* name, void*) { heard.push_back(name); }

// State of the game; the quick slots of the town start by asking it, and what they would find is read there.
static bool __fastcall is_town(void*, void*) { return town; }
static bool __fastcall is_outdoors(void*, void*) { return outdoors; }
static bool __fastcall is_leaving(void*, void*) { return leaving; }
static bool __fastcall no(void*, void*) { return false; }
static bool __fastcall in_battle(void*, void*) {
    static unsigned char possession[0x100];
    auto* map = reinterpret_cast<unsigned char*(__fastcall*)(void*, void*)>(image + 0x232d60)(possession, nullptr);
    slots_seen.clear();
    if (map == possession + 0x4c) return slots_seen = "own", true;
    auto first = reinterpret_cast<unsigned short(__fastcall*)(void*, void*)>(image + 0x237060);
    auto next = reinterpret_cast<unsigned short(__fastcall*)(void*, void*, int)>(image + 0x237140);
    auto* nodes = reinterpret_cast<Map*>(map)->nodes;
    int many = 0;
    for (unsigned short i = first(map, nullptr); i != 0xffff && many < 99; i = next(map, nullptr, i), ++many) {
        auto* name = reinterpret_cast<String*>(nodes + i * 0x1c + 12);
        if (!*name->text) continue;
        const int number = *reinterpret_cast<int*>(nodes + i * 0x1c + 8);
        const int rank = reinterpret_cast<int(__fastcall*)(void*, void*, const void*)>(image + 0x35e330)(nullptr, nullptr, name);
        const int count = reinterpret_cast<int(__fastcall*)(void*, void*, const void*)>(image + 0x23d620)(nullptr, nullptr, name);
        slots_seen += std::to_string(number) + "=" + name->text + ":" + std::to_string(rank) + ":" + std::to_string(count) + ";";
    }
    slots_seen += std::to_string(many);
    return true;
}
static void* __cdecl make_state(const char*, int*) {
    static void* questions[32];
    static void** state = questions;
    for (auto& q : questions) q = reinterpret_cast<void*>(no);
    questions[14] = reinterpret_cast<void*>(is_town), questions[8] = reinterpret_cast<void*>(is_outdoors), questions[10] = reinterpret_cast<void*>(in_battle), questions[20] = reinterpret_cast<void*>(is_leaving);
    return &state;
}
static void* __cdecl maker(const char*) { return reinterpret_cast<void*>(make_state); }

static const wchar_t* __fastcall find_text(void*, void*, const char* name) { return !std::strcmp(name, "LADY") ? L"Ceara" : !std::strcmp(name, "GUILD") ? L"Blades" : nullptr; }
static int __fastcall narrow(void*, void*, const wchar_t* text, char* to, int size) { return std::snprintf(to, size, "%ls", text); }
static void* __cdecl texts() {
    static void* methods[8] = {nullptr, nullptr, nullptr, reinterpret_cast<void*>(find_text), nullptr, reinterpret_cast<void*>(narrow)};
    static void** self = methods;
    return &self;
}
static void __fastcall character_window(void*, void*) { heard.push_back("window"); }
static void* __cdecl flash() {
    static void* methods[2] = {nullptr, reinterpret_cast<void*>(character_window)};
    static void** self = methods;
    return &self;
}
static bool __fastcall is_open(void*, void*, const char*) { return talking; }
static void __fastcall message(void*, void*, const char*, const char* text, int, int, int) { heard.push_back(text); }
static void __fastcall call(void*, void*, const char* name, int, int, int) { heard.push_back(name); }
static void __fastcall show(void*, void*, const char* name, int on) { heard.push_back(std::string(name) + (on ? " on" : " off")); }
static void* __cdecl own_windows() {
    static void* methods[16];
    static void** self = methods;
    methods[9] = reinterpret_cast<void*>(is_open), methods[15] = reinterpret_cast<void*>(message), methods[4] = reinterpret_cast<void*>(call), methods[8] = reinterpret_cast<void*>(show);
    return &self;
}
static const void* __fastcall named_item(const void* item, void*) { return item; }

static void __cdecl character_info(const char*, const int* look, const char* const* name, const int* level, const int*, const char* title, const char* guild, ...) {
    heard.push_back(std::to_string(*look) + " " + *name + " " + std::to_string(*level) + " [" + title + "] " + guild);
}
static void __fastcall value(void*, void*, int, void*) {}
static bool __fastcall has_feature(void*, void*, const char* name) { return std::strcmp(name, "NotDuringPolymorph") != 0; }
static void __cdecl button(const char*, const char**, const char** command, const char**) { heard.push_back(*command); }
static void __cdecl arrange(const char*, void*, const char*, int, int) {}

// What the client knows of the character: asked with the names of the sheet on.
static void* __fastcall self(void* it, void*) { return it; }
static void* __fastcall no_ranks(void*, void*, int) { return nullptr; }
static void* __fastcall numbers(void* it, void*) {
    auto text = [](unsigned at) { return reinterpret_cast<const char*(__fastcall*)(const void*, void*)>(image + at)(player, nullptr); };
    names_seen = std::string(text(0x635b0)) + "/" + text(0x6f4330) + "/" + std::to_string(reinterpret_cast<int(__fastcall*)(const void*, void*)>(image + 0xfc90)(player, nullptr));
    return it;
}
}  // namespace transformed

static int polymorph_player(unsigned char* dll) {
    using namespace transformed;
    int wrong = 0;
    auto check = [&](bool right, const char* what) { if (!right) ++wrong, std::printf("polymorph: %s\n", what); };
    auto took = [&] { std::string all; for (auto& one : heard) all += one + "|"; return heard.clear(), all; };

    auto* bytes = static_cast<unsigned char*>(std::calloc(1, 0x8000));
    player = bytes;
    static void* no_methods[512];
    *reinterpret_cast<void**>(bytes) = no_methods;
    static unsigned char skill_book[0x40], actions[0x200];
    *reinterpret_cast<void**>(bytes + 0x4380) = skill_book, *reinterpret_cast<void**>(bytes + 0x437c) = actions;
    *reinterpret_cast<int*>(bytes + 0x18ec) = 4;
    std::strcpy(reinterpret_cast<char*>(bytes + 0x1770), "Own"), std::strcpy(reinterpret_cast<char*>(bytes + 0x39c8), "Guild"), *reinterpret_cast<int*>(bytes + 0x1170) = 105;
    answer(0x38063690, reinterpret_cast<void*>(me)), answer(0x38916390, reinterpret_cast<void*>(load)), answer(0x38919210, reinterpret_cast<void*>(maker));
    answer(0x388895d0, reinterpret_cast<void*>(note_class)), answer(0x38889ac0, reinterpret_cast<void*>(nothing)), answer(0x3885acd0, reinterpret_cast<void*>(ranks));
    answer(0x387ea050, reinterpret_cast<void*>(take_action)), answer(0x389a00e0, reinterpret_cast<void*>(texts)), answer(0x385cc6a0, reinterpret_cast<void*>(flash));
    answer(0x385f7ef0, reinterpret_cast<void*>(own_windows)), answer(0x38232df0, reinterpret_cast<void*>(named_item)), answer(0x385e9670, reinterpret_cast<void*>(character_info));
    answer(0x3803fae0, reinterpret_cast<void*>(value)), answer(0x38042df0, reinterpret_cast<void*>(nothing)), answer(0x383d97d0, reinterpret_cast<void*>(button)), answer(0x383d9580, reinterpret_cast<void*>(arrange));
    *reinterpret_cast<void**>(dll + 0xe69300) = make_state(nullptr, nullptr);
    static void* features[8];
    static void** feature = features;
    features[6] = reinterpret_cast<void*>(has_feature), *reinterpret_cast<void**>(dll + 0xcd2f90) = &feature;

    // The number arrives as the engine hands it over.
    const auto* table = reinterpret_cast<const Table*>(dll + 0xe7ec5c);
    void(__cdecl * receive)(const void*, void*, void*) = nullptr;
    for (int i = 0; i < table->count; ++i)
        if (const auto* prop = table->props + i * 0x3c; !std::strcmp(*reinterpret_cast<const char* const*>(prop), "m_polymorphSheet")) receive = *reinterpret_cast<decltype(receive) const*>(prop + 0x20);
    check(receive != nullptr, "network field");
    if (!receive) return wrong;
    auto send = [&](int number) {
        struct { const void* prop; int value; int more[4]; } data = {nullptr, number, {}};
        receive(&data, player, nullptr);
        // The rest of what changes with the look needs a whole player: only our part is called.
        reinterpret_cast<void(__fastcall*)(void*, void*, int)>(dll + 0x7033b0)(player, nullptr, 1);
    };
    no_methods[0x210 / 4] = reinterpret_cast<void*>(yes);  // Out of sight, so the look is left alone

    auto look = [&] { return reinterpret_cast<int(__fastcall*)(void*, void*)>(dll + 0x6f1b70)(player, nullptr); };
    auto number = [&](int which) { return reinterpret_cast<int(__fastcall*)(void*, void*, int)>(dll + 0x6f3e60)(player, nullptr, which); };
    auto quick = [&] { slots_seen.clear(), reinterpret_cast<void(__fastcall*)(void*, void*)>(dll + 0x5d9860)(nullptr, nullptr); return slots_seen; };
    auto window = [&] {
        static const int own[4] = {4, 4, 4, 4};
        const char* name = "Own";
        reinterpret_cast<void(__cdecl*)(const char*, const int*, const char**, const int*, const int*, const char*, const char*, const char*, const void*, const void*, const void*, const void*, const void*, const void*, const void*, const void*, const int*, void*)>(dll + 0x5ea3b0)("x", own, &name, own, own, "Title", "Guild", "", own, own, own, own, own, own, own, own, own, nullptr);
        return took();
    };
    check(look() == 4 && quick() == "own" && window() == "4 Own 4 [Title] Guild|", "himself before");
    send(2);
    check(took() == "class 1|skill_a=10;skill_b=6;skill_c=1;|TownIdle|window|", "sheet of the number that came");
    check(look() == 1 && number(0) == 26000 && number(8) == 9000 && number(2) == 0, "class and numbers");
    send(2), check(took().empty(), "the same number changes nothing");
    check(quick() == "102=skill_b:6:0;103=potion:0:20;65", "quick slots of the town");
    check(window() == "1 Ceara 90 [] Blades|", "window of the character");
    leaving = true, check(look() == 4 && quick() == "own", "himself while leaving"), leaving = false;

    // Names over the heads, asked while the function that draws them runs: no world, so it ends at once.
    static void* self_methods[32] = {nullptr, reinterpret_cast<void*>(self)};
    self_methods[18] = reinterpret_cast<void*>(no_ranks);
    static void* number_methods[2] = {nullptr, reinterpret_cast<void*>(numbers)};
    static struct { void** methods = number_methods; unsigned char rest[0x100] = {}; } his_numbers;
    static struct { void** methods = self_methods; unsigned char rest[0x100] = {}; } character, known;
    *reinterpret_cast<void**>(reinterpret_cast<unsigned char*>(&character) + 0x30) = &his_numbers;
    *reinterpret_cast<void**>(reinterpret_cast<unsigned char*>(&known) + 0x18) = &character;
    *reinterpret_cast<void**>(dll + 0xcd2f80) = &known, *reinterpret_cast<void**>(dll + 0xcce470) = nullptr;
    reinterpret_cast<void(__fastcall*)(void*, void*, void*)>(dll + 0x60abd0)(nullptr, nullptr, player);
    check(names_seen == "Ceara/Blades/90", "names of the sheet");
    numbers(nullptr, nullptr), check(names_seen == "Own/Guild/105", "his own name everywhere else");

    void* root = reinterpret_cast<void*(__fastcall*)(void*, void*, const char*)>(dll + 0x916310)(std::calloc(1, 0x40), nullptr, "PageMenu");
    void* page = Keys::child(root, "store");
    Keys::set(Keys::child(page, "Trade"), "command", "trade"), Keys::set(Keys::child(page, "ExitStore"), "command", "exit");
    auto menu = [&] { reinterpret_cast<void(__fastcall*)(void*, void*, const char*)>(dll + 0x3d98a0)(&root, nullptr, "store"); return took(); };
    check(menu() == "BaseUI.clearPageMenuButtons|exit|PageMenuPanel on|", "only the way out of a page");

    String item = {"polymorph_lady", 15, -1, 15};
    auto use = [&] { reinterpret_cast<void(__fastcall*)(void*, void*, void*)>(dll + 0x34df40)(nullptr, nullptr, &item); return took(); };
    talking = true, check(use() == "GameUI_Heroes_Cannot_Use_Polymorph_Item_NpcTalk|", "not while talking");
    outdoors = false, check(use() == "GameUI_Heroes_Must_Use_Polymorph_Item_Outdoor|", "not in a building");
    town = false, check(use() == "GameUI_Heroes_UseItemDialog_CannotUse_In_Ship|", "not outside the town");

    static unsigned char setting[0x40];
    *reinterpret_cast<void**>(setting + 0x18) = setting, *reinterpret_cast<void**>(dll + 0xe80a0c) = setting;
    *reinterpret_cast<void**>(bytes + 0x4380) = nullptr;  // His own skills come from the whole client
    town = true;
    int before = *reinterpret_cast<int*>(bytes + 0x18ec);
    send(0);
    check(took().rfind("class 4|", 0) == 0 && look() == 4 && before == 4, "himself again");
    check(menu() == "BaseUI.clearPageMenuButtons|trade|exit|PageMenuPanel on|", "the whole page again");
    return wrong;
}
