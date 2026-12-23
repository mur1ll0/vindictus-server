// The Furymace taking the blows in (cc_absorb_damage <entity> <on> <limit> <taken>, sent by furymace.cpp of the server; in
// the NA, three fields of its network class): the second texture of its armor grows with the damage (NA 1815e70f0).
#include "../include/engine169.h"
#include "../include/texture_transition.h"

CLIENT(38054ef0, void*, __cdecl, (int entity));

namespace {
void __cdecl absorb_damage() {
    if (engine::argument_count() != 5) return;
    void* entity = client_38054ef0(engine::number(1));
    if (entity) texture_transition::follow(entity, engine::number(2) == 1, static_cast<float>(engine::number(3)), static_cast<float>(engine::number(4)));
}

constexpr engine::Command LIST[] = {{"cc_absorb_damage", absorb_damage}};
engine::Commands<sizeof(LIST) / sizeof(LIST[0])> commands;
}  // namespace

// Entry of the global constructors.
CLIENT(38aae7c0, void, __cdecl, (void));
SLOT(38add9e0, void, __cdecl, (void)) {
    client_38aae7c0();
    commands.add(LIST);
}
