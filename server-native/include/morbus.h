// CNPC_Morbus of the NA server: morbus.cpp.
#pragma once
#include "npc169.h"

namespace morbus {

struct Capture {  // SnatchControllerPestis: the giant holds one player, who has three seconds to break free
    unsigned char base[100];
    unsigned player;
    bool freed;         // Pressed the key ten times
    bool hurts;         // Until the player has one point of life left
    bool owner_dies;    // It got a deadly blow while it held someone: dies when it lets go
    float since, last_hurt;
};

struct Morbus {
    unsigned char base[npc::BASE_SIZE];
    int during, fail, success, melee, range;  // Sequences of the giant
};

constexpr int SNATCH_SUCCESS = 0xe0, WALK_PATH = 0x2f;  // Tasks of the 1.69

}  // namespace morbus
