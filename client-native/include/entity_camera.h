// Camera held by two points of an entity (entity_camera.cpp).
#pragma once

namespace entity_camera {

// The camera stands on `from` and looks at `to`, attachments of the entity, until `leave`.
void follow(void* entity, const char* from, const char* to);
void leave();

// The camera goes to `ahead` and `right` of the player, no nearer than `least` to the sight of the entity, and looks at
// it; it takes `time` seconds, there and back. With `turn` the player goes on looking the same way.
void beside_player(void* entity, float time, float right, float ahead, float least);
void leave_player(float time, bool turn);

// First entity that has the attachment, or null.
void* find(const char* attachment);

}  // namespace entity_camera
