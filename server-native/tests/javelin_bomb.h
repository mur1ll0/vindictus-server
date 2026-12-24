// The javelin with a bomb: its name decides the model, the speed, the camera and the explosion. Follows bubble_prison.h.
#pragma once

namespace boom {
static std::string happened;
static int many;
static void __fastcall any_number(void*, void*, bool on) { many = on; }
static void* __cdecl effect(void** made, const char* name, void* on, const Vec* where, bool) { return *made = nullptr, happened += std::string(name) + (where == nullptr || !on ? "?" : ";"), made; }
static void __fastcall sound(void*, void*, const char* name, float, float*) { happened += std::string(name) + ";"; }
static void __fastcall seen(void*, void*, const void* entity) { happened += entity ? "camera;" : "back;"; }
}  // namespace boom

static void javelin_bomb() {
    using namespace boom;
    const StandIn answers[] = {
        {0x405b1500, reinterpret_cast<void*>(nothing)}, {0x4073d8d0, reinterpret_cast<void*>(nothing_c)}, {0x4073d900, reinterpret_cast<void*>(boom::effect)},
        {0x40758f60, reinterpret_cast<void*>(boom::sound)}, {0x40541670, reinterpret_cast<void*>(seen)}, {0x4001ab40, reinterpret_cast<void*>(nothing_4)},
        {0x40114940, reinterpret_cast<void*>(nothing_c)}, {0x40756d10, reinterpret_cast<void*>(nothing_c)},
    };
    StandIns kept(answers);
    unsigned char* javelin = create("javelin");
    if (!javelin) return;
    static void* methods[354];  // The table of the DLL cannot be written. What comes before it is the type
    std::memcpy(methods, *reinterpret_cast<void***>(javelin) - 1, sizeof(methods)), *reinterpret_cast<void**>(javelin) = methods + 1;
    ours(javelin, 337, reinterpret_cast<void*>(any_number)), ours(javelin, 18, reinterpret_cast<void*>(position_of));
    placed = 0, place(javelin, 41, {5, 6, 7});
    const auto named = [&](const char* item) {
        *reinterpret_cast<int*>(javelin + 0x9c4) = 0, *reinterpret_cast<float*>(javelin + 0x9c8) = 0, many = -1;
        at<void*(__fastcall*)(void*, void*, const char*)>(0x408bcfe0)(javelin + 0x980, nullptr, item);
        method<void(__fastcall*)(void*, void*)>(javelin, 26)(javelin, nullptr);
        return *reinterpret_cast<int*>(javelin + 0x9c4);
    };
    const auto model = [&] { const char* name = ""; method<const char**(__fastcall*)(void*, void*, const char**)>(javelin, 7)(javelin, nullptr, &name); return std::string(name); };
    const auto ordinary = [&] { return at<bool(__fastcall*)(void*, void*)>(0x405b2080)(javelin, nullptr); };
    const auto camera = [&](void* on) { return happened.clear(), at<void(__fastcall*)(void*, void*, void*)>(0x40824240)(the_player, nullptr, on), happened; };
    const auto hit = [&] { return happened.clear(), method<void(__fastcall*)(void*, void*, void*, void*)>(javelin, 342)(javelin, nullptr, nullptr, nullptr), happened; };

    check(named("javelin") == 0 && model() == "models/weapon/_subweapon/javelin.mdl" && ordinary() && camera(javelin) == "camera;" && hit().empty(), "the ordinary javelin is as before");
    check(named("javelin_large") == 4 && many == 0 && model() == "models/weapon/_subweapon/javelin_raft.mdl" && !ordinary(), "and so is the large one");
    check(named("javelin_bomb") == 5 && many == 1 && *reinterpret_cast<float*>(javelin + 0x9c8) == 1500 && model() == "models/weapon/_subweapon/javelin_boom.mdl", "the one with a bomb");
    check(!ordinary() && camera(javelin).empty() && camera(nullptr) == "back;", "the camera stays with the player");
    check(hit() == "effects/monster/S3_rupacitus/javelin_boom_hit.efx;Player.StickyBomb.Explode;", "it explodes where it hits");

    auto* kinds = at<unsigned char*(__cdecl*)()>(0x40740320)();
    const int kind = at<int(__fastcall*)(void*, void*, const char*)>(0x400c9720)(kinds, nullptr, "AMMO_TYPE_JAVELIN");
    const int& most = *reinterpret_cast<int*>(kinds + kind * 0x34 + 0x2c);
    run_command("ammo_javelin_change_infinite"), check(kind > 0 && most == -2, "javelins that never end");
    run_command("ammo_javelin_change_original"), check(most == 10, "ten javelins again");
}
