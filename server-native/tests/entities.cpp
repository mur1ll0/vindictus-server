// entities <patched server.dll> <folders with its dependencies, separated by ;> [file for its image at the end]: loads the DLL for real (its global constructors run),
// looks the new network classes and factories up and creates one entity of each with a stand-in for the engine.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <vector>
#include "../../client-native/tests/anim_events.h"
#include "../../client-native/tests/dump.h"

static unsigned char* dll;
template <typename T> static T at(unsigned address) { return reinterpret_cast<T>(dll + address - 0x40000000); }
static int count, wrong;
static void check(bool good, const char* what) { ++count; if (!good) ++wrong, std::printf("WRONG %s\n", what); }

static LONG WINAPI report(EXCEPTION_POINTERS* e) {
    const auto* where = static_cast<unsigned char*>(e->ExceptionRecord->ExceptionAddress);
    std::printf("exception %08lx at %p (server %08x), %d done\n", e->ExceptionRecord->ExceptionCode, where, static_cast<unsigned>(where - dll + 0x40000000), count);
    std::fflush(stdout);
    return EXCEPTION_EXECUTE_HANDLER;
}

struct Class { const char* name; void* table; Class* next; int id, baseline; };
struct Table { unsigned char* props; int count; const char* name; };
struct Factory { void** methods; };

static void* __fastcall allocate(void*, void*, int bytes) { return std::calloc(1, bytes); }
static int __fastcall one_argument(void*, void*, int) { return 0; }
static void* __fastcall create_edict(void*, void*, int) { return std::calloc(1, 64); }
static int entities;
static int __fastcall index_of_edict(void*, void*, void*) { return ++entities; }
static unsigned char globals[256];
static void* engine_methods[256];
static void* engine[] = {engine_methods};

template <typename F> static F method(void* object, int slot) { return reinterpret_cast<F>((*static_cast<void***>(object))[slot]); }

// The game calls each method of a status effect with this many words on the stack, and the method takes them off.
static void run_effect(void* effect, int slot, const void* first = nullptr, const void* second = nullptr) {
    constexpr int WORDS[] = {1, 1, 0, 1, 2, 2, 2};
    const int words = WORDS[slot];
    void* const function = (*static_cast<void***>(effect))[slot];
    int left = 0;
    __asm {
        mov edi, esp
        cmp words, 2
        jl one_word
        push second
    one_word:
        cmp words, 1
        jl no_word
        push first
    no_word:
        mov ecx, effect
        call function
        mov eax, edi
        sub eax, esp
        mov esp, edi
        mov left, eax
    }
    if (left) std::printf("method %d of the effect leaves %d bytes on the stack\n", slot, left);
    check(!left, "the method of the effect takes what it receives off the stack");
}

static Factory* factory(const char* name) {
    void* dictionary = at<void*(__cdecl*)()>(0x402ff040)();
    return method<Factory*(__fastcall*)(void*, void*, const char*)>(dictionary, 3)(dictionary, nullptr, name);
}
static unsigned char* create(const char* name) {
    Factory* made = factory(name);
    check(made != nullptr, name);
    if (!made) return nullptr;
    auto* networkable = method<unsigned char*(__fastcall*)(void*, void*, const char*)>(made, 0)(made, nullptr, name);
    return networkable ? networkable - 0x16c : nullptr;
}
constexpr int KEY_VALUE = 34;
static bool key(void* self, const char* name, const char* value) {
    return method<bool(__fastcall*)(void*, void*, const char*, const char*)>(self, KEY_VALUE)(self, nullptr, name, value);
}

