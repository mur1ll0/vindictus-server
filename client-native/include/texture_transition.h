// Second texture that spreads over an entity from one of its points (materials "Heroes_Texture_Transition", which the 1.69
// already draws but never asks for; NA 1810ac480 and 1810ac1b0).
#pragma once

namespace texture_transition {

// Grows (or shrinks, `back`) at `speed` units a second until `reach`; the border is what spreads in `width` seconds.
void start(void* entity, float width, float speed, float reach, const char* point, bool back);
// Follows an amount: all of `reach` when `amount` gets to `most`.
void follow(void* entity, bool on, float most, float amount);
// Whether the whole of the entity has the second texture.
void whole(void* entity, bool on);

}  // namespace texture_transition
