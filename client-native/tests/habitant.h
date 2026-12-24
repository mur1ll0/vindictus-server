// The battle of the Abomination in the patched client: gauge, minigame, camera and key hint. Part of classes.cpp.
#pragma once
#include "../include/minigame_panel.h"

static std::vector<std::string> windows_said;
static bool window_shown;
static void __fastcall call_window(void*, void*, const char* function, const unsigned char* values, int count, void*) {
    std::string text = function;
    for (int i = 0; i < count; ++i) text += " " + std::to_string(int(*reinterpret_cast<const double*>(values + i * 0x20 + 8))) + (*reinterpret_cast<const int*>(values + i * 0x20) == 3 ? "" : "?");
    windows_said.push_back(text);
}
static void __fastcall show_window(void*, void*, const char* name, bool shown) { window_shown = shown, windows_said.push_back(name); }
static bool __fastcall is_window_shown(void*, void*, const char*) { return window_shown; }
static void** fake_windows;
static void* __cdecl windows() { return &fake_windows; }

static void* boss;
static int boss_handle = 0x1234;
static void* __cdecl boss_at(int entity) { return entity == 7 ? boss : nullptr; }
static int* __fastcall handle_of(void*, void*) { return &boss_handle; }
static int __fastcall attachment(void*, void*, const char* name) { return !std::strcmp(name, "Attachment_Hang_02_Cam") ? 3 : !std::strcmp(name, "Attachment_Hang_02_Target") ? 4 : 0; }
static bool __fastcall attachment_place(void*, void*, int which, float* place, float* angles) {
    place[0] = which == 4 ? 100.0f : 0.0f, place[1] = which == 4 ? 100.0f : 0.0f, place[2] = 50, angles[0] = angles[1] = angles[2] = 7;
    return true;
}
static int camera_kind;
static void* looked_at;
static void** fake_camera;
static void* __cdecl camera_manager() { return &fake_camera; }
static void __fastcall camera_begins(void*, void*, int kind, int) { camera_kind = kind; }
static void __fastcall camera_ends(void*, void*, int kind, float) { camera_kind = -kind; }
static void** __fastcall camera_in_use(void*, void*, void** camera) { return *camera = &fake_camera, camera; }
static void __fastcall look_at(void*, void*, void* entity) { looked_at = entity; }
struct SeenView { float at[9]; };
static float view_set[9];
static void __fastcall set_view(void*, void*, SeenView view) { std::memcpy(view_set, view.at, sizeof(view_set)); }
static float* __fastcall player_eyes(void*, void*, float* place) { return place[0] = 0, place[1] = -300, place[2] = 60, place; }
static int __fastcall kind_of_camera(void*, void*) { return 1; }

static void* __fastcall itself(void* self, void*, void*, const char*) { return self; }
static void* __fastcall itself_1(void* self, void*, const char*) { return self; }
static void* __fastcall itself_0(void* self, void*) { return self; }
static void __fastcall bounds(void*, void*, int, int, int, int) {}
static int __cdecl wide() { return 1600; }
static int __cdecl tall() { return 1024; }
static void** fake_vgui;
static void* __cdecl vgui() { return &fake_vgui; }
static std::wstring drawn;
static int drawn_at[2], drawn_from[2];
static void __fastcall take_float(void*, void*, float) {}
static void __fastcall take_place(void*, void*, int x, int y) { drawn_at[0] = x, drawn_at[1] = y; }
static void __fastcall take_font(void*, void*, unsigned, int) {}
static const wchar_t* __fastcall text_of(void*, void*, const char* name) { return !std::strcmp(name, "#GameUI_Heroes_Pestis_Minigame") ? L"Combo" : L"Click"; }
static const wchar_t* __fastcall key_text(void*, void*, unsigned buttons, unsigned) { return buttons == 0x20 ? L"E" : nullptr; }
static void __fastcall draw_icon(void*, void*, int, int, int, int u, int v, int, int) { drawn_from[0] = u, drawn_from[1] = v; }
static void __fastcall draw_text(void*, void*, unsigned, const wchar_t* text, int, unsigned, unsigned, int, int) { drawn = text; }
static const char* __cdecl button_command(unsigned, unsigned) { return "+use"; }
static int __fastcall key_code(void*, void*, const char*) { return 15; }
static const char* key_name_now = "e";
static const char* __fastcall key_name(void*, void*, int) { return key_name_now; }

