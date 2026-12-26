// classes <patched client.dll> <folders with its dependencies, separated by ;> [file for its image at the end]: loads the DLL for real (its global constructors run) and
// checks the list of network classes the engine will compare with the one of the server.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <string>
#include <vector>
#include "anim_events.h"
#include "dump.h"

struct Table { unsigned char* props; int count; void* decoder; const char* name; };
struct Class { void* create; void* create_event; const char* name; Table* table; Class* next; int id; };

static LONG WINAPI report(EXCEPTION_POINTERS* e) {
    HMODULE module = nullptr;  // The address as the generated source writes it, when it is of the client
    GetModuleHandleExA(6, static_cast<const char*>(e->ExceptionRecord->ExceptionAddress), &module);
    std::printf("exception %08lx at %p (%08x)\n", e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress,
                unsigned(static_cast<char*>(e->ExceptionRecord->ExceptionAddress) - reinterpret_cast<char*>(module)) + 0x38000000);
    std::fflush(stdout);
    return EXCEPTION_EXECUTE_HANDLER;
}

// Conditions of the rope hook: numbers of the names and what each one turns off, as server.dll answers.
static int conditions(unsigned char* dll) {
    auto look = [](unsigned char* map, const char* name) {
        struct { const char* name; int id; } entry = {name, 0};
        using Less = bool(__cdecl*)(const void*, const void*);
        const Less less = *reinterpret_cast<Less*>(map);
        for (int i = 0; i < *reinterpret_cast<unsigned short*>(map + 0x12); ++i) {
            const auto* found = *reinterpret_cast<unsigned char**>(map + 4) + i * 16 + 8;
            if (!less(found, &entry) && !less(&entry, found)) return *reinterpret_cast<const int*>(found + 4);
        }
        return -1;
    };
    auto* state = static_cast<unsigned char*>(std::calloc(1, 0x1b00));
    *reinterpret_cast<unsigned short*>(state + 0x1968) = *reinterpret_cast<unsigned short*>(state + 0x196c) = 0xffff;
    reinterpret_cast<void(__fastcall*)(void*, void*)>(dll + 0x89dc10)(state, nullptr);
    const auto* masks = *reinterpret_cast<unsigned (**)[3]>(state + 0x1944);
    auto off = [&](int on, int other) { return masks[on][other >> 5] >> (other & 31) & 1; };
    int wrong = *reinterpret_cast<int*>(state + 0x1950) != 0x4a;
    wrong += look(state + 0x1958, "COND_LINKROPE_ACTIVATED") != 0x48 || look(state + 0x1958, "COND_LINKROPE_DIRECT_ACTIVATED") != 0x49;
    for (int on : {0x1c, 0x23, 0x48, 0x49})
        for (int other : {0x05, 0x1c, 0x22, 0x23, 0x48, 0x49}) wrong += off(on, other) != unsigned(other != 0x05 && other != on);
    auto* names = dll + 0xfab1d8;
    if (!*reinterpret_cast<unsigned short*>(names + 0x12)) reinterpret_cast<int(__cdecl*)()>(dll + 0x7f33c0)();
    wrong += look(names, "As_Cond_Subweapon_Use_Continue") != 0x80 || look(names, "AS_Cond_Subweapon_Use_Cancel") != 0x81 || look(names, "As_Cond_Rope_Fire") != 0x82;
    wrong += look(names, "As_Cond_Only_Kick") != 0x83 || look(names, "As_Cond_Do_Not_Adjust_Move_Angle_To_Cam") != 0x84;
    // Past the 128 of the set (the Delia and the Miri have 121 to 127): kept beside it, and the set stays as it was.
    static unsigned manager[0x180 / 4];
    unsigned* set = manager + 0x140 / 4;
    using Change = void(__fastcall*)(void*, void*, int);
    using Test = bool(__fastcall*)(void*, void*, int);
    using Clear = void(__fastcall*)(void*, void*);
    const auto raise = reinterpret_cast<Change>(dll + 0x7de550), lower = reinterpret_cast<Change>(dll + 0x7de5b0);
    const auto has = reinterpret_cast<Test>(dll + 0x7de580), has_in = reinterpret_cast<Test>(dll + 0x7de420);
    const auto raise_in = reinterpret_cast<Change>(dll + 0x7de3f0), lower_in = reinterpret_cast<Change>(dll + 0x7de440);
    for (int id : {0x78, 0x84, 0x80, -1, 0xc0}) raise(manager, nullptr, id);
    wrong += set[0] || set[1] || set[2] || set[3] != 1u << 24 || set[4] || set[-1];
    wrong += !has(manager, nullptr, 0x78) || !has(manager, nullptr, 0x84) || !has(manager, nullptr, 0x80) || has(manager, nullptr, 0x83);
    wrong += has(manager, nullptr, 0x77) || has(manager, nullptr, 0xc0) || !has_in(set, nullptr, 0x84) || has_in(set + 4, nullptr, 0x84);
    lower(manager, nullptr, 0x84), lower_in(set, nullptr, 0x78), raise_in(set, nullptr, 0x83), raise_in(set, nullptr, 5);
    wrong += has(manager, nullptr, 0x84) || has(manager, nullptr, 0x78) || !has(manager, nullptr, 0x80) || !has(manager, nullptr, 0x83) || set[0] != 1u << 5 || set[3];
    reinterpret_cast<Clear>(dll + 0x7de5e0)(manager, nullptr);
    wrong += has(manager, nullptr, 0x80) || has(manager, nullptr, 0x83) || set[0];
    raise(manager, nullptr, 0x82), reinterpret_cast<Clear>(dll + 0x7de470)(set, nullptr);
    wrong += has(manager, nullptr, 0x82);
    if (wrong) std::printf("conditions of the rope: %d wrong\n", wrong);
    return wrong;
}

