// CHeroesHudPestisMinigameUI of the NA client (1813acde0 to 1813adc60): the key to press, or to hit many times, near the
// centre of the screen. The command cc_pestis_minigame_ui turns it on and off. The panels of the 1.69 have the same
// virtual slots; this one stands on the panel of the last blows, whose own fields it leaves empty.
#include "../include/engine169.h"
#include "../include/minigame_panel.h"
#include "../include/network169.h"

CLIENT(38998a90, void*, __fastcall, (void* self, void*, void* parent, const char* name));  // vgui::Panel: constructor
CLIENT(380da2a0, void*, __fastcall, (void* self, void*, const char* name));                // CHudElement: constructor
CLIENT(38995bd0, void, __fastcall, (void* self, void*, void* scheme));                     // vgui::Panel::ApplySchemeSettings
CLIENT(38983170, void, __fastcall, (void* self, void*, int x, int y, int wide, int tall)); // SetBounds
CLIENT(380e2470, void, __fastcall, (void* self, void*, void* create, int depth));          // CHudElementHelper
CLIENT(380fa0c0, void*, __cdecl, (unsigned bytes));                                        // operator new
CLIENT(3809f1c0, int, __cdecl, (void));                                                    // Width and height of the screen
CLIENT(3809f1a0, int, __cdecl, (void));
CLIENT(389a0090, void*, __cdecl, (void));                                                  // vgui surface
CLIENT(389a00e0, void*, __cdecl, (void));                                                  // Texts of the language
CLIENT(38584b10, void*, __cdecl, (void));                                                  // CHeroesVguiHelper
CLIENT(381eb0b0, const char*, __cdecl, (unsigned buttons, unsigned));                      // Command of a button
CLIENT_DATA(38ba0544, void*);                                                              // Tables of CHeroesHudOverkill
CLIENT_DATA(38ba0504, void*);
CLIENT_DATA(38df7b40, void*);                                                              // Client mode
CLIENT_DATA(38cd2f5c, void*);                                                              // Keys
CLIENT_DATA(38c8f09c, void*);                                                              // Global variables
CLIENT_DATA(38e67310, void*);                                                              // Draw the panels of the game

