// The teleport of the ghosts, which marks a player first, and the push of a player held by a monster. Part of entities.cpp.
#pragma once
#include <string>

namespace marked {
struct Far { void* player; float distance; };
struct List { Far* items; int room, grows, count; };
static void* nearer;
static float drawn;
static double __cdecl players(void*, List* list, bool everybody) {
    list->items[0] = {the_player, 300}, list->items[1] = {nearer, 100}, list->count = everybody ? 2 : 1;
    return everybody ? 400 : 300;
}
static double __fastcall draw(void*, void*, float, float most) { return drawn * most; }
static std::string effect;
static int __fastcall add_effect(void* player, void*, const char* name, int level, void*, int, int) { return effect = std::string(player == the_player ? "far " : "near ") + name + std::to_string(level), 0; }
static Vec asked_near;
static float asked_behind;
static bool no_room;
static void __fastcall place_near(void*, void*, Vec* out, Vec near_to, void*, float behind) { asked_near = near_to, asked_behind = behind, *out = no_room ? *at<Vec*>(0x40d176d0) : Vec{near_to.x + 1, near_to.y, near_to.z}; }
static int teleported;
static Vec there;
static void __fastcall teleport(void*, void*, const Vec* at, const Vec*, const Vec*) { ++teleported, there = *at; }
static Vec* __fastcall ghost_place(void*, void*) { static Vec at = {0, 0, 0}; return &at; }
static unsigned* __fastcall near_handle(void*, void*) { static unsigned none = 0xffffffff; return &none; }
static Vec* __fastcall near_place(void*, void*) { static Vec at = {50, 0, 0}; return &at; }
}  // namespace marked

static void marked_teleport() {
    using namespace marked;
    static void *near_methods[600], *ghost_methods[300], *random_methods[4];
    static void **random = random_methods;
    static unsigned char other[0x1000], ghost[0x1000];
    nearer = other, *reinterpret_cast<void**>(other) = near_methods, *reinterpret_cast<void**>(ghost) = ghost_methods;
    near_methods[2] = reinterpret_cast<void*>(near_handle), near_methods[18] = reinterpret_cast<void*>(near_place), near_methods[224] = reinterpret_cast<void*>(add_effect);
    ghost_methods[18] = reinterpret_cast<void*>(ghost_place), ghost_methods[130] = reinterpret_cast<void*>(marked::teleport), random_methods[1] = reinterpret_cast<void*>(draw);
    ours(the_player, 224, reinterpret_cast<void*>(add_effect));
    void* random_before = *at<void**>(0x40d6ee68);
    *at<void**>(0x40d6ee68) = &random;
    answer(0x404bb190, reinterpret_cast<void*>(players)), answer(0x404ba810, reinterpret_cast<void*>(place_near));
    void* teleporter[8] = {ghost};
    auto event = [&](int id, const char* options) {
        struct { int id; const char* options; } one = {id, options};
        return at<bool(__fastcall*)(void*, void*, void*)>(0x404bbcb0)(teleporter, nullptr, &one);
    };
    check(event(0x13d, "-100") && !teleported, "nobody marked yet");
    drawn = 0.5f, check(event(0x13c, "1 0 0 ghost_teleport") && effect == "far ghost_teleport1", "the farther player is the likelier");
    check(event(0x13d, "-100") && teleported == 1 && asked_behind == -100 && near_to(there.x, asked_near.x + 1), "goes to the player it marked");
    no_room = true, check(event(0x13d, "-100") && teleported == 1, "no room there"), no_room = false;
    drawn = 0.9f, effect.clear(), check(event(0x13c, "1 0 0 ghost_teleport") && effect == "near ghost_teleport1", "or the nearer one");
    effect.clear(), check(event(0x13c, "1 5000000 0 ghost_teleport") && effect.empty() && event(0x13d, "-100") && teleported == 1, "nobody that far");
    check(!event(0x7fff, ""), "other events go on");
    *at<void**>(0x40d6ee68) = random_before;

    static unsigned char any[0x700];
    struct { int id; const char* options; } stuck = {0x13b, "1"};
    engine_methods[41] = reinterpret_cast<void*>(tell_everybody);
    at<void(__fastcall*)(void*, void*, void*)>(0x400e72d0)(any, nullptr, &stuck);
    check(was_told("force_ignore_stuck_solve_velocity 1"), "nobody is pushed away");
}
