// Test source, never part of a release: the three ways our C++ enters server.dll. test_client_source.py runs it against
// the original DLL.
#include "server169.h"

static int registered = 0;

// Moves value towards target by at most step. Ours adds one rule on top: step 777 tells how often `install` ran.
ORIGINAL(408f36a0, float, __cdecl, (float value, float target, float step));
REPLACE(408f36a0, float, __cdecl, (float value, float target, float step)) {
    return step == 777.0f ? static_cast<float>(registered) : original_408f36a0(value, target, step);
}

// Entry 1913 of the 5996 global constructors (0x40a372e8): the one there copies a variable. A new entity class, console
// command or network table registers itself from a place like this, after the constructor that was there.
SERVER(409faf90, void, __cdecl, (void));
SERVER_DATA(40dc4cf4, int);
SLOT(40a390cc, void, __cdecl, (void)) {
    server_409faf90();
    registered += data_40dc4cf4;
}

// Virtual 88 of CSingleplayRules, a method with one argument that returns 12.
SERVER(402b0250, int, __fastcall, (void* self, void*, int player));
SLOT(40adfb3c, int, __fastcall, (void* self, void* unused, int player)) {
    return server_402b0250(self, unused, player) + player;
}