// The rope hook in the hands of a player: the functions of the client it asks are answered here.
static unsigned char* image;
static void* rope_player;
static unsigned char* rope_weapon;
static std::vector<std::string> said;
static std::vector<int> raised, conditions_on;
static int ammunition = 1, marked = -2;
static float looked;
static std::vector<std::string> arguments;
static float eyes[3] = {0, 135, 0};

static void answer(unsigned address, void* with) {
    unsigned char* at = image + (address - 0x38000000);
    DWORD old;
    VirtualProtect(at, 5, PAGE_EXECUTE_READWRITE, &old);
    at[0] = 0xe9;
    *reinterpret_cast<int*>(at + 1) = int(static_cast<unsigned char*>(with) - at - 5);
}
template <typename F> static F method(void* object, int slot) { return reinterpret_cast<F>((*static_cast<void***>(object))[slot]); }
static void* __fastcall the_player(void*, void*) { return rope_player; }
static void* __cdecl local_player() { return rope_player; }
static bool __fastcall yes(void*, void*) { return true; }
static float* __fastcall angles(void*, void*) { return eyes; }
static void __fastcall raise(void* player, void*, int condition) {  // Takes the place of 38886da0 for good: it still does what that did
    raised.push_back(condition);
    if (void* manager = *reinterpret_cast<void**>(static_cast<char*>(player) + 0x437c)) reinterpret_cast<void(__fastcall*)(void*, void*, int)>(image + 0x7de550)(manager, nullptr, condition);
}
static int __fastcall sequence(void*, void*, const char* name) { return std::strcmp(name, "chain_move_begin_b") ? 5 : 71; }
static void __fastcall nothing(void*, void*) {}
static void __fastcall nothing_1(void*, void*, int) {}
static void __fastcall look(void*, void*, float yaw) { looked = yaw; }
static bool __fastcall set_condition(void*, void*, int condition, int) { conditions_on.push_back(condition); return true; }
static void __fastcall clear_condition(void*, void*, int condition) { std::erase(conditions_on, condition); }
static void __fastcall to_server(void*, void*, const char* text, int) { said.push_back(text); }
static int __fastcall count(void*, void*) { return int(arguments.size()); }
static const char* __fastcall word(void*, void*, int i) { return arguments[i].c_str(); }
static int __fastcall place(void*, void*) { return 1; }
static const char* rope_name = "weapon_linkrope";
static const char* __fastcall name_of(void*, void*) { return rope_name; }
static void* __fastcall weapon_at(void*, void*, int) { return rope_weapon; }
static int __fastcall left(void*, void*, int) { return ammunition; }
static bool __cdecl allowed(void*, int) { return true; }
static void* __cdecl entity_at(int entity) { return entity == 10 ? rope_player : nullptr; }
static void* __cdecl same(void* object, int, void*, void*, int) { return object; }
static bool __fastcall is_marked(void*, void*, void*, int part) { return marked == part; }
static void __fastcall do_mark(void*, void*, void*, int part) { marked = part; }
static void __fastcall do_clear(void*, void*) { marked = -2; }