// The part of the animation state of a player that keeps its conditions, through its interface at +0x94.
// The classes of the AI of the NA monsters are past the 108 of the 1.69: the table of how each one sees the others holds them.
static void ai_classes() {
    struct Relationship { unsigned entity; int kind, disposition, priority; };
    const auto fill = at<void(__fastcall*)(void*, void*)>(0x4068fb10), clean = at<void(__fastcall*)(void*, void*)>(0x400ef960);
    fill(nullptr, nullptr);
    Relationship**& table = *at<Relationship***>(0x40d21114);
    auto sees = [&](int kind, int other) { return table[kind][other].disposition; };
    check(sees(1, 2) == 3 && sees(9, 1) == 1 && sees(9, 4) == 1 && sees(9, 10) == 4 && sees(9, 9) == 3 && sees(1, 9) == 1 && sees(4, 9) == 1, "players and monsters of the 1.69");
    check(sees(0, 1) == 4 && sees(8, 9) == 4 && sees(1, 0) == 4 && sees(1, 8) == 4 && sees(0x46, 1) == 3 && sees(1, 0x46) == 3 && sees(9, 0x46) == 4 && sees(0x46, 9) == 1 && sees(3, 9) == 1 && sees(9, 3) == 4, "the other sides of the 1.69");
    for (int kind : {0x6c, 0x6f, 0x75, 0x77, 0x78, 0x79, 0x7e, 0xb1})
        check(sees(kind, 1) == 1 && sees(1, kind) == 1 && sees(kind, kind) == 3 && sees(kind, 9) == 4 && sees(9, kind) == 4 && table[kind][0xb1].entity == 0xffffffff && !table[kind][1].priority, "a class of the NA is a monster");
    check(sees(0x7a, 1) == 3 && sees(1, 0x82) == 3 && sees(0x6f, 0x7a) == 4 && sees(0x82, 0x6f) == 1, "the two the NA puts beside the players");
    clean(nullptr, nullptr);
    check(!table, "the table goes with the map");
    fill(nullptr, nullptr);
    check(table && sees(0x6f, 1) == 1, "and comes back with the next one");
}

// A status effect that takes its own group away while the game walks the effects of that group (arcana_infighter does): the
// walk stops there instead of reading the group again.
static unsigned char walked_group[0x100];
static std::vector<int> walked;
static void __fastcall walked_stays(void* effect, void*, void*, void*) { walked.push_back(*(static_cast<int*>(effect) + 1)); }
static void __fastcall walked_ends(void* effect, void*, void*, void*) {
    walked.push_back(*(static_cast<int*>(effect) + 1));
    *reinterpret_cast<int*>(walked_group + 0x64) = 0, *reinterpret_cast<void**>(walked_group + 0x58) = nullptr;  // What its end expects to find
    at<void(__fastcall*)(void*, void*)>(0x404f9700)(walked_group, nullptr);
    *reinterpret_cast<int*>(walked_group + 0x64) = 1000, *reinterpret_cast<unsigned*>(walked_group + 0x58) = 0x10;  // The memory is another's now
}
static void status_effect_walk() {
    static void *stays[8], *ends[8];
    for (int slot = 4; slot <= 6; ++slot) stays[slot] = reinterpret_cast<void*>(walked_stays), ends[slot] = reinterpret_cast<void*>(walked_ends);
    struct Effect { void** methods; int number; } effects[3] = {{stays, 1}, {ends, 2}, {stays, 3}};
    void* list[3] = {&effects[0], &effects[1], &effects[2]};
    const unsigned walks[] = {0x404f8050, 0x404f80d0, 0x404f8090};
    for (unsigned walk : walks) {
        std::memset(walked_group, 0, sizeof(walked_group)), walked.clear();
        *reinterpret_cast<int*>(walked_group + 0x28) = -1;  // No memory of its own to give back
        *reinterpret_cast<void**>(walked_group + 0x58) = list, *reinterpret_cast<int*>(walked_group + 0x64) = 3;
        effects[1].methods = stays;
        at<void(__fastcall*)(void*, void*, void*, void*)>(walk)(walked_group, nullptr, nullptr, nullptr);
        check(walked == std::vector<int>{1, 2, 3}, "every effect of a group hears of it");
        walked.clear(), effects[1].methods = ends;
        at<void(__fastcall*)(void*, void*, void*, void*)>(walk)(walked_group, nullptr, nullptr, nullptr);
        check(walked == std::vector<int>{1, 2}, "the walk stops when the group goes away");
    }
}

