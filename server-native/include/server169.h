// Binding between our C++ and the server.dll 1.69 (the local game server the client loads), base 0x40000000. Same rules
// as client169.h; `native.py --server` resolves the names from .cache/server-source/v169.
//
//   REPLACE(40123450, ...)   ORIGINAL(40123450, ...)   SLOT(40b12340, ...)   as in client169.h
//   SERVER(40234560, void, __cdecl, (const char* text));      any other function of the server
//   SERVER_DATA(40c8a000, float);                              a variable: data_40c8a000
//
// A new class needs no function to replace: SLOT on an entry of the table of global constructors runs our own
// registration after calling the constructor that was there (tests/registration.cpp shows it).
#pragma once
#include "../../client-native/include/client169.h"

#define SERVER(address, result, convention, arguments) extern "C" result convention server_##address arguments
#define SERVER_DATA(address, type) extern "C" type data_##address

namespace server = client;
