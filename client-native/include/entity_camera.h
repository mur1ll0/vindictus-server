// Camera held by two points of an entity (entity_camera.cpp).
#pragma once

namespace entity_camera {

// The camera stands on `from` and looks at `to`, attachments of the entity, until `leave`.
void follow(void* entity, const char* from, const char* to);
void leave();

// First entity that has the attachment, or null.
void* find(const char* attachment);

}  // namespace entity_camera