struct Command { void** table; Command* next; bool registered; const char* name; };
static void run(unsigned char* dll, const char* name) {
    // Commands wait in a list until the engine takes them: the name is a field of the base.
    for (Command* c = *reinterpret_cast<Command**>(dll + 0xfcb4fc); c; c = c->next)
        if (c->name && !std::strcmp(c->name, name)) return reinterpret_cast<void(__cdecl*)()>(reinterpret_cast<void**>(c)[6])();
    std::printf("no command %s\n", name);
}

static int rope(unsigned char* dll, const Class* found) {
    int wrong = 0;
    auto check = [&](bool right, const char* what) { if (!right) ++wrong, std::printf("rope: %s\n", what); };
    if (!found) return std::printf("no CWeaponLinkrope\n"), 1;
    const char* sent[] = {"baseclass", "m_hasNextAnchor", "m_isUseable", "m_isCancelEnable", "m_isDirect", "m_isAimDuring"};
    check(!std::strcmp(found->table->name, "DT_WeaponLinkrope") && found->table->count == 6, "network table");
    for (int i = 0; i < 6 && i < found->table->count; ++i) check(!std::strcmp(*reinterpret_cast<char**>(found->table->props + i * 0x3c), sent[i]), sent[i]);
    check(!std::strcmp((*reinterpret_cast<Table**>(found->table->props + 0x28))->name, "DT_WeaponHookshot"), "base of the table");

    auto* kinds = reinterpret_cast<unsigned char*(__cdecl*)()>(dll + 0x78a040)();
    const int kind = reinterpret_cast<int(__fastcall*)(void*, void*, const char*)>(dll + 0x98f0)(kinds, nullptr, "AMMO_TYPE_LINKROPE");
    auto carried = [&] { return reinterpret_cast<int(__fastcall*)(void*, void*, int)>(dll + 0x9d30)(kinds, nullptr, kind); };
    check(kind == 8 && carried() == 1, "ammunition");
    run(dll, "ammo_linkrope_change_infinite"), check(carried() == -2, "ammunition that never ends");
    run(dll, "ammo_linkrope_change_original"), check(carried() == 1, "ammunition as it was");
    const auto javelins = [&] { return reinterpret_cast<int(__fastcall*)(void*, void*, int)>(dll + 0x9d30)(kinds, nullptr, reinterpret_cast<int(__fastcall*)(void*, void*, const char*)>(dll + 0x98f0)(kinds, nullptr, "AMMO_TYPE_JAVELIN")); };
    run(dll, "ammo_javelin_change_infinite"), check(javelins() == -2 && carried() == 1, "javelins that never end");
    run(dll, "ammo_javelin_change_original"), check(javelins() == 10, "ten javelins again");

    answer(0x38821710, reinterpret_cast<void*>(nothing));  // The object of the base asks the engine for its parts.
    void* names = reinterpret_cast<void*(__cdecl*)()>(dll + 0xa30d0)();
    auto* weapon = rope_weapon = static_cast<unsigned char*>(method<void*(__fastcall*)(void*, void*, const char*)>(names, 3)(names, nullptr, "weapon_linkrope"));
    if (!weapon) return std::printf("no weapon\n"), wrong + 1;
    check(!std::strcmp(method<const char*(__cdecl*)()>(weapon, 13)(), "CWeaponLinkrope") && !std::strcmp(method<const char*(__cdecl*)()>(weapon, 16)(), "C_WeaponLinkrope"), "names");
    check(method<const Class*(__cdecl*)()>(weapon + 8, 2)() == found, "network class of the weapon");
    check(method<float(__fastcall*)(void*, void*)>(weapon, 449)(weapon, nullptr) == 2000, "speed in the air");

    static void* player_methods[512];
    static void* states[64];
    static void* engine_methods[128];
    static void** engine = engine_methods;
    static unsigned char player[0x8000], animation[0x2000];
    rope_player = player;
    *reinterpret_cast<void**>(player) = player_methods;
    player_methods[133] = reinterpret_cast<void*>(yes), player_methods[10] = reinterpret_cast<void*>(angles);
    *reinterpret_cast<void***>(animation + 0x94) = states;
    *reinterpret_cast<void**>(player + 0x187c) = animation + 0x94;
    states[13] = reinterpret_cast<void*>(set_condition), states[15] = reinterpret_cast<void*>(clear_condition), states[35] = reinterpret_cast<void*>(look);
    engine_methods[6] = reinterpret_cast<void*>(to_server), engine_methods[31] = reinterpret_cast<void*>(count), engine_methods[32] = reinterpret_cast<void*>(word);
    *reinterpret_cast<void**>(dll + 0xcd2f0c) = &engine;
    void* table[457];
    std::memcpy(table, *reinterpret_cast<void**>(weapon), sizeof(table));
    table[401] = reinterpret_cast<void*>(the_player);
    *reinterpret_cast<void**>(weapon) = table;
    answer(0x38886da0, reinterpret_cast<void*>(raise)), answer(0x38024ba0, reinterpret_cast<void*>(sequence)), answer(0x3881fff0, reinterpret_cast<void*>(nothing_1));
    answer(0x38820650, reinterpret_cast<void*>(nothing)), answer(0x3800b3e0, reinterpret_cast<void*>(the_player)), answer(0x38887bd0, reinterpret_cast<void*>(place));
    answer(0x38887be0, reinterpret_cast<void*>(name_of)), answer(0x3800fc50, reinterpret_cast<void*>(weapon_at)), answer(0x38010050, reinterpret_cast<void*>(left));
    answer(0x387ab880, reinterpret_cast<void*>(allowed)), answer(0x38063690, reinterpret_cast<void*>(local_player)), answer(0x38054ef0, reinterpret_cast<void*>(entity_at));
    answer(0x38a29316, reinterpret_cast<void*>(same)), answer(0x38729370, reinterpret_cast<void*>(is_marked)), answer(0x38729d50, reinterpret_cast<void*>(do_mark));
    answer(0x38729a10, reinterpret_cast<void*>(do_clear));

    bool* flags = reinterpret_cast<bool*>(weapon + 0xe68);  // next, useable, cancel, direct, during
    enum { NEXT, USEABLE, CANCEL, DIRECT, DURING };
    auto event = [&](const char* text) { method<void(__fastcall*)(void*, void*, const char*)>(weapon, 429)(weapon, nullptr, text); };
    event("setcond_continue"), event("setcond_cancel");
    check(raised.empty(), "nothing to continue or to cancel");
    flags[NEXT] = flags[CANCEL] = true, event("setcond_continue"), event("setcond_cancel");
    check(raised == std::vector<int>{0x80, 0x81}, "continue and cancel");
    *reinterpret_cast<int*>(player + 0x760) = 71;
    method<void(__fastcall*)(void*, void*, int)>(weapon, 249)(weapon, nullptr, 0);
    event("fallen"), check(said.empty(), "the first fall of a pull does not count");
    event("fallen"), check(said == std::vector<std::string>{"falling_rope_reset"}, "the player fell");
    method<void(__fastcall*)(void*, void*)>(weapon, 412)(weapon, nullptr), check(looked == 135, "looks ahead");
    flags[DURING] = true, method<void(__fastcall*)(void*, void*)>(weapon, 450)(weapon, nullptr);
    check(!flags[NEXT] && !flags[DURING], "the rope was thrown");

    auto choose = [&] {
        conditions_on.clear();
        reinterpret_cast<void(__fastcall*)(void*, void*)>(dll + 0x894fe0)(animation, nullptr);
        return conditions_on.empty() ? -1 : conditions_on.back();
    };
    check(choose() == 0x23, "no anchor to use");
    flags[USEABLE] = true, check(choose() == 0x48, "an anchor to use");
    flags[DIRECT] = true, check(choose() == 0x49, "an anchor to use at once");
    ammunition = 0, check(choose() == 0x23, "without ammunition");
    ammunition = 1, rope_name = "weapon_javelin", check(choose() == 0x1e, "other weapons");
    arguments = {"angle_fix_move_cam_start", "0", "0", "270", "0", "350", "100"}, run(dll, "angle_fix_move_cam_start");
    check(choose() == 0x23, "not with the camera at a fixed side"), rope_name = "weapon_linkrope", ammunition = 0, flags[DIRECT] = false;
    ammunition = 1, check(choose() == 0x48, "but the rope is"), rope_name = "weapon_javelin";
    arguments.push_back("0"), run(dll, "angle_fix_move_cam_start"), check(choose() == 0x1e, "unless the command says so");
    arguments[7] = "1", run(dll, "angle_fix_move_cam_start"), check(choose() == 0x23, "or that the keys stay");
    arguments = {"angle_fix_move_cam_end", "0"}, run(dll, "angle_fix_move_cam_end"), check(choose() == 0x1e, "until it ends");

    arguments = {"cc_show_rope_hitbox_effect", "10", "-1"}, run(dll, "cc_show_rope_hitbox_effect"), check(marked == 0, "mark on the anchor");
    arguments[2] = "3", run(dll, "cc_show_rope_hitbox_effect"), check(marked == 3, "mark on a part");
    arguments[1] = "11", arguments[2] = "4", run(dll, "cc_show_rope_hitbox_effect"), check(marked == 3, "an entity that is gone");
    run(dll, "cc_clear_rope_hitbox_effect"), check(marked == -2, "mark taken away");
    return wrong;
}