static void conditions() {
    constexpr int SET = 11, TEST = 12, COUNT = 0x4a;
    auto* state = static_cast<unsigned char*>(std::calloc(1, 0x1b00));
    *reinterpret_cast<void**>(state + 0x94) = at<void*>(0x40c0dc94);
    *reinterpret_cast<unsigned short*>(state + 0x1940) = *reinterpret_cast<unsigned short*>(state + 0x1944) = 0xffff;
    at<void(__fastcall*)(void*, void*)>(0x4083c6a0)(state, nullptr);
    void* player = state + 0x94;
    auto turn_on = [&](int id) { method<void(__fastcall*)(void*, void*, int, bool)>(player, SET)(player, nullptr, id, true); };
    auto is_on = [&](int id) { return method<bool(__fastcall*)(void*, void*, int)>(player, TEST)(player, nullptr, id); };
    check(*reinterpret_cast<int*>(state + 0x1928) == COUNT, "groups of the conditions");
    for (int id : {0x48, 0x49, 0x1c, 0x23, 0x48, 0x23, 0x49, 0x48}) {
        turn_on(0x05), turn_on(id);
        check(is_on(id) && is_on(0x05), "condition of a secondary weapon is on");
        for (int other : {0x1c, 0x1d, 0x22, 0x23, 0x48, 0x49}) check(other == id || !is_on(other), "only one secondary weapon at a time");
    }
    struct { const char* name; int id; } wanted[] = {{"COND_LINKROPE_ACTIVATED", 0x48}, {"COND_LINKROPE_DIRECT_ACTIVATED", 0x49}}, animation[] = {{"As_Cond_Subweapon_Use_Continue", 0x80}, {"as_cond_subweapon_use_cancel", 0x81}, {"AS_Cond_Rope_Fire", 0x82}};
    auto look = [](unsigned char* map, auto& entry) {
        using Less = bool(__cdecl*)(const void*, const void*);
        const Less less = *reinterpret_cast<Less*>(map);
        for (int i = 0; i < *reinterpret_cast<unsigned short*>(map + 0x12); ++i) {
            const auto* found = *reinterpret_cast<unsigned char**>(map + 4) + i * 16 + 8;
            if (!less(found, &entry) && !less(&entry, found)) return *reinterpret_cast<const int*>(found + 4);
        }
        return -1;
    };
    for (auto& entry : wanted) check(look(state + 0x1930, entry) == entry.id, entry.name);
    auto* names = at<unsigned char*>(0x40f5d430);
    if (!*reinterpret_cast<unsigned short*>(names + 0x12)) at<int(__cdecl*)()>(0x407f5480)();
    for (auto& entry : animation) check(look(names, entry) == entry.id, entry.name);
    // Past the 128 of the set (the Delia and the Miri have 121 to 127): kept beside it, and the set stays as it was.
    static unsigned manager[0x180 / 4];
    unsigned* set = manager + 0xa0 / 4;
    using Change = void(__fastcall*)(void*, void*, int);
    using Test = bool(__fastcall*)(void*, void*, int);
    using Clear = void(__fastcall*)(void*, void*);
    const auto raise = at<Change>(0x407e6470), lower = at<Change>(0x407e64d0), raise_in = at<Change>(0x407e63c0), lower_in = at<Change>(0x407e6410);
    const auto has = at<Test>(0x407e64a0), has_in = at<Test>(0x407e63f0);
    for (int id : {0x78, 0x84, 0x80, -1, 0xc0}) raise(manager, nullptr, id);
    check(!set[0] && !set[1] && !set[2] && set[3] == 1u << 24 && !set[4] && !set[-1], "a condition past 127 stays out of the set");
    check(has(manager, nullptr, 0x78) && has(manager, nullptr, 0x84) && has(manager, nullptr, 0x80) && !has(manager, nullptr, 0x83), "conditions past 127 are up");
    check(!has(manager, nullptr, 0x77) && !has(manager, nullptr, 0xc0) && has_in(set, nullptr, 0x84) && !has_in(set + 4, nullptr, 0x84), "each set has its own");
    lower(manager, nullptr, 0x84), lower_in(set, nullptr, 0x78), raise_in(set, nullptr, 0x83), raise_in(set, nullptr, 5);
    check(!has(manager, nullptr, 0x84) && !has(manager, nullptr, 0x78) && has(manager, nullptr, 0x80) && has(manager, nullptr, 0x83) && set[0] == 1u << 5 && !set[3], "one goes down alone");
    at<Clear>(0x407e6500)(manager, nullptr);
    check(!has(manager, nullptr, 0x80) && !has(manager, nullptr, 0x83) && !set[0], "all of a manager go down");
    raise(manager, nullptr, 0x82), at<Clear>(0x407e6440)(set, nullptr);
    check(!has(manager, nullptr, 0x82), "all of a set go down");
}

static const Table* table_of(const char* network_class) {
    for (Class* c = *at<Class**>(0x40d86d38); c; c = c->next)
        if (!std::strcmp(c->name, network_class)) return static_cast<Table*>(c->table);
    return nullptr;
}
static const unsigned char* property(const Table* table, const char* name) {
    for (int i = 0; table && i < table->count; ++i)
        if (!std::strcmp(*reinterpret_cast<char**>(table->props + i * 0x4c + 0x2c), name)) return table->props + i * 0x4c;
    return nullptr;
}

