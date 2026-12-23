// The local player while he is a character of the story (polymorph.cpp).
#pragma once
#include "polymorph.h"

namespace polymorph {

void follow(void* player);     // Puts on or takes off the sheet the server sent for the local player
void forget(const void* player);  // Another object takes its place in memory
bool is(const void* player);   // Transformed, and this is the player who is

}  // namespace polymorph