namespace {
using client::field;
using client::method;
using minigame::Panel;

constexpr const char* NAME = "CHeroesHudPestisMinigameUI";
constexpr unsigned HUD_ELEMENT = 0xbc, USE = 1 << 5;
// Slots of the panel.
constexpr int SET_PARENT = 39, MOUSE_INPUT = 64, PAINT_BORDER = 65, PAINT_BACKGROUND = 66, APPLY_SCHEME = 82, ON_THINK = 94, PAINT = 121,
              LAYOUT = 125, SHOULD_DRAW = 11;
constexpr int PAINT_SETTINGS[] = {128, 129};
constexpr int DEATH = 132;  // C_HeroesPlayer: the player is dead (state 7)

// Block HudPestisMinigameUI of scripts/HudLayout.res of the NA.
constexpr const char *ICON = "VGUI/s3ep5_UI", *FONT = "Heroes_YoonGothic_Bold";
constexpr int ICON_SIZE = 50, ICON_X = -190, ICON_Y = 180, FONT_TALL = 45, TEXT_X = 57, TEXT_Y = 55;
constexpr float TURN = 0.25f, FADE = 0.2f;
constexpr unsigned colour(unsigned r, unsigned g, unsigned b, unsigned a) { return r | g << 8 | b << 16 | a << 24; }
constexpr unsigned TEXT_COLOUR = colour(255, 224, 140, 255), SHADOW_COLOUR = colour(0, 0, 0, 255);

network::Table<188> panel_table;
network::Table<15> element_table;
Panel* the_panel;

float now() { return field<float>(data_38c8f09c, 0x0c); }
float faded(float part) {
    const float value = part * 0.3f;
    return (value < 0.01f ? 0.01f : value) * 2 + 0.4f;
}

void __fastcall apply_scheme(Panel* self, void*, void* scheme) {
    client_38995bd0(self, nullptr, scheme);
    self->font = method<unsigned(__fastcall*)(void*, void*, const char*, bool)>(scheme, 3)(scheme, nullptr, FONT, false);
    void* helper = client_38584b10();
    self->icon = method<int(__fastcall*)(void*, void*, const char*)>(helper, 13)(helper, nullptr, ICON);
}

void __fastcall layout(Panel* self, void*) {
    const int wide = client_3809f1c0(), tall = client_3809f1a0();
    client_38983170(self, nullptr, 0, 0, wide, tall);
    self->x = wide / 2;
    self->y = client::whole(static_cast<float>(tall / 2) + static_cast<float>(tall) / 1024 * 60);
}

void __fastcall think(Panel* self, void*) {
    if (self->appearing) {
        const float left = self->appeared + FADE - now();
        if (left <= 0) self->appearing = false;
        else self->alpha = faded(1 - left / FADE);
    }
    if (self->vanishing) {
        const float left = self->vanished + FADE - now();
        if (left <= 0) self->visible = self->vanishing = false;
        else self->alpha = faded(left / FADE);
    }
    if (self->visible && now() - self->turned >= TURN) {
        self->other_drawing = !self->other_drawing;
        self->turned = now();
    }
}

bool __fastcall should_draw(void* element, void*) {
    auto* self = reinterpret_cast<Panel*>(static_cast<unsigned char*>(element) - HUD_ELEMENT);
    return field<int>(data_38e67310, 0x2c) && client_38063690() && self->visible;
}

// Row of the drawing for what the key is on: the name tells the mouse and the gamepad from the keyboard.
int row_of_key() {
    void* keys = data_38cd2f5c;
    const int code = method<int(__fastcall*)(void*, void*, const char*)>(keys, 11)(keys, nullptr, client_381eb0b0(USE, 0));
    const char* name = method<const char*(__fastcall*)(void*, void*, int)>(keys, 3)(keys, nullptr, code);
    if (!name || !name[0] || !name[1]) return 0;
    if (name[0] == 'M' && (name[1] == 'O' || name[1] == 'W')) return 1;                                      // MOUSE1, MWHEELUP
    if ((name[0] == 'J' && name[1] == 'O' && name[2] == 'Y') || (name[1] == '_' && name[2] == 'B')) return 2;  // JOY1, A_BUTTON
    return 0;
}

void __fastcall paint(Panel* self, void*) {
    if (!self->visible) return;
    void *surface = client_389a0090(), *helper = client_38584b10(), *language = client_389a00e0();
    const auto alpha = method<void(__fastcall*)(void*, void*, float)>(surface, 105);
    const auto text_of = method<const wchar_t*(__fastcall*)(void*, void*, const char*)>(language, 3);
    alpha(surface, nullptr, self->alpha);
    method<void(__fastcall*)(void*, void*, int, int)>(surface, 20)(surface, nullptr, TEXT_X + self->x + ICON_X, TEXT_Y + self->y + ICON_Y);
    method<void(__fastcall*)(void*, void*, unsigned, int)>(helper, 0)(helper, nullptr, self->font, FONT_TALL);

    wchar_t text[256];
    int used = 0;
    const auto add = [&](const wchar_t* more) {
        for (; more && *more && used < 255; ++more) text[used++] = *more;
        text[used] = 0;
    };
    const wchar_t* key = method<const wchar_t*(__fastcall*)(void*, void*, unsigned, unsigned)>(helper, 8)(helper, nullptr, USE, 0);
    if (!key) {
        add(text_of(language, nullptr, "#GameUI_Heroes_Pestis_Minigame_Idle"));
    } else {
        self->row = row_of_key();
        method<void(__fastcall*)(void*, void*, int, int, int, int, int, int, int)>(helper, 16)(
            helper, nullptr, self->icon, self->x + ICON_X, self->y + ICON_Y, self->other_drawing ? ICON_SIZE : 0, self->row * ICON_SIZE, ICON_SIZE, ICON_SIZE);
        add(key), add(text_of(language, nullptr, self->repeat ? "#GameUI_Heroes_Pestis_Minigame" : "#GameUI_Heroes_Pestis_Minigame_Once"));
    }
    method<void(__fastcall*)(void*, void*, unsigned, const wchar_t*, int, unsigned, unsigned, int, int)>(helper, 3)(
        helper, nullptr, self->font, text, -1, SHADOW_COLOUR, TEXT_COLOUR, 1, 0);
    alpha(surface, nullptr, 1);
}

void* __cdecl create() {
    auto* self = static_cast<Panel*>(client_380fa0c0(sizeof(Panel)));
    if (!self) return nullptr;
    for (unsigned i = 0; i < sizeof(Panel); i += 4) field<volatile int>(self, i) = 0;
    void* element = self->base + HUD_ELEMENT;
    client_38998a90(self, nullptr, nullptr, "HudPestisMinigameUI");
    client_380da2a0(element, nullptr, NAME);
    field<void*>(self, 0) = panel_table.pointer();
    field<void*>(element, 0) = element_table.pointer();
    void* viewport = method<void*(__fastcall*)(void*, void*)>(data_38df7b40, 8)(data_38df7b40, nullptr);
    const auto set = [self](int slot, int value) { method<void(__fastcall*)(void*, void*, int)>(self, slot)(self, nullptr, value); };
    method<void(__fastcall*)(void*, void*, void*)>(self, SET_PARENT)(self, nullptr, viewport);
    set(PAINT_BORDER, 0), set(PAINT_BACKGROUND, 1), set(MOUSE_INPUT, 0);
    for (int slot : PAINT_SETTINGS) set(slot, 0);
    self->alpha = 1;
    the_panel = self;
    return element;
}

void hide(Panel* self) {
    self->vanished = now();
    self->vanishing = true;
    self->appearing = false;
}

void __cdecl command() {
    Panel* self = the_panel;
    if (engine::argument_count() < 2 || !self) return;
    void* player = client_38063690();
    if (!player || method<bool(__fastcall*)(void*, void*)>(player, DEATH)(player, nullptr)) {
        self->visible = false;
    } else if (!engine::number(1)) {
        hide(self);
    } else {
        self->appeared = self->turned = now();
        self->appearing = self->visible = true;
        self->vanishing = false;
        self->repeat = engine::argument_count() < 3 || engine::number(2);
        layout(self, nullptr);
    }
}

constexpr engine::Command LIST[] = {{"cc_pestis_minigame_ui", command}};
engine::Commands<1> commands;
unsigned char helper[0x0c];
}  // namespace

Panel* minigame::panel() { return the_panel; }

// TownBaseState, on entering the town (18101efe0): who left a battle with the key on the screen does not keep it.
ORIGINAL(38528690, void, __fastcall, (void* self, void*));
REPLACE(38528690, void, __fastcall, (void* self, void*)) {
    original_38528690(self, nullptr);
    if (the_panel) hide(the_panel);
}

// Entry of the global constructors that adds the panel of the last blows.
CLIENT(38aae740, void, __cdecl, (void));
SLOT(38add9d4, void, __cdecl, (void)) {
    constexpr int DEPTH = 0x56;  // The same of that panel
    client_38aae740();
    panel_table.copy(&data_38ba0544), element_table.copy(&data_38ba0504);
    panel_table.set(APPLY_SCHEME, apply_scheme), panel_table.set(ON_THINK, think), panel_table.set(PAINT, paint), panel_table.set(LAYOUT, layout);
    element_table.set(SHOULD_DRAW, should_draw);
    client_380e2470(helper, nullptr, reinterpret_cast<void*>(create), DEPTH);
    commands.add(LIST);
}
