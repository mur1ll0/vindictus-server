// `cc_set_sub_weapon <item> <count>` and `cc_set_sub_weapon_time <item> <count> <seconds>` of the NA server (1806cc4e0,
// 1806cc580; CHeroesPlayer.c:10089): the map hands a secondary weapon over, and takes it back when the time ends.
#include "../include/sub_weapon_time.h"
#include "../include/npc169.h"

namespace {
using namespace npc;

SERVER(40187800, void*, __cdecl, (void));                                        // Player who sent the command
SERVER(4055a360, void, __fastcall, (void* player, void*, const char* name, int count));  // Gives the secondary weapon
SERVER(405326c0, void, __fastcall, (void* player, void*, bool given));
SERVER(405326d0, const char*, __fastcall, (void* player, void*));                // Item of the secondary weapon
SERVER(4081f020, int, __fastcall, (void* player, void*));                        // Place of the secondary weapon
SERVER(400fd2b0, void*, __fastcall, (void* player, void*, int place));
SERVER(400fd220, int, __fastcall, (void* player, void*, int type));              // Ammunition
SERVER(400fd1e0, void, __fastcall, (void* player, void*, int count, int type));
SERVER(40994755, int, __cdecl, (const char* a, const char* b));                  // Without case
SERVER(40994f61, double, __cdecl, (const char* text));
SERVER(408bc430, void*, __fastcall, (void* self, void*, const char* name, void* run, const char* help, int flags, void* complete));

constexpr int ARGUMENT_COUNT = 52, ARGUMENT = 53, PRIMARY_AMMO = 409, PLAYERS = 33;
constexpr unsigned ENTITY = 0x3fff;

struct { unsigned player; float until; int count; } lent[PLAYERS];
struct Command { unsigned char raw[0x40]; } commands[2];

int number(int argument) { return server::whole(static_cast<float>(server_40994f61(ask<const char*>(data_40d6ee50, ARGUMENT, argument)))); }

void* give(int arguments) {
    void* player = ask<int>(data_40d6ee50, ARGUMENT_COUNT) > arguments ? server_40187800() : nullptr;
    if (!player || !rope::is_player(player)) return nullptr;
    server_4055a360(player, nullptr, ask<const char*>(data_40d6ee50, ARGUMENT, 1), number(2));
    server_405326c0(player, nullptr, true);
    return player;
}

void __cdecl set_sub_weapon() { give(2); }

int charges(void* player) {
    const int place = server_4081f020(player, nullptr);
    void* weapon = place == -1 ? nullptr : server_400fd2b0(player, nullptr, place);
    return weapon ? server_400fd220(player, nullptr, ask<int>(weapon, PRIMARY_AMMO)) : 0;
}

// More of the same than the map would lend: only from the chests we open in the map of the Eochaid (chain_chests.cpp), so the
// NA has no such case. The chest up the cliff does not take three hooks away to give one.
bool has_more(void* player) {
    const char *held = server_405326d0(player, nullptr), *item = ask<const char*>(data_40d6ee50, ARGUMENT, 1);
    if (!rope::is_player(player) || !held || !item || server_40994755(held, item)) return false;
    return charges(player) > number(2);
}

void __cdecl set_sub_weapon_time() {
    if (void* player = ask<int>(data_40d6ee50, ARGUMENT_COUNT) > 3 ? server_40187800() : nullptr; player && has_more(player)) return;
    void* player = give(3);
    const unsigned handle = player ? rope::handle_of(player) : 0;
    const int seconds = player ? number(3) : 0;
    if (seconds > 0 && (handle & ENTITY) < PLAYERS) lent[handle & ENTITY] = {handle, now() + static_cast<float>(seconds), number(2)};
}
}  // namespace

void sub_weapon::look_at(void* player) {
    const unsigned handle = rope::handle_of(player);
    if ((handle & ENTITY) >= PLAYERS) return;
    auto& loan = lent[handle & ENTITY];
    if (loan.until <= 0.0f || loan.player != handle) return;
    void* weapon = server_400fd2b0(player, nullptr, server_4081f020(player, nullptr));
    if (!weapon) return;
    const int type = ask<int>(weapon, PRIMARY_AMMO);
    if (server_400fd220(player, nullptr, type) > loan.count) {  // Another chest filled it since: no longer the loan
        loan.until = 0.0f;
        return;
    }
    if (now() < loan.until && server_400fd220(player, nullptr, type) > 0) return;
    server_400fd1e0(player, nullptr, 0, type);
    loan.until = 0.0f;
}

SERVER(40a04f20, void, __cdecl, (void));
SLOT(40a3a348, void, __cdecl, (void)) {
    server_40a04f20();
    server_408bc430(&commands[0], nullptr, "cc_set_sub_weapon", reinterpret_cast<void*>(set_sub_weapon), "", 0, nullptr);
    server_408bc430(&commands[1], nullptr, "cc_set_sub_weapon_time", reinterpret_cast<void*>(set_sub_weapon_time), "", 0, nullptr);
}