static int habitant(unsigned char* dll) {
    int wrong = 0;
    auto check = [&](bool right, const char* what) { if (!right) ++wrong, std::printf("habitant: %s\n", what); };
    auto run_with = [&](std::vector<std::string> words) { arguments = words, run(dll, words[0].c_str()); };

    static void* window_methods[16];
    fake_windows = window_methods;
    window_methods[4] = reinterpret_cast<void*>(call_window), window_methods[8] = reinterpret_cast<void*>(show_window), window_methods[9] = reinterpret_cast<void*>(is_window_shown);
    answer(0x385f7ef0, reinterpret_cast<void*>(windows));
    run_with({"cocoon_gauge_visible", "1"}), run_with({"cocoon_gauge_visible", "1"}), run_with({"cocoon_gauge_alpha", "2", "3"});
    run_with({"cocoon_gauge_update", "7000", "8000"}), run_with({"cocoon_gauge_visible", "0"}), run_with({"cocoon_gauge_update", "7"});
    check(windows_said == std::vector<std::string>{"CocoonGauge.alphaUpdate 1 1", "CocoonGauge", "CocoonGauge.alphaUpdate 1 1", "CocoonGauge.alphaUpdate 2 3",
                                                   "CocoonGauge.updateHealthInfo 7000 8000 1", "CocoonGauge"} && !window_shown, "gauge");

    using Listener = void(__cdecl*)(unsigned, unsigned);
    auto*& listeners = *reinterpret_cast<Listener**>(dll + 0xe1c0e4);
    int& listening = *reinterpret_cast<int*>(dll + 0xe1c0f0);
    static Listener room[4];
    listeners = room, *reinterpret_cast<int*>(dll + 0xe1c0e8) = 4;
    said.clear();
    run_with({"cc_habitant_minigame_start"}), run_with({"cc_habitant_minigame_start"});
    check(listening == 1 && room[0], "hears the keys once");
    for (unsigned buttons : {0u, 0x20u, 0x20u, 0u, 0u, 0x21u, 1u}) if (room[0]) room[0](buttons, 0);
    check(said == std::vector<std::string>{"habitant_key_input", "habitant_key_input"}, "each key let go");
    run_with({"cc_habitant_minigame_end"}), check(listening == 0, "hears them no more");
    said.clear(), run_with({"cc_pestis_disable_input_start"});
    for (unsigned buttons : {0u, 0x20u, 0u}) if (room[0]) room[0](buttons, 0);
    check(listening == 1 && said == std::vector<std::string>{"pestis_key_input"}, "the keys of who the infected giant holds");
    run_with({"cc_pestis_disable_input_finish"}), check(listening == 0, "until it lets go");

    static void *boss_methods[8], *drawn_methods[64], *camera_methods[32];
    static void* entity[4] = {boss_methods, drawn_methods};
    boss = entity, fake_camera = camera_methods;
    boss_methods[2] = reinterpret_cast<void*>(handle_of), drawn_methods[35] = reinterpret_cast<void*>(attachment), drawn_methods[37] = reinterpret_cast<void*>(attachment_place);
    camera_methods[18] = reinterpret_cast<void*>(look_at), camera_methods[21] = reinterpret_cast<void*>(nothing);
    answer(0x38054ef0, reinterpret_cast<void*>(boss_at)), answer(0x38557220, reinterpret_cast<void*>(camera_manager)), answer(0x385546c0, reinterpret_cast<void*>(camera_begins));
    answer(0x38557fa0, reinterpret_cast<void*>(camera_ends)), answer(0x385546a0, reinterpret_cast<void*>(camera_in_use)), answer(0x385542b0, reinterpret_cast<void*>(camera_in_use));
    camera_methods[6] = reinterpret_cast<void*>(place);  // Kind of the camera in use, for what the step did before.
    float view[9] = {1, 2, 3, 4, 5, 6, 60, 200, 0};
    auto step = [&] { reinterpret_cast<void(__fastcall*)(void*, void*, float*)>(dll + 0x555360)(&fake_camera, nullptr, view); };
    step(), check(view[0] == 1 && view[4] == 5, "the camera is left alone");
    run_with({"cl_habitant_cam_on", "Attachment_Hang_02"}), step();
    check(camera_kind == 3 && looked_at == boss, "camera of the boss");
    check(view[0] == 0 && view[2] == 50 && view[4] > 44.9f && view[4] < 45.1f && view[6] == 60, "between the two points");
    boss_handle = 0x9999, view[0] = 1, step(), check(view[0] == 1, "the boss is gone");
    boss_handle = 0x1234, run_with({"cl_habitant_cam_off"}), step(), check(camera_kind == -3 && view[0] == 1, "camera given back");

    // The camera by the player, of the events of the Dullahan.
    static void* camera_player_methods[180];
    static void* someone[2] = {camera_player_methods};
    static float camera_globals[16];
    void *player_before = rope_player, *globals_before = *reinterpret_cast<void**>(dll + 0xc8f09c);
    rope_player = someone, *reinterpret_cast<void**>(dll + 0xc8f09c) = camera_globals;
    camera_player_methods[171] = reinterpret_cast<void*>(player_eyes);
    camera_methods[3] = reinterpret_cast<void*>(set_view), camera_methods[6] = reinterpret_cast<void*>(kind_of_camera);
    auto event = [&](int id, const char* options) {
        reinterpret_cast<void(__fastcall*)(void*, void*, const void*, const void*, int, const char*)>(dll + 0x45580)(entity, nullptr, nullptr, nullptr, id, options);
    };
    auto frame = [&](float now) {
        const float normal[9] = {0, -400, 60, 0, 170, 0, 60, 200, 0};
        camera_globals[3] = now, std::memcpy(view, normal, sizeof(view)), step();
    };
    auto near_to = [](float a, float b) { return a - b < 0.1f && b - a < 0.1f; };
    frame(10), event(0x139, "1.5 0 -250 -250"), frame(10.75f), check(camera_kind == -3 && near_to(view[1], -400), "a word less");
    event(0x139, "1.5 0 -250 -250 -480"), frame(10.75f), check(camera_kind == 3 && looked_at == boss && near_to(view[1], -400) && near_to(view[4], 170), "starts where the camera was");
    frame(11.5f), check(near_to(view[1], -475) && near_to(view[4], 130), "half way");
    frame(20), check(near_to(view[0], 0) && near_to(view[1], -550) && near_to(view[2], 60) && near_to(view[4], 90), "behind the player, looking at the monster");
    event(0x13a, "2 1"), check(camera_kind == -3 && near_to(view_set[4], 90), "the player goes on looking there");
    frame(21), check(near_to(view[1], -475), "half way back"), frame(22), check(near_to(view[1], -400), "back");
    event(0x13a, "2 1"), event(0x139, "0 30 -100 0 400"), frame(23), check(near_to(view[0], 30) && near_to(view[1], -500), "no nearer than the least distance");
    boss_handle = 0x9999, frame(24), check(camera_kind == -3, "the monster is gone"), boss_handle = 0x1234, frame(30), check(near_to(view[1], -400), "back again");
    rope_player = player_before, *reinterpret_cast<void**>(dll + 0xc8f09c) = globals_before;

    // The key hint.
    static void* vgui_methods[256];
    fake_vgui = vgui_methods;
    vgui_methods[105] = reinterpret_cast<void*>(take_float), vgui_methods[20] = reinterpret_cast<void*>(take_place);
    answer(0x38998a90, reinterpret_cast<void*>(itself)), answer(0x380da2a0, reinterpret_cast<void*>(itself_1)), answer(0x38983170, reinterpret_cast<void*>(bounds));
    answer(0x3809f1c0, reinterpret_cast<void*>(wide)), answer(0x3809f1a0, reinterpret_cast<void*>(tall)), answer(0x389a0090, reinterpret_cast<void*>(vgui));
    static void *helper_methods[32], *language_methods[8], *mode_methods[16], *keys_methods[16];
    static void **helper = helper_methods, **language = language_methods, **mode = mode_methods, **keys = keys_methods;
    answer(0x38584b10, reinterpret_cast<void*>(+[]() -> void* { return &helper; })), answer(0x389a00e0, reinterpret_cast<void*>(+[]() -> void* { return &language; }));
    helper_methods[0] = reinterpret_cast<void*>(take_font), helper_methods[3] = reinterpret_cast<void*>(draw_text), helper_methods[8] = reinterpret_cast<void*>(key_text), helper_methods[16] = reinterpret_cast<void*>(draw_icon);
    language_methods[3] = reinterpret_cast<void*>(text_of), mode_methods[8] = reinterpret_cast<void*>(itself_0);
    keys_methods[3] = reinterpret_cast<void*>(key_name), keys_methods[11] = reinterpret_cast<void*>(key_code);
    *reinterpret_cast<void**>(dll + 0xdf7b40) = &mode, *reinterpret_cast<void**>(dll + 0xcd2f5c) = &keys;
    answer(0x381eb0b0, reinterpret_cast<void*>(button_command));
    static unsigned char globals[0x40], draw_panels[0x40];
    void* const clock_before = *reinterpret_cast<void**>(dll + 0xc8f09c);
    *reinterpret_cast<void**>(dll + 0xc8f09c) = globals, *reinterpret_cast<void**>(dll + 0xe67310) = draw_panels, draw_panels[0x2c] = 1;
    float& now = *reinterpret_cast<float*>(globals + 0x0c);
    for (int address : {0x983510, 0x988370, 0x9883c0, 0x988350, 0x985730, 0x985660}) answer(0x38000000 + address, reinterpret_cast<void*>(nothing_1));

    struct Helper { Helper* next; unsigned char*(__cdecl* create)(); int depth; };
    std::vector<minigame::Panel*> panels;
    static bool dead;
    auto** player_methods = *static_cast<void***>(rope_player);
    player_methods[132] = reinterpret_cast<void*>(static_cast<bool(__fastcall*)(void*, void*)>([](void*, void*) { return dead; }));
    for (Helper* h = *reinterpret_cast<Helper**>(dll + 0xd3f7f0); h; h = h->next)
        if (h->depth == 0x56 && reinterpret_cast<unsigned char*>(h->create) > dll + 0x1000000) panels.push_back(reinterpret_cast<minigame::Panel*>(h->create() - 0xbc));
    if (panels.size() != 1) return std::printf("habitant: %d panels\n", int(panels.size())), wrong + 1;
    auto* panel = panels[0];
    auto shown = [&] { return method<bool(__fastcall*)(void*, void*)>(panel->base + 0xbc, 11)(panel->base + 0xbc, nullptr); };
    auto think = [&] { method<void(__fastcall*)(void*, void*)>(panel, 94)(panel, nullptr); };
    auto paint = [&] { method<void(__fastcall*)(void*, void*)>(panel, 121)(panel, nullptr); };
    now = 10, check(!shown(), "no hint at first");
    run_with({"cc_pestis_minigame_ui", "1"}), think(), paint();
    check(shown() && panel->alpha < 0.5f && drawn == L"ECombo" && drawn_at[0] == 800 - 190 + 57 && drawn_at[1] == 512 + 60 + 180 + 55 && !drawn_from[0] && !drawn_from[1], "hint to hit the key");
    now = 10.3f, key_name_now = "MOUSE1", think(), paint();
    check(drawn_from[0] == 50 && drawn_from[1] == 50 && !panel->appearing, "the drawing turns, and the one of the mouse");
    run_with({"cc_pestis_minigame_ui", "1", "0"}), paint(), check(drawn == L"EClick", "hint to press it once");
    run_with({"cc_pestis_minigame_ui", "0"}), now = 10.4f, think(), check(shown(), "still going away");
    now = 10.6f, think(), check(!shown(), "gone");
    // The clock is the one the game itself moves: CHeroesClient::Init keeps in it the global variables the engine gives.
    now = 20, run_with({"cc_pestis_minigame_ui", "1", "0"}), check(panel->appeared == 20, "the hint has the time of the game");
    run_with({"cc_pestis_minigame_ui", "0"}), now = 20.3f, think(), check(!shown() && !panel->vanishing, "goes away by the time of the game");
    dead = true, run_with({"cc_pestis_minigame_ui", "1"}), check(!shown(), "not for who is dead");
    *reinterpret_cast<void**>(dll + 0xc8f09c) = clock_before;
    std::printf("abomination: %d calls to the gauge, camera %d, hint \"%ls\"\n", int(windows_said.size()), camera_kind, drawn.c_str());
    return wrong;
}
