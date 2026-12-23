// Animation events of the NA on the client side (anim_events.h).
#include "anim_events.h"

using namespace anim_event;

CLIENT(380c0790, void, __cdecl, (const char* name, int id, unsigned kind));  // Adds an event, unless the name or the number is taken
CLIENT(3881fea0, void, __fastcall, (void* weapon, void*, const char* name)); // Plays a sequence of the weapon from its start

ORIGINAL(380c0860, void, __cdecl, (void));
REPLACE(380c0860, void, __cdecl, (void)) {
    original_380c0860();
    for (const Entry& e : EVENTS) client_380c0790(e.name, e.id, e.kind);
}

// Event of the animation of who holds the weapon (C_WeaponHeroesBase virtual 416)
ORIGINAL(3881f820, void, __fastcall, (void* self, void*, const Event* event, void* holder));
REPLACE(3881f820, void, __fastcall, (void* self, void*, const Event* event, void* holder)) {
    if (!on_weapon<0x698 / 4, 0x69c / 4>(self, event, client_3881fea0)) original_3881f820(self, nullptr, event, holder);
}
