// Look of ice or stone on the body of a player (cc_player_look <player> <look>, sent by freeze_player.cpp). The 1.69 has
// the material of each look but gives it only to monsters and weapons; here it goes last in the list of the player, over
// the skin and the clothes.
#include "../include/engine169.h"

using client::field;

CLIENT(380fa0c0, void*, __cdecl, (unsigned bytes));                 // Memory the list can give back
CLIENT(3808a7a0, void, __fastcall, (void* list, void*, int more));  // Room in the list
CLIENT(386c1b90, void*, __fastcall, (void* memory, void*));         // StatueParamModifier
CLIENT(386c1c10, void*, __fastcall, (void* memory, void*));         // FrozenParamModifier
CLIENT_DATA(38c8f3f4, unsigned char*);                              // List of entities

namespace {
constexpr unsigned MODIFIERS = 0x7e4, BYTES = 0x98;
constexpr int STONE = 3, PLAYERS = 33;

struct List { void** items; int room, grows, count; void** shown; };

void* looks[PLAYERS];  // The one of each player, which the list owns

void take_away(List& list, void* look) {
    for (int i = 0; i < list.count; ++i) {
        if (list.items[i] != look) continue;
        client::method<void*(__fastcall*)(void*, void*, int)>(look, 0)(look, nullptr, 1);
        for (int next = i + 1; next < list.count; ++next) list.items[next - 1] = list.items[next];
        --list.count;
        return;
    }
    // Gone already: other clothes make the whole list anew.
}

void __cdecl player_look() {
    if (engine::argument_count() != 3) return;
    const int player = engine::number(1), look = engine::number(2);
    if (player < 1 || player >= PLAYERS) return;
    void* entity = field<void*>(data_38c8f3f4, player * 0x10 + 4);
    void* before = looks[player];
    looks[player] = nullptr;
    if (!entity) return;
    List& list = field<List>(entity, MODIFIERS);
    if (before) take_away(list, before);
    void* memory = look ? client_380fa0c0(BYTES) : nullptr;
    if (!memory) return;
    looks[player] = look == STONE ? client_386c1b90(memory, nullptr) : client_386c1c10(memory, nullptr);
    if (list.count + 1 > list.room) client_3808a7a0(&list, nullptr, list.count + 1 - list.room);
    list.shown = list.items;
    list.items[list.count++] = looks[player];
}

constexpr engine::Command LIST[] = {{"cc_player_look", player_look}};
engine::Commands<sizeof(LIST) / sizeof(LIST[0])> commands;
}  // namespace

// Entry of the global constructors.
CLIENT(38aae790, void, __cdecl, (void));
SLOT(38add9dc, void, __cdecl, (void)) {
    client_38aae790();
    commands.add(LIST);
}
