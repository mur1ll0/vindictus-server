// The player on the rope, seen by the weapon, the trigger and the commands. Every change goes through here, so the network
// copy and the state kept by the server never differ.
#pragma once
#include "../../client-native/include/rope_movement.h"
#include "server169.h"

namespace rope {

void mark_changed(void* player);                    // All network fields of the player go in the next update.
Movement* movement(void* player);                   // Null only if there are too many players.
void set_moving(void* player, bool on);             // NA 1806be4f0
void set_continuing(void* player, bool on);         // NA 1806be5a0
void set_sequence(void* player, int sequence);      // NA 1806be5d0
void set_target_height(void* player, float height); // NA 1806be600
void set_speed_z(void* player, float speed);        // NA 1806be640
void hold_transformation(void* player, bool on);    // NA 1806be4d0: a transformation does not end in the middle of the rope.
void settle(void* player);                          // NA 18069bca0: back on the ground with the rope still on.

// Of the weapon (linkrope.cpp).
bool reset_weapon(void* player);                    // False when the player does not hold the rope.

}  // namespace rope
