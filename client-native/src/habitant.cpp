// What the server asks of the client in the battle of the Abomination (NA client 181591f60 to 181592870): the gauge of
// the cocoon, the camera of who is hung and the key of the minigame. The key hint is in minigame_panel.cpp.
#include "../include/engine169.h"
#include "../include/entity_camera.h"

CLIENT(385f7ef0, void*, __cdecl, (void));                          // Scaleform windows (HeroesFxManager)
CLIENT(381ee2a0, void, __cdecl, (void* listener));                 // Adds who hears the buttons of the player
CLIENT(381edf00, void, __cdecl, (void* listener));                 // Takes it away

namespace {
using client::method;

constexpr const char* WINDOW = "CocoonGauge";
constexpr int CALL = 4, SHOW = 8, IS_SHOWN = 9;                     // Of the windows
constexpr unsigned USE = 1 << 5;

struct Value {
    int type, unused;
    double number;
    int text[4];
};
static_assert(sizeof(Value) == 0x20);

template <int Count>
void call(const char* function, const int (&numbers)[Count]) {
    constexpr int NUMBER = 3;
    Value values[Count];
    for (int i = 0; i < Count; ++i) values[i] = {NUMBER, 0, static_cast<double>(numbers[i]), {}};
    void* windows = client_385f7ef0();
    method<void(__fastcall*)(void*, void*, const char*, const Value*, int, void*)>(windows, CALL)(windows, nullptr, function, values, Count, nullptr);
}

void __cdecl gauge_visible() {
    if (engine::argument_count() != 2) return;
    const bool wanted = engine::number(1) != 0;
    if (wanted) call("CocoonGauge.alphaUpdate", {1, 1});
    void* windows = client_385f7ef0();
    if (method<bool(__fastcall*)(void*, void*, const char*)>(windows, IS_SHOWN)(windows, nullptr, WINDOW) != wanted)
        method<void(__fastcall*)(void*, void*, const char*, bool)>(windows, SHOW)(windows, nullptr, WINDOW, wanted);
}
void __cdecl gauge_update() {
    if (engine::argument_count() == 3) call("CocoonGauge.updateHealthInfo", {engine::number(1), engine::number(2), 1});
}
void __cdecl gauge_alpha() {
    if (engine::argument_count() == 3) call("CocoonGauge.alphaUpdate", {engine::number(1), engine::number(2)});
}

// Each time the player lets the key go counts, for the monster that holds the player.
bool pressed;
const char* counter;
void __cdecl on_buttons(unsigned buttons, unsigned) {
    if (buttons & USE) {
        pressed = true;
    } else if (pressed) {
        engine::ask_server(counter);
        pressed = false;
    }
}
void listen(const char* command) {
    counter = command;
    pressed = false;
    client_381ee2a0(reinterpret_cast<void*>(on_buttons));
}
void __cdecl minigame_start() { listen("habitant_key_input"); }
void __cdecl pestis_start() { listen("pestis_key_input"); }  // server-native/src/morbus.cpp
void __cdecl minigame_end() { client_381edf00(reinterpret_cast<void*>(on_buttons)); }

void __cdecl camera_on() {
    if (engine::argument_count() != 2) return;
    const auto add = [](char* text, const char* place, const char* ending) {
        int used = 0;
        for (; *place && used < 40; ++place) text[used++] = *place;
        for (; *ending; ++ending) text[used++] = *ending;
        text[used] = 0;
    };
    char from[48], to[48];
    add(from, engine::word(1), "_Cam"), add(to, engine::word(1), "_Target");
    // The NA looks for its own class; only this monster has these points.
    entity_camera::follow(entity_camera::find(from), from, to);
}
void __cdecl camera_off() { entity_camera::leave(); }

constexpr engine::Command LIST[] = {
    {"cocoon_gauge_visible", gauge_visible}, {"cocoon_gauge_update", gauge_update}, {"cocoon_gauge_alpha", gauge_alpha},
    {"cc_habitant_minigame_start", minigame_start}, {"cc_habitant_minigame_end", minigame_end},
    {"cc_pestis_disable_input_start", pestis_start}, {"cc_pestis_disable_input_finish", minigame_end},
    {"cl_habitant_cam_on", camera_on}, {"cl_habitant_cam_off", camera_off},
};
engine::Commands<sizeof(LIST) / sizeof(LIST[0])> commands;
}  // namespace

// Entry of the global constructors that registers cc_display_overkill.
CLIENT(38aae760, void, __cdecl, (void));
SLOT(38add9d8, void, __cdecl, (void)) {
    client_38aae760();
    commands.add(LIST);
}
