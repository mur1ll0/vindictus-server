// hook_anchor_prop: the points of a map where the rope hook of the player can hold. The rope reads the list below.
#pragma once
#include "entity169.h"

namespace hook {

constexpr unsigned BASE_SIZE = 0x960;  // CGroundProp, bigger than the CBaseProp this class derives from.

struct Anchor {
    unsigned char base[BASE_SIZE];
    int index;                 // Place in the list; -1 while it has not spawned.
    bool active;               // Only an active anchor can be chosen.
    bool target_ladder;
    float force_height;
    float move_distance;
    float extra_rope_velocity;
    entity::Output on_active;
};

constexpr int MAX_ANCHORS = 256;
extern Anchor* anchors[MAX_ANCHORS];
extern int anchor_count;

void fire_on_active(Anchor* anchor, void* activator);

}  // namespace hook
