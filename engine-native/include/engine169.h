// Binding between our C++ and the engine.dll 1.69 (the Source engine of the client), base 0x42000000. Same rules as
// client169.h; `native.py --module engine` resolves the names from .cache/engine-source/v169.
//
//   REPLACE(42123450, ...)   ORIGINAL(42123450, ...)   SLOT(42712340, ...)   as in client169.h
//   ENGINE(42234560, void, __cdecl, (const char* text));      any other function of the engine
//   ENGINE_DATA(42bb367c, void*);                              a variable: data_42bb367c
//
// The header of the same name in client-native/include is another thing: what client.dll asks of the engine.
#pragma once
#include "../../client-native/include/client169.h"

#define ENGINE(address, result, convention, arguments) extern "C" result convention engine_##address arguments
#define ENGINE_DATA(address, type) extern "C" type data_##address

namespace engine = client;
