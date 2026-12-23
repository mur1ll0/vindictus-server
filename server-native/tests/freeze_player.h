// The status effect that holds a player in ice, made by its name and played on a player. Part of entities.cpp.
#pragma once
#include <string>

namespace frozen {
static std::string happened;
static float number_of(const char* name) { return !std::strcmp(name, "input_count") ? 2.0f : 0.0f; }
static double __fastcall number(void*, void*, const char* name, float) { return number_of(name); }
static const char* stone = "";
static const char* __fastcall text(void*, void*, const char* name, const char* other) { return !std::strcmp(name, "matType") ? stone : other; }
static void* __fastcall player_of(void*, void*, int) { return the_player; }
static void* held_weapon;
static void* __fastcall weapon(void*, void*) { return held_weapon; }
static void* __fastcall none(void*, void*) { return nullptr; }
static void __fastcall keys(void*, void*, bool off) { happened += off ? "keys off;" : "keys on;"; }
static void __fastcall move(void*, void*, bool on) { happened += on ? "walks;" : "stands;"; }
static void __fastcall look(void* binding, void*, int which) { happened += "weapon " + std::to_string(which) + (binding == static_cast<char*>(held_weapon) + 0x7d4 ? ";" : " elsewhere;"); }
static int strongest;
static bool __fastcall invincible(void*, void*, int level) { return level <= strongest; }
}  // namespace frozen

static void freeze_player() {
    using namespace frozen;
    // Names of the effects and what makes each one.
    void*(__cdecl* make)() = nullptr;
    auto* nodes = *at<unsigned char**>(0x40e1a834);
    for (int i = 0; nodes && i < *at<int*>(0x40e1a838); ++i) {
        const char* name = *reinterpret_cast<const char**>(nodes + i * 0x1c + 8);
        if (name && !std::strcmp(name, "freeze_player")) make = *reinterpret_cast<void*(__cdecl**)()>(nodes + i * 0x1c + 0x18);
    }
    check(make != nullptr, "effect freeze_player");
    if (!make) return;
    auto* player = static_cast<unsigned char*>(the_player);
    static unsigned char arm[0x900], target[0x80];
    held_weapon = arm;
    answer(0x404f5930, reinterpret_cast<void*>(player_of)), answer(0x404f6ac0, reinterpret_cast<void*>(frozen::number)), answer(0x404f5c50, reinterpret_cast<void*>(frozen::text));
    answer(0x40531530, reinterpret_cast<void*>(weapon)), answer(0x4053a1d0, reinterpret_cast<void*>(none)), answer(0x405511d0, reinterpret_cast<void*>(keys)), answer(0x40746370, reinterpret_cast<void*>(look));
    ours(player, 442, reinterpret_cast<void*>(frozen::move)), ours(player, 387, reinterpret_cast<void*>(invincible));
    engine_methods[41] = reinterpret_cast<void*>(tell_everybody), answer(0x402f9b80, reinterpret_cast<void*>(only_player));
    *reinterpret_cast<int*>(globals + 0x14) = 4;
    int& left = *reinterpret_cast<int*>(player + 0x2a08);
    unsigned& pressed = *reinterpret_cast<unsigned*>(player + 0xe5c);
    pressed = *reinterpret_cast<unsigned*>(player + 0xe54) = 0;

    auto* effect = static_cast<unsigned char*>(make());
    *reinterpret_cast<void**>(effect + 4) = target;
    auto play = [&](int slot) { happened.clear(), target[0x6c] = 0, method<void(__fastcall*)(void*, void*)>(effect, slot)(effect, nullptr); };
    play(1);
    check(left == 2 && happened == "keys off;stands;weapon 4;" && was_told("cc_player_look 1 4") && !target[0x6c], "held in ice");
    play(2), check(left == 2, "no key pressed");
    pressed = 0x40, play(2), check(left == 1 && !target[0x6c], "one key less");
    play(2), check(left == -1 && target[0x6c], "leaves by the keys");
    play(3), check(happened == "keys on;walks;weapon 0;" && was_told("cc_player_look 1 0"), "as before");
    stone = "2", play(1), check(happened == "keys off;stands;weapon 3;" && was_told("cc_player_look 1 3"), "held in stone");
    strongest = 1, play(1), check(happened.empty() && target[0x6c], "not while invincible");
    pressed = 0, left = -1, play(2), check(!target[0x6c], "nothing left to press");
    method<void*(__fastcall*)(void*, void*, int)>(effect, 0)(effect, nullptr, 1);
}
