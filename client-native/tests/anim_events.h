// Events of the NA (include/anim_events.h) in either DLL: they are in its table, and those of the points of a weapon reach
// a weapon that writes down what it is told.
#pragma once
#include <cstdio>
#include <cstring>

namespace anim_events {
static char marks[128];
static void __fastcall enable_point(void*, void*, int point, const char* cone) { std::sprintf(marks + std::strlen(marks), "+%d%s", point, cone ? cone : ""); }
static void __fastcall disable_point(void*, void*, int point) { std::sprintf(marks + std::strlen(marks), "-%d", point); }

static int check(unsigned char* base, unsigned register_all, unsigned table, unsigned weapon_event, int enable) {
    int wrong = 0;
    reinterpret_cast<void(__cdecl*)()>(base + register_all)();
    const int* events = *reinterpret_cast<int**>(base + table);
    const int total = *reinterpret_cast<int*>(base + table + 12);
    for (int id : {0x130, 0x131, 0x132}) {
        int found = 0;
        for (int i = 0; i < total; ++i) found += events[i * 3] == id && events[i * 3 + 1] == 0x0d;
        wrong += found != 1;
    }
    int pulls = 0;
    for (int i = 0; i < total; ++i) pulls += events[i * 3] == 0x133 && events[i * 3 + 1] == 1;  // AE_ROPEDASH_MOVE_SCALE
    wrong += pulls != 1;
    static void* methods[600];
    methods[enable] = reinterpret_cast<void*>(enable_point), methods[enable + 1] = reinterpret_cast<void*>(disable_point);
    void* weapon[4] = {methods};
    struct { int id; const char* options; } on = {0x130, "0 1  2\t13"}, off = {0x131, " 3 4 "};
    const auto handle = reinterpret_cast<void(__fastcall*)(void*, void*, void*, void*)>(base + weapon_event);
    handle(weapon, nullptr, &on, nullptr), handle(weapon, nullptr, &off, nullptr);
    wrong += std::strcmp(marks, "+0+1+2+13-3-4") != 0;
    if (wrong) std::printf("animation events of the NA: %d wrong (%s)\n", wrong, marks);
    return wrong;
}
}  // namespace anim_events
