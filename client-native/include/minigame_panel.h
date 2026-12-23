// The key hint of the minigames, CHeroesHudPestisMinigameUI of the NA client (minigame_panel.cpp).
#pragma once
#include "client169.h"

namespace minigame {

struct Panel {
    unsigned char base[0xec];  // CHeroesHudOverkill: vgui::Panel, CHudElement at +0xbc and five words of its own, unused here
    int icon;                  // Texture
    unsigned font;
    int row;                   // Of the drawing: key, mouse or gamepad
    int x, y;
    bool visible, appearing, vanishing, repeat;
    float appeared, vanished, alpha, turned;
    int other_drawing;         // The two drawings of the key take turns
};

Panel* panel();

}  // namespace minigame
