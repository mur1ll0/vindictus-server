// Status effect freeze_player of the NA (180adc580 to 180adcf30), which the 1.69 does not know: the player is held in ice,
// does not answer to the keys and leaves earlier by pressing a movement key `input_count` times, as in a forced emotion.
//   input_count   times the key has to be pressed
//   matType       look: 2 is stone, anything else is ice
//   ignore_invincible   1 (the default) stops at any invincibility, 2 only at the strong one
#include "../include/server169.h"

using server::field;
using server::method;

SERVER(404f6290, void*, __fastcall, (void* effect, void*));                                 // Base of the status effects
SERVER(404f5930, void*, __fastcall, (void* effect, void*, int target));                     // Player that has it (1) or gave it (0)
SERVER(404f6ac0, double, __fastcall, (void* effect, void*, const char* name, float other));  // Number of the row
SERVER(404f5c50, const char*, __fastcall, (void* effect, void*, const char* name, const char* other));  // Text of the row
SERVER(404f6db0, void, __fastcall, (void* target, void*));                                  // Ends the effect
SERVER(404fd6d0, void*, __fastcall, (void* memory, void*, const char* name, void*(__cdecl* make)()));  // A name of status_effect.txt
SERVER(401d3890, void*, __cdecl, (unsigned bytes));
SERVER(405511d0, void, __fastcall, (void* player, void*, bool on));                         // Does not answer to the keys
SERVER(40533230, void, __fastcall, (void* player, void*, int times));                       // Keys left to press
SERVER(40117900, void, __fastcall, (void* player, void*, unsigned flags));                  // Takes flags away
SERVER(40531530, void*, __fastcall, (void* player, void*));                                 // Weapon
SERVER(4053a1d0, void*, __fastcall, (void* player, void*));                                 // Secondary weapon
SERVER(40746370, void, __fastcall, (void* binding, void*, int look));                       // Look of a weapon, networked
SERVER(402f9b80, void*, __cdecl, (int index));                                              // Player by number, from 1
using Methods = void*[7];
SERVER_DATA(40b94394, Methods);  // Methods of the effect "statue"
SERVER_DATA(40d6ee48, unsigned char*);
SERVER_DATA(40d6ee50, void*);    // Engine

namespace {
constexpr unsigned SIZE = 0x98, OWNER = 4, KEYS_LEFT = 0x2a08, KEYS_DOWN = 0xe54, KEYS_NEW = 0xe5c, NEXT_BLINK = 0x2534, FROZEN_FLAG = 0x20, TIME = 0x0c, MOST_PLAYERS = 0x14;
constexpr unsigned MOVE_KEY = 0x40, WEAPON_LOOK = 0x7d4, WEAPON_COLOURS = 0x810, SECOND_LOOK = 0x6e0, SECOND_COLOURS = 0x82d;
constexpr int BEGIN = 1, THINK = 2, END = 3, INVINCIBLE = 387, CAN_MOVE = 442, CLIENT_COMMAND_ALL = 41, NOT_COUNTING = -1;
constexpr int STONE = 3, ICE = 4;  // As the 1.69 numbers the looks; the NA has another one before them

void* methods[7];

int number(const char* text) {
    int value = 0;
    for (; *text >= '0' && *text <= '9'; ++text) value = value * 10 + (*text - '0');
    return value;
}

void hold(void* player, bool on, int look) {
    server_405511d0(player, nullptr, on);
    method<void(__fastcall*)(void*, void*, bool)>(player, CAN_MOVE)(player, nullptr, !on);
    server_40117900(player, nullptr, FROZEN_FLAG);
    // The eyes stay as they are.
    field<float>(player, NEXT_BLINK) = field<float>(data_40d6ee48, TIME) + (on ? 1000.0f : 1.5f);
    if (void* weapon = server_40531530(player, nullptr))
        server_40746370(static_cast<unsigned char*>(weapon) + WEAPON_LOOK, nullptr, on ? look : field<char>(weapon, WEAPON_COLOURS) != 0);
    if (void* weapon = server_4053a1d0(player, nullptr))
        server_40746370(static_cast<unsigned char*>(weapon) + SECOND_LOOK, nullptr, on ? look : field<char>(weapon, SECOND_COLOURS) != 0);
    // The player of the 1.69 has no networked look for the body: the clients are told.
    for (int i = 1; i <= field<int>(data_40d6ee48, MOST_PLAYERS); ++i)
        if (server_402f9b80(i) == player)
            method<void(__cdecl*)(void*, const char*, ...)>(data_40d6ee50, CLIENT_COMMAND_ALL)(data_40d6ee50, "cc_player_look %d %d", i, on ? look : 0);
}

void finish(void* effect) {
    if (void* target = field<void*>(effect, OWNER)) server_404f6db0(target, nullptr);
}

// The beginning and the end receive one word, that nothing here needs.
void __fastcall begin(void* effect, void*, int) {
    void* player = server_404f5930(effect, nullptr, 1);
    if (!player) return;
    const int level = number(server_404f5c50(effect, nullptr, "ignore_invincible", ""));
    if (method<bool(__fastcall*)(void*, void*, int)>(player, INVINCIBLE)(player, nullptr, level ? level : 1) && field<void*>(effect, OWNER)) {
        finish(effect);
        return;
    }
    server_40533230(player, nullptr, server::whole(static_cast<float>(server_404f6ac0(effect, nullptr, "input_count", 0.0f))));
    hold(player, true, number(server_404f5c50(effect, nullptr, "matType", "")) == 2 ? STONE : ICE);
}

void __fastcall think(void* effect, void*) {
    void* player = server_404f5930(effect, nullptr, 1);
    if (!player || field<int>(player, KEYS_LEFT) == NOT_COUNTING) return;
    int left = field<int>(player, KEYS_LEFT);
    if (((field<unsigned>(player, KEYS_NEW) | field<unsigned>(player, KEYS_DOWN)) & MOVE_KEY) != 0) {
        if (left > 0) --left;
        server_40533230(player, nullptr, left);
    }
    if (left) return;
    finish(effect);
    server_40533230(player, nullptr, NOT_COUNTING);
}

void __fastcall end(void* effect, void*, int) {
    if (void* player = server_404f5930(effect, nullptr, 1)) hold(player, false, 0);
}

void* __cdecl make() {
    void* effect = server_401d3890(SIZE);
    if (!effect) return nullptr;
    server_404f6290(effect, nullptr);
    *static_cast<void***>(effect) = methods;
    return effect;
}
}  // namespace

// Entry of the global constructors that registers "statue".
SERVER(40a08880, void, __cdecl, (void));
SLOT(40a3a9d0, void, __cdecl, (void)) {
    server_40a08880();
    for (int i = 0; i < 7; ++i) methods[i] = data_40b94394[i];
    methods[BEGIN] = reinterpret_cast<void*>(begin), methods[THINK] = reinterpret_cast<void*>(think), methods[END] = reinterpret_cast<void*>(end);
    static unsigned char memory[4];
    server_404fd6d0(memory, nullptr, "freeze_player", make);
}
