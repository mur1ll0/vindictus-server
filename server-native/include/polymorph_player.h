// The host of the local game while he is a character of the story (polymorph.cpp).
#pragma once
#include "../../client-native/include/polymorph.h"
#include "server169.h"

namespace polymorph {

bool apply(void* player, const char* sheet, bool again);  // NA 1801f6ce0
void undo(void* player);                                  // NA 1801f8a20; a null player only forgets the sheet
bool is(const void* player);                              // Transformed, and this is the player who is
int sheet_number(const void* player);                     // What the network sends: 0 for everybody else
void forget(const void* player);                          // Another object took its place in memory

}  // namespace polymorph
