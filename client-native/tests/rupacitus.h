// Rupacitus in the patched client: his network class, the gauge of his bubbles, the water that falls from an edge of the arena
// and the point the duel looks at. Part of classes.cpp.
#pragma once

namespace serpent {
static std::vector<std::string> told;
static bool gauge_shown;
static void __fastcall call_window(void*, void*, const char* function, const unsigned char* values, int count, void*) {
    std::string text = function;
    for (int i = 0; i < count; ++i) text += " " + std::to_string(int(*reinterpret_cast<const double*>(values + i * 0x20 + 8))) + (*reinterpret_cast<const int*>(values + i * 0x20) == 3 ? "" : "?");
    told.push_back(text);
}
static void __fastcall show_window(void*, void*, const char* name, bool shown) { gauge_shown = shown, told.push_back(std::string(name) + (shown ? " on" : " off")); }
static bool __fastcall is_shown(void*, void*, const char* name) { return gauge_shown && !std::strcmp(name, "BossBubbleGauge"); }
static void** window_table;
static void* __cdecl windows() { return &window_table; }

static int made_as, made_serial, gone;
static void* __fastcall built(void* self, void*) { return self; }
static void __fastcall initialized(void*, void*, int entity, int serial) { made_as = entity, made_serial = serial; }
static void* __fastcall destroyed(void* self, void*, int flags) { return gone += flags, self; }
static float stands[3];
static const float* __fastcall origin(void*, void*) { return stands; }
static void __fastcall base_event(void*, void*, const float* at, const float*, int event, const char* options) {
    told.push_back("base " + std::to_string(event) + " " + options + (at == stands ? "" : "?"));
}
static void __fastcall fighter_event(void*, void*, const float* at, const float*, int event, const char* options) {
    told.push_back(std::to_string(event) + " " + options + (at == stands ? "" : "?"));
}
static int head;
static int __fastcall bone_named(void*, void*, const char* name) { return !std::strcmp(name, "ValveBiped.Bip01_Head1") ? head : -2; }
static void __fastcall bone_place(void*, void*, int bone, float* place, float* angles) { place[0] = 1, place[1] = 2, place[2] = float(bone), angles[0] = angles[1] = angles[2] = 9; }
static float* __fastcall base_point(void*, void*, float* place) { return place[0] = place[1] = place[2] = 7, place; }
}  // namespace serpent

