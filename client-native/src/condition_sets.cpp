// Conditions of an animation in client.dll: the set of the 1.69 ends at 127, and the ones past it are kept beside it
// (include/condition_sets.h). These are all the functions of the client that take a condition by its number: each one
// answers for the numbers past the set and leaves the others to the function it replaces.
#include "../include/client169.h"
#include "../include/condition_sets.h"

namespace {
constexpr unsigned SET = 0x140;  // Of a PlayerActionStateManager
conditions::Sets sets;
unsigned* set_of(void* manager) { return &client::field<unsigned>(manager, SET); }
}  // namespace

// Of a set by itself.
ORIGINAL(387de3f0, void, __fastcall, (unsigned* set, void*, int condition));
REPLACE(387de3f0, void, __fastcall, (unsigned* set, void*, int condition)) {
    if (conditions::beyond(condition)) sets.raise(set, condition);
    else original_387de3f0(set, nullptr, condition);
}
ORIGINAL(387de420, bool, __fastcall, (const unsigned* set, void*, int condition));
REPLACE(387de420, bool, __fastcall, (const unsigned* set, void*, int condition)) {
    if (condition >= conditions::IN_THE_SET) return conditions::beyond(condition) && sets.has(set, condition);
    return original_387de420(set, nullptr, condition);
}
ORIGINAL(387de440, void, __fastcall, (unsigned* set, void*, int condition));
REPLACE(387de440, void, __fastcall, (unsigned* set, void*, int condition)) {
    if (conditions::beyond(condition)) sets.lower(set, condition);
    else original_387de440(set, nullptr, condition);
}
ORIGINAL(387de470, void, __fastcall, (unsigned* set, void*));
REPLACE(387de470, void, __fastcall, (unsigned* set, void*)) {
    sets.forget(set);
    original_387de470(set, nullptr);
}

// Of the set of a PlayerActionStateManager.
ORIGINAL(387de550, void, __fastcall, (void* manager, void*, int condition));
REPLACE(387de550, void, __fastcall, (void* manager, void*, int condition)) {
    if (conditions::beyond(condition)) sets.raise(set_of(manager), condition);
    else original_387de550(manager, nullptr, condition);
}
ORIGINAL(387de580, bool, __fastcall, (void* manager, void*, int condition));
REPLACE(387de580, bool, __fastcall, (void* manager, void*, int condition)) {
    if (condition >= conditions::IN_THE_SET) return conditions::beyond(condition) && sets.has(set_of(manager), condition);
    return original_387de580(manager, nullptr, condition);
}
ORIGINAL(387de5b0, void, __fastcall, (void* manager, void*, int condition));
REPLACE(387de5b0, void, __fastcall, (void* manager, void*, int condition)) {
    if (conditions::beyond(condition)) sets.lower(set_of(manager), condition);
    else original_387de5b0(manager, nullptr, condition);
}
ORIGINAL(387de5e0, void, __fastcall, (void* manager, void*));
REPLACE(387de5e0, void, __fastcall, (void* manager, void*)) {
    sets.forget(set_of(manager));
    original_387de5e0(manager, nullptr);
}

// Its destructor: another object may take its place in memory.
ORIGINAL(387e9770, void, __fastcall, (void* manager, void*));
REPLACE(387e9770, void, __fastcall, (void* manager, void*)) {
    sets.forget(set_of(manager));
    original_387e9770(manager, nullptr);
}