static void rope_weapon() {
    const Table* sent = table_of("CWeaponLinkrope");
    check(sent && !std::strcmp(sent->name, "DT_WeaponLinkrope") && sent->count == 6, "network table of the rope");
    for (const char* name : {"baseclass", "m_hasNextAnchor", "m_isUseable", "m_isCancelEnable", "m_isDirect", "m_isAimDuring"}) check(property(sent, name) != nullptr, name);
    const Table* player = table_of("CHeroesPlayer");
    check(player && player->count == 0x90, "network table of the player");
    for (const char* name : {"m_isRopeMoving", "m_ropeMoveSeqIndex", "m_isRopeMoveContinueState", "m_ropeMovingZVelcity", "m_ropeTargetHeight", "m_polymorphSheet", "m_isOnlyKickMovement"}) check(property(player, name) != nullptr, name);

    unsigned char* kinds = at<unsigned char*(__cdecl*)()>(0x40740320)();
    const int kind = at<int(__fastcall*)(void*, void*, const char*)>(0x400c9720)(kinds, nullptr, "AMMO_TYPE_LINKROPE");
    std::printf("%d kinds of ammunition, the rope is %d\n", *reinterpret_cast<int*>(kinds + 4), kind);
    check(kind > 0 && kind < 32 && *reinterpret_cast<int*>(kinds + kind * 0x34 + 0x2c) == 1, "ammunition of the rope");
    check(at<unsigned char*(__cdecl*)()>(0x40740320)() == kinds && *reinterpret_cast<int*>(kinds + 4) == kind + 1, "ammunition is added once");
    std::fflush(stdout);

    if (unsigned char* trigger = create("trigger_usable_hook")) {
        check(key(trigger, "max_rope_distance", "1100") && key(trigger, "direct", "1") && key(trigger, "cancel_enable", "1") && key(trigger, "target_class", "npc_x") && key(trigger, "action_by_aming", "0") && key(trigger, "wait", "1"), "keys of the trigger");
        check(*reinterpret_cast<int*>(trigger + 0x60c) == 1100 && trigger[0x610] == 1 && trigger[0x611] == 1 && trigger[0x612] == 0, "values of the trigger");
        method<void(__fastcall*)(void*, void*, void*)>(trigger, 259)(trigger, nullptr, nullptr);
    }
    std::fflush(stdout);
    if (unsigned char* weapon = create("weapon_linkrope")) {
        check(!std::strcmp(method<const char*(*)()>(weapon, 9)(), "CWeaponLinkrope"), "class name of the rope");
        check(method<Class*(*)()>(weapon, 10)()->table == sent, "network class of the rope");
        check(method<float(__fastcall*)(void*, void*)>(weapon, 482)(weapon, nullptr) == 500.0f && method<float(__fastcall*)(void*, void*)>(weapon, 483)(weapon, nullptr) == 2000.0f, "reach and speed of the rope");
        weapon[0x8e4] = weapon[0x8e5] = 1;
    }
}

// A player who only exists in memory walks through the rope: chooses, throws, holds, goes on, falls. What would need a
// loaded map is answered here.
struct Vec { float x, y, z; };
static bool near_to(float a, float b) { return a - b < 0.01f && b - a < 0.01f; }
static struct Place { void* entity; Vec at; } places[8];
static int placed;
static Vec player_angles, thrown, sent_to;
static void* the_player;
static void* the_hook;
static float floor_height;
static bool has_floor;
static const char* action;
static char told[64];
static int move_type;

