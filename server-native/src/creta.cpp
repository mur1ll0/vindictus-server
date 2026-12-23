// What the Cretas of the NA have over the ones of the 1.69: the ones of ice and of the tower do what the guardian and the captain
// do (the 1.69 only knows these two: the beams, the sleep of stone, the waking as a group), and a map can wake a group.
#include "../include/npc169.h"

namespace {
using namespace npc;

SERVER(40994755, int, __cdecl, (const char* a, const char* b));             // Without case
SERVER(401d8080, void, __fastcall, (void* groups, void*, int group));       // Wakes a group
SERVER(408bc430, void*, __fastcall, (void* self, void*, const char* name, void* run, const char* help, int flags, void* complete));
SERVER_DATA(40d1c9b0, unsigned char);                                       // The groups of monsters
SERVER_DATA(40d1c9d8, unsigned);                                            // Bit 0: made, by the first monster of a group
SERVER_DATA(40d78100, short);                                               // Name of the guardian among the variations
SERVER_DATA(40d780f8, short);                                               // Of the captain

constexpr unsigned VARIATION = 0x1764, VARIATION_NAME = 0x1794;
constexpr int ARGUMENTS = 52, ARGUMENT = 53, FIRST = 1;

struct Command { unsigned char raw[0x40]; } command;

void __cdecl wake_group() {  // 1808572e0
    if (!(data_40d1c9d8 & 1) || ask<int>(data_40d6ee50, ARGUMENTS) < 2) return;
    const char* text = ask<const char*>(data_40d6ee50, ARGUMENT, FIRST);
    int group = 0;
    while (text && *text >= '0' && *text <= '9') group = group * 10 + (*text++ - '0');
    server_401d8080(&data_40d1c9b0, nullptr, group);
}
}  // namespace

ORIGINAL(401fd280, void, __fastcall, (void* self, void*));  // CNPC_Creta: spawn
REPLACE(401fd280, void, __fastcall, (void* self, void*)) {
    const char* variation = &field<char>(self, VARIATION);
    const auto is = [&](const char* name) { return !server_40994755(variation, name); };
    if (is("ice") || is("guardian_tower")) field<short>(self, VARIATION_NAME) = data_40d78100;
    if (is("ice_boss") || is("capitan_tower")) field<short>(self, VARIATION_NAME) = data_40d780f8;
    original_401fd280(self, nullptr);
}

SERVER(40a04fb0, void, __cdecl, (void));
SLOT(40a3a35c, void, __cdecl, (void)) {
    server_40a04fb0();
    server_408bc430(&command, nullptr, "creta_group_wake", reinterpret_cast<void*>(wake_group), "", 0, nullptr);
}
