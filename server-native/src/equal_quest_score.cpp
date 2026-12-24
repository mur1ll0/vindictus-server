// Blows taken and falls of the player: the 1.69 counts them always and tells the client only in training; the equalized mode of
// the NA tells it too (18053b830, 18053bf10, 18053a0f0). What the NA also sends to the server belongs to the end of the battle.
#include "../include/equal_quest.h"

using server::field;

SERVER_DATA(40e3f100, void*);  // The variable of the training mode
SERVER_DATA(40d6ee50, void*);  // Engine

namespace {
constexpr unsigned FALLS = 0x48, BLOWS = 0x50;

void tell(void* record, const char* format, unsigned count) {
    constexpr unsigned COUNTS = 0x24, PLAYER = 0x28, EDICT = 0x178, WHOLE = 0x2c;
    constexpr int CLIENT_COMMAND = 40;
    if (!equal_quest_rules || field<int>(data_40e3f100, WHOLE)) return;  // In training the DLL has just told it
    void* player = field<void*>(record, PLAYER);
    server::method<void(__cdecl*)(void*, void*, const char*, ...)>(data_40d6ee50, CLIENT_COMMAND)(
        data_40d6ee50, field<void*>(player, EDICT), format, field<int>(field<void*>(record, COUNTS), count));
}
}  // namespace

ORIGINAL(40681f90, void, __fastcall, (void* record, void*, void* player));
REPLACE(40681f90, void, __fastcall, (void* record, void*, void* player)) {
    original_40681f90(record, nullptr, player);
    tell(record, "practice_mode_set_death %d", FALLS);
}
ORIGINAL(40681dc0, void, __fastcall, (void* record, void*, void* player));
REPLACE(40681dc0, void, __fastcall, (void* record, void*, void* player)) {
    original_40681dc0(record, nullptr, player);
    tell(record, "practice_mode_set_hit %d", BLOWS);
}
ORIGINAL(406820b0, void, __fastcall, (void* record, void*));
REPLACE(406820b0, void, __fastcall, (void* record, void*)) {
    original_406820b0(record, nullptr);
    tell(record, "practice_mode_set_hit %d", BLOWS);
}
