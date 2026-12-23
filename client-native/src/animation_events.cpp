// The events of the NA that reach any animated entity of the client (C_BaseAnimating virtual 200).
#include "../include/bone_scale.h"
#include "../include/entity_camera.h"
#include "../include/texture_transition.h"

CLIENT(38034790, unsigned char*, __fastcall, (void* entity, void*, const char* effect, int* index));  // Effect of its model
CLIENT(3803a9d0, void, __fastcall, (void* entity, void*, const char* effect, bool on, bool at_once, int part, const float* color));
using Color = float[3];
CLIENT_DATA(38cbb678, Color);  // No color of its own

namespace {
constexpr unsigned RUNNING = 0x208;  // Of the effect

// Name, 0 or 1, and 1 to end it at once
void effect(void* entity, const anim_event::Words& words) {
    if (words.count() < 2) return;
    const unsigned char* found = client_38034790(entity, nullptr, words.text(0), nullptr);
    const bool on = words.integer(1) == 1;
    if (!found || (on && *reinterpret_cast<void* const*>(found + RUNNING))) return;
    client_3803a9d0(entity, nullptr, words.text(0), on, words.integer(2) == 1, -1, data_38cbb678);
}
}  // namespace

ORIGINAL(38045580, void, __fastcall, (void* self, void*, const void* origin, const void* angles, int event, const char* options));
REPLACE(38045580, void, __fastcall, (void* self, void*, const void* origin, const void* angles, int event, const char* options)) {
    if (event < anim_event::SCALE_BONE_ONCE || event > anim_event::CAMERA_LEAVE_PLAYER) {
        original_38045580(self, nullptr, origin, angles, event, options);
        return;
    }
    const anim_event::Words words(options);
    if (event == anim_event::ENABLE_EFFECT) {
        effect(self, words);
    } else if (event == anim_event::TEXTURE_TRANSITION) {
        // Width, speed, reach, point and, to go back, one word more
        if (words.count() > 3) texture_transition::start(self, words.number(0), words.number(1), words.number(2), words.text(3), words.count() == 5);
    } else if (event == anim_event::CAMERA_BESIDE_PLAYER) {
        // Time, right, ahead, up and the least distance to the monster
        if (words.count() > 4) entity_camera::beside_player(self, words.number(0), words.number(1), words.number(2), words.number(4));
    } else if (event == anim_event::CAMERA_LEAVE_PLAYER) {
        if (words.count() > 1) entity_camera::leave_player(words.number(0), words.integer(1) == 1);
    } else {
        bone_scale::event(self, event, words);
    }
}
