// Animation events of the NA on the server side (anim_events.h).
#include "server169.h"
#include "../../client-native/include/anim_events.h"

using namespace anim_event;

SERVER(40168370, int, __cdecl, (const char* name, int id, unsigned kind));   // Adds an event, unless the name or the number is taken
SERVER(40552570, void, __fastcall, (void* player, void*, bool on));          // The movement of the animation is scaled
SERVER(40868cc0, void, __fastcall, (void* weapon, void*, const char* name)); // Plays a sequence of the weapon from its start

ORIGINAL(40168440, void, __cdecl, (void));
REPLACE(40168440, void, __cdecl, (void)) {
    original_40168440();
    for (const Entry& e : EVENTS) server_40168370(e.name, e.id, e.kind);
}

// Event of the animation of who holds the weapon (CWeaponHeroesBase virtual 436)
ORIGINAL(40868520, void, __fastcall, (void* self, void*, const Event* event, void* holder));
REPLACE(40868520, void, __fastcall, (void* self, void*, const Event* event, void* holder)) {
    if (!on_weapon<0x72c / 4, 0x730 / 4>(self, event, server_40868cc0)) original_40868520(self, nullptr, event, holder);
}

// Event of the animation of a player: the pull of the rope to a monster stretches only its last part (NA 1806a3db0).
ORIGINAL(40560e10, int, __fastcall, (void* player, void*, const Event* event));
REPLACE(40560e10, int, __fastcall, (void* player, void*, const Event* event)) {
    if (!event || event->id != ROPEDASH_MOVE_SCALE) return original_40560e10(player, nullptr, event);
    server_40552570(player, nullptr, Words(event->options).integer(0) != 0);
    return 1;
}