static void answer(unsigned address, void* function) {  // The function of the DLL jumps to ours.
    auto* code = at<unsigned char*>(address);
    DWORD old;
    VirtualProtect(code, 5, PAGE_EXECUTE_READWRITE, &old);
    code[0] = 0xe9;
    *reinterpret_cast<int*>(code + 1) = static_cast<int>(static_cast<unsigned char*>(function) - code - 5);
}
static const Vec* __fastcall position_of(void* entity, void*) {
    for (auto& place : places)
        if (place.entity == entity) return &place.at;
    return nullptr;
}
static const Vec* __fastcall angles_of(void*, void*) { return &player_angles; }
static bool __fastcall is_the_player(void* entity, void*) { return entity == the_player; }
static unsigned* __fastcall handle_at(unsigned char* entity, void*) { return reinterpret_cast<unsigned*>(entity + 0x358); }
static void* __fastcall owner(void*, void*) { return the_player; }
static void* __fastcall nothing(void*, void*) { return nullptr; }
static void __fastcall nothing_4(void*, void*, void*) {}
static void __cdecl nothing_c() {}
static void __cdecl tell(void*, void*, const char* text) { strncpy_s(told, text, _TRUNCATE); }
static bool __fastcall hand(void*, void*, int, Vec* at, Vec* angles) { return *at = position_of(the_player, nullptr)[0], *angles = {}, true; }
static int __fastcall sequence(void*, void*, const char* name) { return std::strcmp(name, "chain_move_begin") ? 72 : 71; }
static void* __cdecl make_hook(const void*, const void*, void*, void*, bool, const char*) { return the_hook; }
static void* __fastcall make_rope(void*, void*, const void*, const void*) { return the_hook; }
static void __fastcall velocity(void*, void*, const Vec* v) { thrown = *v; }
static bool __fastcall force_action(void*, void*, const char* name, int, bool) { return action = name, true; }
static int __fastcall change_action(void*, void*, const char* name) { return action = name, 1; }
static void __fastcall change_move(void* entity, void*, int type, int) { if (entity == the_player) move_type = type; }
static void __fastcall put(void*, void*, float x, float y, float z) { sent_to = {x, y, z}; }
static void __cdecl trace_line(const Vec* from, const Vec* to, unsigned, void*, float* trace) {
    const bool hit = has_floor && floor_height <= from->z && floor_height >= to->z;
    trace[3] = to->x, trace[4] = to->y, trace[5] = hit ? floor_height : to->z, trace[11] = hit ? 0.5f : 1.0f;
}
static void __cdecl trace_from(const Vec* from, const Vec* to, unsigned mask, void*, int, float* trace) { trace_line(from, to, mask, nullptr, trace); }
static void __cdecl trace_hull(const Vec*, const Vec*, const Vec*, const Vec*, unsigned, void*, int, float* trace) { trace[11] = 1.0f; }
static void* __fastcall changes(void*, void*) { static int list[16]; return list; }
static const void* __fastcall measures(void*, void*) { static float all[32]; return all; }

static void place(void* entity, int index, Vec where) {
    const unsigned serial = 7;
    auto* line = *at<unsigned char**>(0x40cb3740) + index * 0x10 + 4;
    *reinterpret_cast<void**>(line) = entity, *reinterpret_cast<unsigned*>(line + 4) = serial;
    *reinterpret_cast<unsigned*>(static_cast<unsigned char*>(entity) + 0x358) = index | serial << 14;
    places[placed++] = {entity, where};
}
static void ours(void* entity, int slot, void* function) { (*static_cast<void***>(entity))[slot] = function; }

static float value_sent(const char* name) {  // Through the proxy the engine calls.
    const auto* found = property(table_of("CHeroesPlayer"), name);
    int out[4] = {};
    if (!found) return -1;
    reinterpret_cast<void(__cdecl*)(const void*, const void*, const void*, void*, int, int)>(*reinterpret_cast<void* const*>(found + 0x38))(nullptr, the_player, the_player, out, 0, 0);
    return *reinterpret_cast<const int*>(found + 0x08) == 1 ? *reinterpret_cast<float*>(out) : static_cast<float>(out[0]);
}

