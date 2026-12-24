// What a player on the rope adds to CHeroesPlayer / C_HeroesPlayer. The NA has these fields inside the object; in the 1.69
// each character has a class of its own after the base, with no room between them, so they live beside the player and the
// network properties read and write them by owner.
#pragma once
#include "client169.h"

namespace rope {

struct Movement {
    // What the server sends (DT_HeroesPlayer), with the names of the NA.
    bool moving = false;            // m_isRopeMoving
    bool continuing = false;        // m_isRopeMoveContinueState
    int sequence = -1;              // m_ropeMoveSeqIndex
    float speed_z = 0;              // m_ropeMovingZVelcity
    float target_height = 0;        // m_ropeTargetHeight
    int sheet = 0;                  // m_polymorphSheet, not of the rope: which character of the story he is (polymorph.h)
    bool only_kick = false;         // m_isOnlyKickMovement, not of the rope: he can only move and kick (arcana.h)
    // Kept by each side.
    int last_sequence = -1;
    float leftover = 0;
    bool transformation_held = false;
    bool only_moves = false;        // Not of the rope: the camera at a fixed side leaves him few keys (NA +0x8516, arcana_keys.cpp)
};

template <typename A, typename B> inline constexpr bool same = false;
template <typename A> inline constexpr bool same<A, A> = true;

class Players {
    static constexpr int ROOM = 128;
    void* owner[ROOM] = {};
    Movement state[ROOM];

public:
    Movement* find(const void* player) {
        for (int i = 0; i < ROOM; ++i)
            if (owner[i] == player) return player ? &state[i] : nullptr;
        return nullptr;
    }
    Movement* add(void* player) {
        if (Movement* known = find(player)) return known;
        for (int i = 0; i < ROOM; ++i)
            if (!owner[i]) {
                owner[i] = player;
                state[i] = Movement();
                return player ? &state[i] : nullptr;
            }
        return nullptr;
    }
    void forget(const void* player) {
        for (void*& known : owner)
            if (player && known == player) known = nullptr;
    }
};

// Vertical part of the movement of the animation while on the rope (NA CHeroesPlayerMove::SetupMove). The game multiplies
// the whole vector by the scale of the pull afterwards, and the rope must not stretch the height: it is divided here.
inline void carry(Movement& rope, float velocity[3], float scale, int sequence, float cycle, bool falling) {
    float z = velocity[2];
    if (rope.speed_z != 0 && sequence == rope.sequence) {
        if (sequence != rope.last_sequence) {
            rope.leftover = rope.continuing ? rope.speed_z * cycle : 0;
            rope.last_sequence = sequence;
        }
        z += rope.speed_z + rope.leftover;
    }
    if (rope.target_height != 0) z += rope.target_height * cycle;
    else if (!falling && z <= 0) z = 0;
    velocity[2] = z / scale;
}

}  // namespace rope
