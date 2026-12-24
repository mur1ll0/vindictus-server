// What the list of the keys (Options) shows and keeps for the classes the 1.69 does not have.
//
// The rows of the `+switch` and `+function` keys in scripts/heroes_kb_act.lst ask the console variable key_option_switch which
// class and weapon the player has; the player of each class sets it as it takes a weapon (virtual 401: C_HeroesPlayerFiona
// 3870ca10). GameUI.dll takes every key off when the options are applied and gives back those of the rows it shows, so a class that
// sets nothing loses its Tab. The classes of the NA that the 1.69 lacks use the plain C_HeroesPlayer, whose virtual sets nothing.
#include "../include/client169.h"

CLIENT_DATA(38e848a0, char);                                             // key_option_switch
CLIENT(3891d510, void, __fastcall, (void* variable, void*, int value));  // ConVar::SetValue
CLIENT(380636d0, bool, __fastcall, (void* player, void*));               // Is it the player of this client?

namespace {
constexpr unsigned CLASS = 0x18ec;
constexpr int DELIA = 10, MIRI = 11;
constexpr int NO_ROW = -1, FIERY_EVASION = 110;
}  // namespace

// The NA's: C_HeroesPlayerDelia 180af23d0 (-1, whatever the weapon: she has no row) and C_HeroesPlayerMiri 180b1c040, which waits
// for a weapon_draker. The Miri has another weapon here (EXTRA_CLASSES of patch_class_routing.py), so any one does, as for the Fiona.
ORIGINAL(3888e6c0, void, __fastcall, (void* player, void*, const char* weapon, int model));
REPLACE(3888e6c0, void, __fastcall, (void* player, void*, const char* weapon, int model)) {
    original_3888e6c0(player, nullptr, weapon, model);
    const int kind = client::field<int>(player, CLASS);
    if ((kind != DELIA && kind != MIRI) || !client_380636d0(player, nullptr)) return;
    client_3891d510(&data_38e848a0, nullptr, kind == MIRI ? FIERY_EVASION : NO_ROW);
}