static const char* status_given = "";
static void __fastcall status(void*, void*, const char* name, int, void*, int, int) { status_given = name; }
static void* __cdecl the_sender() { return the_player; }
static void journey() {
    static void* player_methods[700];
    static unsigned char state[0x200];
    auto* player = static_cast<unsigned char*>(std::calloc(1, 0x8000));
    the_player = player, the_hook = std::calloc(1, 0x1000);
    *reinterpret_cast<void**>(player) = player_methods, *reinterpret_cast<void**>(the_hook) = player_methods;
    player_methods[2] = reinterpret_cast<void*>(handle_at), player_methods[18] = reinterpret_cast<void*>(position_of), player_methods[19] = reinterpret_cast<void*>(angles_of), player_methods[99] = reinterpret_cast<void*>(is_the_player);
    player_methods[193] = reinterpret_cast<void*>(nothing);
    *reinterpret_cast<void**>(player + 2999 * 4) = state;
    for (unsigned handle = 0xa24; handle < 0xa24 + 0x30 * 4; handle += 4) *reinterpret_cast<int*>(player + handle) = -1;
    *reinterpret_cast<int*>(player + 0x1b38) = -1;
    static void* rule_methods[64];
    static void* rules[] = {rule_methods};
    rule_methods[21] = reinterpret_cast<void*>(measures);
    *at<void**>(0x40d6f5e4) = rules;
    engine_methods[40] = reinterpret_cast<void*>(tell);
    answer(0x401877a0, reinterpret_cast<void*>(changes)), answer(0x40275270, reinterpret_cast<void*>(nothing)), answer(0x4010cb60, reinterpret_cast<void*>(change_move)), answer(0x40136190, reinterpret_cast<void*>(nothing_4)), answer(0x402ec7f0, reinterpret_cast<void*>(nothing_4)), answer(0x402ec840, reinterpret_cast<void*>(nothing_4));
    answer(0x400d44a0, reinterpret_cast<void*>(sequence)), answer(0x400d3430, reinterpret_cast<void*>(sequence)), answer(0x400cfce0, reinterpret_cast<void*>(hand)), answer(0x4086c760, reinterpret_cast<void*>(make_hook)), answer(0x40869500, reinterpret_cast<void*>(make_rope));
    answer(0x40118370, reinterpret_cast<void*>(nothing_4)), answer(0x4010a270, reinterpret_cast<void*>(velocity)), answer(0x407ef540, reinterpret_cast<void*>(force_action)), answer(0x407ec1d0, reinterpret_cast<void*>(change_action)), answer(0x4035faa0, reinterpret_cast<void*>(nothing_c));
    answer(0x40537ed0, reinterpret_cast<void*>(nothing)), answer(0x40234710, reinterpret_cast<void*>(nothing_4)), answer(0x40532480, reinterpret_cast<void*>(put)), answer(0x40027f40, reinterpret_cast<void*>(trace_line)), answer(0x40027ec0, reinterpret_cast<void*>(trace_from)), answer(0x40027fb0, reinterpret_cast<void*>(trace_hull)), answer(0x40028310, reinterpret_cast<void*>(nothing));
    answer(0x4086ca20, reinterpret_cast<void*>(nothing_4));

    unsigned char *anchors[3], *weapon = create("weapon_linkrope"), *trigger = create("trigger_usable_hook");
    const Vec where[] = {{400, 0, 300}, {900, 50, 350}, {0, 400, 300}};
    for (int i = 0; i < 3; ++i) {
        anchors[i] = create("hook_anchor_prop");
        if (!i) ours(anchors[i], 18, reinterpret_cast<void*>(position_of)), ours(anchors[i], 171, reinterpret_cast<void*>(position_of)), ours(anchors[i], 144, reinterpret_cast<void*>(nothing_4));
        place(anchors[i], 10 + i, where[i]);
        key(anchors[i], "anchor_active", "1");
        method<void(__fastcall*)(void*, void*)>(anchors[i], 26)(anchors[i], nullptr);
    }
    ours(weapon, 442, reinterpret_cast<void*>(owner)), ours(weapon, 486, reinterpret_cast<void*>(nothing)), ours(weapon, 492, reinterpret_cast<void*>(nothing)), ours(weapon, 496, reinterpret_cast<void*>(nothing));
    place(player, 1, {0, 0, 0}), place(weapon, 2, {}), place(the_hook, 3, {});
    *reinterpret_cast<unsigned*>(player + 0xa24) = *reinterpret_cast<unsigned*>(weapon + 0x358);
    key(trigger, "max_rope_distance", "600"), key(trigger, "direct", "1"), key(trigger, "cancel_enable", "1");
    auto enter = [&] { method<void(__fastcall*)(void*, void*, void*)>(trigger, 259)(trigger, nullptr, player); };
    auto event = [&](const char* text) { method<void(__fastcall*)(void*, void*, const char*)>(weapon, 466)(weapon, nullptr, text); };
    auto hold = [&](void* anchor) {
        *reinterpret_cast<unsigned*>(weapon + 0x8dc) = *reinterpret_cast<unsigned*>(static_cast<unsigned char*>(anchor) + 0x358);
        method<void(__fastcall*)(void*, void*, int)>(weapon, 481)(weapon, nullptr, 5);
    };
    bool* flags = reinterpret_cast<bool*>(weapon + 0x8e4);  // next, useable, cancel, direct, during; continuing, aiming, firing, safe
    enum { NEXT, USEABLE, CANCEL, DIRECT, DURING, CONTINUING, AIMING, FIRING, SAFE };

    enter();
    check(flags[USEABLE] && flags[CANCEL] && flags[DIRECT], "the anchor ahead can be used");
    for (int i = 0; i < 6; ++i) enter();
    check(!std::strncmp(told, "cc_show_rope_hitbox_effect ", 27), "the client is told about the anchor");
    player_angles.y = 180, enter();
    check(!flags[USEABLE] && !flags[DIRECT], "no anchor behind the player");
    player_angles.y = 0, enter();

    method<void(__fastcall*)(void*, void*)>(weapon, 484)(weapon, nullptr);
    std::printf("rope thrown at %.0f %.0f %.0f\n", thrown.x, thrown.y, thrown.z);
    check(near_to(thrown.x, 1600) && near_to(thrown.y, 0) && near_to(thrown.z, 1200) && !flags[DIRECT], "direction and speed of the rope");

    has_floor = true, floor_height = 220;
    hold(anchors[0]);
    check(action && !std::strcmp(action, "S3RopeActionBegin") && move_type == 4, "the player begins to be pulled");
    check(value_sent("m_isRopeMoving") == 1 && value_sent("m_ropeMoveSeqIndex") == 71 && value_sent("m_isRopeMoveContinueState") == 0, "network state of the pull");
    std::printf("speed upwards %.2f, scale %.3f\n", value_sent("m_ropeMovingZVelcity"), *reinterpret_cast<float*>(player + 0x3a34));
    check(near_to(value_sent("m_ropeMovingZVelcity"), 220) && near_to(*reinterpret_cast<float*>(player + 0x3a34), 560.0f / 400) && player[0x3a31], "height and length of the pull");
    check(flags[SAFE], "floor after the anchor is a safe point");

    for (auto& known : places) if (known.entity == player) known.at = {400, 0, 200};
    event("find");
    check(flags[NEXT], "there is another anchor ahead");
    event("fire_rope");
    check(flags[CONTINUING] && !flags[NEXT] && near_to(*reinterpret_cast<float*>(player + 0x3a34), 0.1f), "the rope goes on to the next anchor");
    hold(anchors[1]);
    check(value_sent("m_ropeMoveSeqIndex") == 72 && value_sent("m_isRopeMoveContinueState") == 1, "network state of the next pull");

    for (auto& known : places) if (known.entity == player) known.at = {800, 0, -500};
    has_floor = true, floor_height = 200;
    hold(anchors[1]);
    has_floor = false;
    event("fallen");
    std::printf("back at %.0f %.0f %.0f, move type %d\n", sent_to.x, sent_to.y, sent_to.z, move_type);
    check(near_to(sent_to.z, 250) && move_type == 2 && value_sent("m_isRopeMoving") == 0 && value_sent("m_ropeMovingZVelcity") == 0 && !player[0x3a31], "who falls goes back to the safe point");
    check(!flags[USEABLE] && !flags[CONTINUING] && *reinterpret_cast<int*>(weapon + 0x8dc) == -1 && !std::strcmp(told, "cc_clear_rope_hitbox_effect"), "nothing is left of the rope");

    player_methods[224] = reinterpret_cast<void*>(status);
    answer(0x40187800, reinterpret_cast<void*>(the_sender));
    struct Command { void** table; Command* next; bool registered; const char* name; };
    int run = 0;
    for (Command* c = *at<Command**>(0x40f7b024); c; c = c->next)
        if (c->name && !std::strcmp(c->name, "rope_falling_invincible")) ++run, reinterpret_cast<void(__cdecl*)()>(reinterpret_cast<void**>(c)[6])();
    check(run == 1 && !std::strcmp(status_given, "revive_invincible_habitant_raid"), "who falls takes no damage");
}

