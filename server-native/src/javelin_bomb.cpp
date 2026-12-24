// The javelin with a bomb of the NA server (item javelin_bomb, given by `cc_set_sub_weapon javelin_bomb 1`): the fifth kind of
// CJavelin, chosen by the name of the item (18052b700). It flies fast, explodes where it hits and the camera stays with the player.
#include "../include/npc169.h"

namespace {
using server::field;

SERVER(408bce60, const char*, __fastcall, (void* text, void*));
SERVER(40994e30, const char*, __cdecl, (const char* text, const char* part));
SERVER(4073d8d0, void*, __cdecl, (void));                                             // Effects: prepares them
SERVER(4073d900, void*, __cdecl, (void** made, const char* effect, void* on, const rope::Vector* at, bool everybody));
SERVER(40739dd0, void, __fastcall, (void* effect, void*));                            // Lets it go
SERVER(40758f60, void, __fastcall, (void* entity, void*, const char* sound, float, float*));

constexpr unsigned ITEM = 0x980, KIND = 0x9c4, SPEED = 0x9c8;
constexpr int BOMB = 5, LARGE = 4, STOPS_AT_THE_FIRST = 337;
constexpr float BOMB_SPEED = 1500;

bool is_bomb(void* javelin) { return field<int>(javelin, KIND) == BOMB; }
bool is_named(void* javelin, const char* part) {
    return server_40994e30(server_408bce60(static_cast<unsigned char*>(javelin) + ITEM, nullptr), part) != nullptr;
}
}  // namespace

ORIGINAL(405b2c90, void, __fastcall, (void* self, void*));
REPLACE(405b2c90, void, __fastcall, (void* self, void*)) {  // Spawn
    const bool other = is_named(self, "lvl2") || is_named(self, "large") || is_named(self, "catacomb") || is_named(self, "firework");
    if (!other && is_named(self, "bomb")) {
        entity::send(self, KIND, BOMB);
        npc::ask(self, STOPS_AT_THE_FIRST, true);
        entity::send(self, SPEED, BOMB_SPEED);
    }
    original_405b2c90(self, nullptr);
}

ORIGINAL(405b2010, const char**, __fastcall, (void* self, void*, const char** model));
REPLACE(405b2010, const char**, __fastcall, (void* self, void*, const char** model)) {  // 180529dc0
    if (!is_bomb(self)) return original_405b2010(self, nullptr, model);
    *model = "models/weapon/_subweapon/javelin_boom.mdl";
    return model;
}

REPLACE(405b2080, bool, __fastcall, (void* self, void*)) {  // 18052a210: the weapon has an ordinary javelin
    return field<int>(self, KIND) != LARGE && !is_bomb(self);
}

// The entity the camera of the player goes after. In 180319410 the weapon does not give it this javelin (18052a600).
ORIGINAL(40824240, void, __fastcall, (void* player, void*, void* entity));
SERVER(40993f57, void*, __cdecl, (void* object, int, const void* from, const void* to, int));  // dynamic_cast
SERVER_DATA(40c99c20, unsigned char);  // Types: CBaseEntity
SERVER_DATA(40cfc094, unsigned char);  // CJavelin
REPLACE(40824240, void, __fastcall, (void* player, void*, void* entity)) {
    void* javelin = entity ? server_40993f57(entity, 0, &data_40c99c20, &data_40cfc094, 0) : nullptr;
    if (!javelin || !is_bomb(javelin)) original_40824240(player, nullptr, entity);
}

// Entry of the virtual table of CJavelin: after it hit something. The one of the base does nothing.
SLOT(40bae4fc, void, __fastcall, (void* self, void*, void*, void*)) {  // 18052a670
    if (!is_bomb(self)) return;
    const rope::Vector at = rope::origin(self);
    void* effect = nullptr;
    server_4073d8d0();
    server_4073d900(&effect, "effects/monster/S3_rupacitus/javelin_boom_hit.efx", self, &at, false);
    if (effect) server_40739dd0(effect, nullptr);
    server_40758f60(self, nullptr, "Player.StickyBomb.Explode", 0.0f, nullptr);
}
