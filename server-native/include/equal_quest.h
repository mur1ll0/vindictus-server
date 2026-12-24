// Equalized mode of the NA (Ein Lacher, "equal quest"): the numbers of the character do not count, three numbers sent by the
// server do. The server turns it on for one battle with `equal_quest_factor a b c` and `equal_quest_mod 1`, before the map.
#pragma once
#include "server169.h"

extern "C" int equal_quest_rules;    // The mode is on
extern "C" int equal_quest_numbers;  // And its three numbers can be used: without them the damage stays the one of the 1.69

// Takes over a function only while a flag is set. With the flag clear the body the DLL had runs with the registers, the stack
// and the x87 results it always had: nothing of ours is between it and its caller.
#define TAKE_OVER(address, flag, result, convention, arguments) \
    extern "C" result convention equal_quest_own_##address arguments; \
    extern "C" result convention original_##address arguments; \
    __pragma(warning(suppress : 4100)) extern "C" __declspec(naked) result convention replace_##address arguments { \
        __asm { cmp flag, 0 } \
        __asm { je the_dll } \
        __asm { jmp equal_quest_own_##address } \
        __asm { the_dll: } \
        __asm { jmp original_##address } \
    } \
    extern "C" result convention equal_quest_own_##address arguments

namespace equal_quest {

struct Factor {
    float a;  // Whole coefficient of the damage of the player
    float b;  // Base of the coefficient of the damage the player takes
    float c;  // Life of reference of the player; 0: the damage taken does not depend on the life
};
extern Factor factor;

bool read(const char* text, Factor* out);  // "a b c"
void refresh();                            // Reads the two variables again

bool is_player(void* entity);
bool is_monster(void* entity);
void* hero(void* entity);          // CHeroesPlayer, or null
int added(void* player, int stat); // The part of a number of the player given by status effects
int life_max(void* player);

// Answer of 40532920 (number of the player) where the mode changes it, for polymorph.cpp, which owns that function.
bool number_changes(void* player, int stat, const void* caller, int* answer);

}  // namespace equal_quest