#include "duel_loss.h"
#include "habitant.h"
#include "bone_scale.h"
#include "freeze_player.h"
#include "animation_events.h"
#include "furymace.h"
#include "dullahan.h"
#include "eochaid.h"
#include "sky_arrow.h"
#include "infected.h"
#include "aessidhe.h"
#include "rupacitus.h"
#include "height_checker.h"
#include "polymorph.h"
#include "arcana.h"
#include "bubble_prison.h"
#include "javelin_bomb.h"
#include "goblin_bomber.h"
#include "collision_box.h"
#include "equal_quest.h"
#include "miri_dragon_trace.h"
#include "artifact_effects.h"

int main(int argc, char** argv) {
    if (argc != 3 && argc != 4) return 2;
    SetUnhandledExceptionFilter(report);
    SetEnvironmentVariableA("PATH", argv[2]);
    dll = reinterpret_cast<unsigned char*>(LoadLibraryA(argv[1]));
    if (!dll) return std::printf("load failed: %lu\n", GetLastError()), 3;
    static const char* image_file;
    image_file = argv[3];  // Null when nobody asks for the image
    int classes = 0;
    Class *found = nullptr;
    for (Class* c = *at<Class**>(0x40d86d38); c; c = c->next) {
        ++classes;
        if (c->next) check(_stricmp(c->name, c->next->name) < 0, "order of the network classes");
        if (!std::strcmp(c->name, "CHookAnchorProp")) found = c;
    }
    check(found != nullptr, "network class CHookAnchorProp");
    if (found) {
        const auto* table = static_cast<Table*>(found->table);
        check(!std::strcmp(table->name, "DT_CHookAnchorProp") && table->count == 1, "network table");
        check(!std::strcmp(*reinterpret_cast<char**>(table->props + 0x2c), "baseclass"), "base property");
        check(!std::strcmp((*reinterpret_cast<Table**>(table->props + 0x40))->name, "DT_BaseAnimating"), "base table");
    }
    std::printf("%d network classes\n", classes);
    for (auto& m : engine_methods) m = reinterpret_cast<void*>(one_argument);
    engine_methods[25] = reinterpret_cast<void*>(allocate);
    engine_methods[20] = reinterpret_cast<void*>(index_of_edict);
    engine_methods[23] = reinterpret_cast<void*>(create_edict);
    *at<unsigned char**>(0x40d6ee48) = globals;
    *at<void**>(0x40d6ee50) = engine;
    std::fflush(stdout);
    if (unsigned char* anchor = create("hook_anchor_prop")) {
        check(key(anchor, "anchor_active", "1") && key(anchor, "force_height", "42.5") && key(anchor, "target_ladder", "1"), "keys of the anchor");
        check(key(anchor, "OnActive", "door,Open,,0,-1") && !key(anchor, "no_such_key", "1"), "output of the anchor");
        check(anchor[0x964] == 1 && anchor[0x965] == 1 && *reinterpret_cast<float*>(anchor + 0x968) == 42.5f && *reinterpret_cast<float*>(anchor + 0x96c) == 160.0f, "values of the anchor");
        check(!std::strcmp(method<const char*(*)()>(anchor, 9)(), "CHookAnchorProp"), "class name of the anchor");
    }
    std::fflush(stdout);
    if (unsigned char* shuttle = create("func_move_shuttle")) {
        check(key(shuttle, "KeepTime", "3.5") && key(shuttle, "MoveDistance", "120") && key(shuttle, "OnFullyClosed", "door,Open,,0,-1"), "keys of the shuttle");
        check(*reinterpret_cast<float*>(shuttle + 0x4b4) == 3.5f && *reinterpret_cast<float*>(shuttle + 0x46c) == 120.0f, "values of the shuttle");
        *reinterpret_cast<float*>(globals + 0x0c) = 10.0f, *reinterpret_cast<float*>(globals + 0x1c) = 0.5f;
        method<void(__fastcall*)(void*, void*)>(shuttle, 51)(shuttle, nullptr);
        const int* context = *reinterpret_cast<int**>(shuttle + 0x3c);
        check(context && context[0] && context[2] == 27, "way back of the shuttle, 3.5 s after arriving at 10 s");
    }
    std::fflush(stdout);
    conditions();
    ai_classes();
    status_effect_walk();
    count += 4, wrong += anim_events::check(dll - 0x40000000, 0x40168440, 0x40d6c1fc, 0x40868520, 0x72c / 4);
    std::fflush(stdout);
    rope_weapon();
    keep_turn_of_the_dll();
    std::fflush(stdout);
    journey();
    std::fflush(stdout);
    bubble_prison();
    std::fflush(stdout);
    javelin_bomb();
    std::fflush(stdout);
    abomination();
    std::fflush(stdout);
    bone_scale();
    std::fflush(stdout);
    freeze_player();
    std::fflush(stdout);
    marked_teleport();
    std::fflush(stdout);
    furymace();
    std::fflush(stdout);
    goblin_bomber();
    collision_box();
    std::fflush(stdout);
    headless_knight();
    std::fflush(stdout);
    dragon_of_the_cliff();
    rubble_from_the_sky();
    std::fflush(stdout);
    polymorph_effect();
    std::fflush(stdout);
    arcana_battle();
    std::fflush(stdout);
    lady_of_the_void();
    height_checker();
    std::fflush(stdout);
    serpent_of_the_lake();
    std::fflush(stdout);
    infected_ones();
    cretas();
    equalized_mode();
    std::fflush(stdout);
    miri_dragon_trace();
    std::fflush(stdout);
    artifact_effects();
    std::fflush(stdout);
    random_enemy();  // Last: the tests before it count on the order of the random numbers
    std::printf("%d checks, %d wrong\n", count, wrong);
    std::fflush(stdout);
    if (image_file && !dump(image_file, dll)) return 4;
    return wrong != 0;
}
