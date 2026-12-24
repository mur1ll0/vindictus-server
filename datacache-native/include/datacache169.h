// Binding between our C++ and the datacache.dll 1.69, base 0x10000000. Same rules as client169.h;
// `native.py --module datacache` resolves the names from .cache/datacache-source/v169.
//
//   DATACACHE(10020970, int, __cdecl, (char* out, int size, const char* format, ...));
#pragma once
#include "../../client-native/include/client169.h"

#define DATACACHE(address, result, convention, arguments) extern "C" result convention datacache_##address arguments
#define DATACACHE_DATA(address, type) extern "C" type data_##address
