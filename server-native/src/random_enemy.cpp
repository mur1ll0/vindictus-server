// AE_HEROES_RANDOM_CHOOSE_PLAYER_ENEMY of the NA (CAI_ScriptBehavior 180511b20): the monster turns to any other player alive that the
// action now running reaches.
#include "../include/npc169.h"
#include "../../client-native/include/anim_events.h"

SERVER(407fbab0, void*, __cdecl, (int));                                         // Actions of the scripts
SERVER(407fb6a0, void*, __fastcall, (void* actions, void*, const char* name));
SERVER(407f9da0, float, __fastcall, (void* action, void*));                      // From how far
SERVER(407f9de0, float, __fastcall, (void* action, void*));                      // Up to how far
SERVER(400299d0, float, __fastcall, (void* self, void*, void* other));           // Distance between them
SERVER(408bccb0, const char*, __fastcall, (void* text, void*));
SERVER(40993f57, void*, __cdecl, (void* object, int, const void* from, const void* to, int));  // dynamic_cast
SERVER_DATA(40cef828, unsigned char);                                            // Types: Action
SERVER_DATA(40cef854, unsigned char);                                            // NPCAction

namespace {
using namespace npc;

constexpr int GET_ENEMY = 115, MOST_PLAYERS = 64;
constexpr unsigned NPC = 4, CURRENT = 0xac, ORDERS = 0xc8, HOW_MANY = 0xd4, ORDER = 0x28;
int on_random;

void choose_any(void* behavior) {
    void* self = field<void*>(behavior, NPC);
    float least = -1.0f, most = -1.0f;
    const int current = field<int>(behavior, CURRENT);
    unsigned char* orders = field<unsigned char*>(behavior, ORDERS);
    if (current >= 0 && current < field<int>(behavior, HOW_MANY) && orders) {
        void* found = server_407fb6a0(server_407fbab0(1), nullptr, server_408bccb0(orders + current * ORDER, nullptr));
        if (void* action = server_40993f57(found, 0, &data_40cef828, &data_40cef854, 0)) least = server_407f9da0(action, nullptr), most = server_407f9de0(action, nullptr);
    }
    void* players[MOST_PLAYERS];
    int count = 0;
    for (int i = 0; i < most_players() && count < MOST_PLAYERS; ++i) {  // From 0, as in the NA: the last place never comes in
        void* player = player_at(i);
        if (!player || is_dead(player) || ask<void*>(self, GET_ENEMY) == player) continue;
        const float away = server_400299d0(self, nullptr, player);
        if ((least < 0.0f || least <= away) && (most < 0.0f || away <= most)) players[count++] = player;
    }
    if (count) ask(self, SET_ENEMY, players[any_of(count)], true);
}
}  // namespace

ORIGINAL(4039bd00, void, __cdecl, (void));  // Names of the orders, tasks and events of the behavior
REPLACE(4039bd00, void, __cdecl, (void)) {
    original_4039bd00();
    server_40071a30("AE_HEROES_RANDOM_CHOOSE_PLAYER_ENEMY", on_random = server_401683e0("AE_HEROES_RANDOM_CHOOSE_PLAYER_ENEMY"));
}

ORIGINAL(4039caf0, void, __fastcall, (void* self, void*, const anim_event::Event* event));  // Virtual 71 of CAI_ScriptBehavior
REPLACE(4039caf0, void, __fastcall, (void* self, void*, const anim_event::Event* event)) {
    if (on_random && event->id == on_random) return choose_any(self);
    original_4039caf0(self, nullptr, event);
}
