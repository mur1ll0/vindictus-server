// The box of a monster by its variation (collision_box.cpp). Follows goblin_bomber.h, whose goblin it borrows the class of.
#pragma once
#include <csetjmp>

namespace box {
struct Size { Vec low, high; };
static std::vector<Size> sizes;
static Vec hull_low = {-40, -40, 0}, hull_high = {40, 40, 100};
static std::jmp_buf enough;
static const Vec* __fastcall low(void*, void*) { return sizes.empty() ? &hull_low : &sizes.back().low; }
static const Vec* __fastcall high(void*, void*) { return sizes.empty() ? &hull_high : &sizes.back().high; }
static const Vec* __cdecl low_of(int) { return &hull_low; }
static const Vec* __cdecl high_of(int) { return &hull_high; }
static void __cdecl set_size(void*, const Vec* from, const Vec* to) { sizes.push_back({*from, *to}); }
static void __fastcall solid(void*, void*, int) { std::longjmp(enough, 1); }  // The rest of the preparation needs a map
static bool is(const Size& one, Vec from, Vec to) { return !std::memcmp(&one.low, &from, sizeof(from)) && !std::memcmp(&one.high, &to, sizeof(to)); }
}  // namespace box

static void collision_box() {
    using namespace box;
    entities += 100;
    unsigned char* npc = create("npc_goblin");
    entities -= 101;
    if (!npc) return;
    place(npc, 65, {}), --placed;
    const StandIn answers[] = {
        {0x403acae0, reinterpret_cast<void*>(nothing_4)}, {0x4007a330, reinterpret_cast<void*>(low_of)}, {0x4007a340, reinterpret_cast<void*>(high_of)},
        {0x402f84e0, reinterpret_cast<void*>(set_size)}, {0x40136190, reinterpret_cast<void*>(solid)},
    };
    StandIns kept(answers);
    static void* collision[] = {nullptr, reinterpret_cast<void*>(low), reinterpret_cast<void*>(high)};
    *reinterpret_cast<void***>(npc + 0x104) = collision;
    static unsigned char keys[0x40];
    at<void*(__fastcall*)(void*, void*)>(0x403e4ed0)(keys, nullptr);
    const auto key = [&](const char* name, const char* value) { return at<bool(__fastcall*)(void*, void*, void*, const char*, const char*)>(0x403e4c30)(keys, nullptr, npc, name, value); };
    const auto prepare = [&] {
        sizes.clear();
        if (!setjmp(enough)) at<void(__fastcall*)(void*, void*)>(0x403db3a0)(npc, nullptr);
        return sizes.empty() ? Size{} : sizes.back();
    };
    check(is(prepare(), hull_low, hull_high) && sizes.size() == 1, "the box of the hull");
    check(key("collision_bbox_min", "0 0 0") && key("collision_bbox_max", ""), "the keys are known");
    check(is(prepare(), hull_low, hull_high) && sizes.size() == 1, "empty ones change nothing");
    key("collision_bbox_min", "-170 -250 10"), key("collision_bbox_max", "170 250 200");
    check(is(prepare(), {-170, -250, 10}, {170, 250, 200}), "the box of Rupacitus");
    sizes.clear(), at<void(__fastcall*)(void*, void*, bool)>(0x4002a790)(npc, nullptr, true);
    check(sizes.size() == 1 && is(sizes[0], hull_low, hull_high), "a change of hull later is of the hull, as in the NA");
}
