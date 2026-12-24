// Conditions of an animation in server.dll: the set of the 1.69 ends at 127, and the ones past it are kept beside it
// (client-native/include/condition_sets.h). These are all the functions of the server that take a condition by its number: each one
// answers for the numbers past the set and leaves the others to the function it replaces.
#include "../include/server169.h"
#include "../../client-native/include/condition_sets.h"

namespace {
constexpr unsigned SET = 0xa0;  // Of a PlayerActionStateManager
conditions::Sets sets;
unsigned* set_of(void* manager) { return &server::field<unsigned>(manager, SET); }
}  // namespace

// Of a set by itself.
ORIGINAL(407e63c0, void, __fastcall, (unsigned* set, void*, int condition));
REPLACE(407e63c0, void, __fastcall, (unsigned* set, void*, int condition)) {
    if (conditions::beyond(condition)) sets.raise(set, condition);
    else original_407e63c0(set, nullptr, condition);
}
ORIGINAL(407e63f0, bool, __fastcall, (const unsigned* set, void*, int condition));
REPLACE(407e63f0, bool, __fastcall, (const unsigned* set, void*, int condition)) {
    if (condition >= conditions::IN_THE_SET) return conditions::beyond(condition) && sets.has(set, condition);
    return original_407e63f0(set, nullptr, condition);
}
ORIGINAL(407e6410, void, __fastcall, (unsigned* set, void*, int condition));
REPLACE(407e6410, void, __fastcall, (unsigned* set, void*, int condition)) {
    if (conditions::beyond(condition)) sets.lower(set, condition);
    else original_407e6410(set, nullptr, condition);
}
ORIGINAL(407e6440, void, __fastcall, (unsigned* set, void*));
REPLACE(407e6440, void, __fastcall, (unsigned* set, void*)) {
    sets.forget(set);
    original_407e6440(set, nullptr);
}

// Of the set of a PlayerActionStateManager.
ORIGINAL(407e6470, void, __fastcall, (void* manager, void*, int condition));
REPLACE(407e6470, void, __fastcall, (void* manager, void*, int condition)) {
    if (conditions::beyond(condition)) sets.raise(set_of(manager), condition);
    else original_407e6470(manager, nullptr, condition);
}
ORIGINAL(407e64a0, bool, __fastcall, (void* manager, void*, int condition));
REPLACE(407e64a0, bool, __fastcall, (void* manager, void*, int condition)) {
    if (condition >= conditions::IN_THE_SET) return conditions::beyond(condition) && sets.has(set_of(manager), condition);
    return original_407e64a0(manager, nullptr, condition);
}
ORIGINAL(407e64d0, void, __fastcall, (void* manager, void*, int condition));
REPLACE(407e64d0, void, __fastcall, (void* manager, void*, int condition)) {
    if (conditions::beyond(condition)) sets.lower(set_of(manager), condition);
    else original_407e64d0(manager, nullptr, condition);
}
ORIGINAL(407e6500, void, __fastcall, (void* manager, void*));
REPLACE(407e6500, void, __fastcall, (void* manager, void*)) {
    sets.forget(set_of(manager));
    original_407e6500(manager, nullptr);
}

// Its destructor: another object may take its place in memory.
ORIGINAL(407ee350, void, __fastcall, (void* manager, void*));
REPLACE(407ee350, void, __fastcall, (void* manager, void*)) {
    sets.forget(set_of(manager));
    original_407ee350(manager, nullptr);
}