#include "habitant.h"
#include "arcana.h"
#include "bone_scale.h"
#include "texture_transition.h"
#include "player_look.h"
#include "polymorph.h"
#include "raze_hull.h"
#include "rupacitus.h"
#include "equal_quest.h"
#include "key_options.h"
#include "market_items.h"

int main(int argc, char** argv) {
    if (argc != 3 && argc != 4) return 2;
    SetUnhandledExceptionFilter(report);
    SetEnvironmentVariableA("PATH", argv[2]);
    auto* dll = reinterpret_cast<unsigned char*>(LoadLibraryA(argv[1]));
    if (!dll) return std::printf("load failed: %lu\n", GetLastError()), 3;
    static const char* image_file;
    image_file = argv[3];  // Null when nobody asks for the image
    int classes = 0, wrong = 0;
    Class *found = nullptr, *weapon = nullptr;
    for (Class* c = *reinterpret_cast<Class**>(dll + 0xcd3710); c; c = c->next) {
        ++classes;
        wrong += !c->create && !c->create_event;
        if (!std::strcmp(c->name, "CHookAnchorProp")) found = c;
        if (!std::strcmp(c->name, "CWeaponLinkrope")) weapon = c;
    }
    wrong += !found || std::strcmp(found->table->name, "DT_CHookAnchorProp") || found->table->count != 1 ||
             std::strcmp(*reinterpret_cast<char**>(found->table->props), "baseclass") ||
             std::strcmp((*reinterpret_cast<Table**>(found->table->props + 0x28))->name, "DT_BaseAnimating");
    wrong += conditions(dll);
    wrong += anim_events::check(dll - 0x38000000, 0x380c0860, 0x38d3e140, 0x3881f820, 0x698 / 4);
    image = dll;
    wrong += rope(dll, weapon);
    wrong += arcana_battle(dll);
    std::fflush(stdout);
    wrong += habitant(dll);
    wrong += bone_scale(dll);
    wrong += texture_transition(dll);
    wrong += player_look(dll);
    wrong += polymorph_player(dll);
    wrong += raze_hull(dll);
    wrong += rupacitus(dll);
    wrong += equal_quest(dll);
    wrong += key_options(dll);
    wrong += market_items(dll);
    std::printf("%d network classes, %d wrong\n", classes, wrong);
    if (image_file && !dump(image_file, dll)) return 4;
    return wrong != 0;
}