static int rupacitus(unsigned char* dll) {
    using namespace serpent;
    int wrong = 0;
    auto check = [&](bool right, const char* what) { if (!right) ++wrong, std::printf("rupacitus: %s\n", what); };
    auto run_with = [&](std::vector<std::string> words) { arguments = words, run(dll, words[0].c_str()); };
    std::vector<std::pair<unsigned, std::string>> before;
    const auto stand = [&](unsigned address, auto function) {
        before.push_back({address, std::string(reinterpret_cast<char*>(dll) + (address - 0x38000000), 5)});
        answer(address, reinterpret_cast<void*>(function));
    };

    // --- The class the server sends ---
    Class* found = nullptr;
    for (Class* c = *reinterpret_cast<Class**>(dll + 0xcd3710); c; c = c->next)
        if (!std::strcmp(c->name, "CNPC_Rupacitus")) found = c;
    if (!found) return std::printf("rupacitus: no network class\n"), 1;
    unsigned char* const props = found->table->props;
    const auto word = [&](int prop, int offset) { return *reinterpret_cast<int*>(props + prop * 0x3c + offset); };
    const auto name = [&](int prop) { return std::string(*reinterpret_cast<char**>(props + prop * 0x3c)); };
    check(!std::strcmp(found->table->name, "DT_NPC_Rupacitus") && found->table->count == 3 && name(0) == "baseclass" && name(1) == "m_areaAttackPos[0]" && name(2) == "m_areaAttackPos", "network table");
    check(!std::strcmp((*reinterpret_cast<Table**>(props + 0x28))->name, "DT_Heroes_AI_BaseActor"), "its base");
    check(word(1, 4) == 2 && word(1, 0x2c) == 0x1b40 && word(2, 4) == 4 && word(2, 0x34) == 4 && word(2, 0x30) == 12, "four vectors");

    stand(0x38740310, built), stand(0x38740b30, destroyed), stand(0x3873fdb0, base_event), stand(0x38050b80, fighter_event);
    stand(0x380231b0, bone_named), stand(0x38023220, bone_place), stand(0x387382e0, base_point), stand(0x385f7ef0, serpent::windows);
    void** const base = reinterpret_cast<void**>(dll + 0xbce624);
    stand(unsigned(static_cast<unsigned char*>(base[37]) - dll) + 0x38000000, initialized);
    static void* methods[16];
    window_table = methods;
    methods[4] = reinterpret_cast<void*>(serpent::call_window), methods[8] = reinterpret_cast<void*>(serpent::show_window), methods[9] = reinterpret_cast<void*>(serpent::is_shown);

    auto* part = static_cast<unsigned char*>(reinterpret_cast<void*(__cdecl*)(int, int)>(found->create)(77, 5));
    if (!part) return std::printf("rupacitus: not made\n"), wrong + 1;
    auto* boss = part - 8;
    check(made_as == 77 && made_serial == 5 && method<Class*(__cdecl*)()>(part, 2)() == found, "made for the engine");
    check(!std::strcmp(method<const char*(__cdecl*)()>(boss, 13)(), "C_NPC_Rupacitus") && !std::strcmp(method<const char*(__cdecl*)()>(boss, 16)(), "C_NPC_Rupacitus"), "names");
    auto* const edges = reinterpret_cast<float(*)[3]>(boss + 0x1b40);
    check(!edges[0][0] && !edges[3][2], "it knows no edge until the server says them");
    const float places[4][3] = {{0, 936, 152}, {1032, -128, 144}, {0, -1168, 144}, {-1040, -128, 144}};
    for (int i = 0; i < 4; ++i) {  // As the engine takes each element of the array
        struct { const void* prop; float value[3]; int more[4]; } data = {props + 0x3c, {places[i][0], places[i][1], places[i][2]}, {}};
        reinterpret_cast<void(__cdecl*)(const void*, void*, void*)>(word(1, 0x20))(&data, boss, boss + word(1, 0x2c) + i * word(2, 0x30));
    }
    check(!std::memcmp(edges, places, sizeof(places)), "the edges the server says");

    // --- The water ---
    void* own[329];
    std::memcpy(own, *reinterpret_cast<void**>(boss), 328 * sizeof(void*));
    void* const table = *reinterpret_cast<void**>(boss);
    own[9] = reinterpret_cast<void*>(origin), *reinterpret_cast<void**>(boss) = own;
    constexpr const char* EVENT = "AE_RUPACITUS_SWIM_CREATE_ANIMATING_AREA_ATTACK";
    auto place_of = [&] { return reinterpret_cast<int(__fastcall*)(void*, void*, const char*)>(dll + 0x14fab0)(dll + 0xd3e154, nullptr, EVENT); };
    if (place_of() < 0) reinterpret_cast<int(__cdecl*)(const char*, int, unsigned)>(dll + 0xc0790)(EVENT, 0x2000, 0x11);  // Not in anim_events.h yet
    const int number = place_of() < 0 ? -1 : (*reinterpret_cast<int**>(dll + 0xd3e140))[place_of() * 3];
    check(number > 0x11a, "the event both DLLs know");
    const float angles[3] = {};
    auto event = [&](int which, const char* options) { method<void(__fastcall*)(void*, void*, const float*, const float*, int, const char*)>(boss, 200)(boss, nullptr, stands, angles, which, options); };
    const char* const turns[] = {"248 set_custom_angle 0 270 0", "248 set_custom_angle 0 180 0", "248 set_custom_angle 0 90 0", "248 set_custom_angle 0 0 0"};
    for (int i = 0; i < 4; ++i) {
        stands[0] = places[i][0] * 1.5f, stands[1] = places[i][1] * 1.5f, stands[2] = 0;
        told.clear(), event(number, "1 rupacitus_water_wall");
        check(told == std::vector<std::string>{"247 1 rupacitus_water_wall", turns[i]}, "the water falls from the nearest edge, to the inside");
    }
    told.clear(), event(0x6d, "x"), check(told == std::vector<std::string>{"base 109 x"}, "the other events are of the base");

    // --- The duel ---
    float point[3] = {};
    auto look = [&] { return method<float*(__fastcall*)(void*, void*, float*)>(boss, 325)(boss, nullptr, point); };
    head = 12, check(look() == point && point[0] == 1 && point[1] == 2 && point[2] == 62, "over his head");
    head = -1, check(look() == point && point[2] == 7, "without that bone, as the others");

    // --- The gauge ---
    told.clear();
    run_with({"bubble_gauge_visible", "1"}), run_with({"bubble_gauge_visible", "1"}), run_with({"bubble_gauge_init", "5"}), run_with({"bubble_gauge_init", "0"}), run_with({"bubble_gauge_init"});
    run_with({"bubble_gauge_reduce"}), run_with({"bubble_gauge_reduce", "1"}), run_with({"bubble_gauge_clear"}), run_with({"bubble_gauge_visible"}), run_with({"bubble_gauge_visible", "0"});
    check(told == std::vector<std::string>{"BossBubbleGauge on", "BossBubbleGauge.InitGauge 5", "BossBubbleGauge.ReduceGauge", "BossBubbleGauge.ClearGauge", "BossBubbleGauge off"}, "gauge of the bubbles");
    told.clear(), gauge_shown = true;
    *reinterpret_cast<void**>(boss) = table;
    method<void*(__fastcall*)(void*, void*, int)>(boss, 0)(boss, nullptr, 1);
    check(gone == 1 && told == std::vector<std::string>{"BossBubbleGauge off"}, "the gauge goes with him");

    for (auto one = before.rbegin(); one != before.rend(); ++one) std::memcpy(dll + (one->first - 0x38000000), one->second.data(), 5);
    return wrong;
}
