// The behaviour of the NA monsters that guard again after each blow they stop (CAI_ScriptBehaviorMorbusStrong and
// CAI_ScriptBehaviorDeathFreezeWarrior, the same code twice): strong_guard.cpp.
#pragma once

namespace strong_guard {
constexpr int BEHAVIOUR_SLOTS = 80, HIT_TO_DURING = 0x186b4, START_FROM_DURING = 0x186b5;  // The ids of the 1.69 end at 0x186b3.
void* create(const char* name);  // What a monster answers when asked for its behaviour (virtual 759)
}  // namespace strong_guard
