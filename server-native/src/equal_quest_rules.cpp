// What the equalized mode of the NA forbids or skips.
#include "../include/equal_quest.h"
#include "../include/npc169.h"

using server::field;

SERVER(408bcca0, const char*, __fastcall, (void* text, void*));
SERVER(408b7a50, int, __cdecl, (const char* a, const char* b, int letters));  // Compares ignoring the case
SERVER(40118100, void*, __fastcall, (void* entity, void*, void* think, float when, const char* context));
SERVER(401181b0, void, __fastcall, (void* entity, void*, float when, const char* context));
SERVER(40993f57, void*, __cdecl, (void* object, int, const void* from, const void* to, int));
SERVER_DATA(40c99c20, unsigned char);  // CBaseEntity
SERVER_DATA(40c9d068, unsigned char);  // CHeroes_AI_BaseActor

static bool starts(const char* text, const char* with) {
    int letters = 0;
    while (with[letters]) ++letters;
    return text && !server_408b7a50(text, with, letters);
}

// Two families of stimulants have no effect, neither when used nor when brought from the sector before (NA 180af1df0).
ORIGINAL(404feee0, int, __fastcall, (void* effects, void*, void* effect, int, int, int));
REPLACE(404feee0, int, __fastcall, (void* effects, void*, void* effect, int one, int two, int three)) {
    constexpr unsigned NAME = 4;
    constexpr int REFUSED = -1;
    if (equal_quest_rules && effect) {
        const char* name = server_408bcca0(&field<unsigned char>(effect, NAME), nullptr);
        if (starts(name, "weapon_stim") || starts(name, "buff_powerup_comback")) return REFUSED;
    }
    return original_404feee0(effects, nullptr, effect, one, two, three);
}

// The torch that revives stands there and does nothing (NA 180a7b290).
ORIGINAL(404e0260, void, __fastcall, (void* torch, void*));
REPLACE(404e0260, void, __fastcall, (void* torch, void*)) {
    constexpr float NEVER = -1.0f;
    original_404e0260(torch, nullptr);
    if (!equal_quest_rules) return;
    server_40118100(torch, nullptr, nullptr, 0.0f, nullptr);
    server_401181b0(torch, nullptr, NEVER, nullptr);
}

// An item that revives does not fill the skill points, but for the one of the mode (NA 18063c2a0).
static bool no_bonus;
ORIGINAL(4051bf80, void, __cdecl, (int, const char* item, void* results));
REPLACE(4051bf80, void, __cdecl, (int unused, const char* item, void* results)) {
    no_bonus = equal_quest_rules && !starts(item, "cash_revive_equal_quest");
    original_4051bf80(unused, item, results);
    no_bonus = false;
}
ORIGINAL(40532710, void, __fastcall, (void* player, void*, float points, int as_it_is));
REPLACE(40532710, void, __fastcall, (void* player, void*, float points, int as_it_is)) {
    constexpr float REVIVED = 500.0f;
    if (no_bonus && points == REVIVED) return;
    original_40532710(player, nullptr, points, as_it_is);
}

// The record of the battle does not survive a fall, and nothing of the character goes to the next sector (NA 18069e450,
// 18069d210, 1806bb860, 1806bbc60).
ORIGINAL(40684970, void, __cdecl, (int player, void* record));
REPLACE(40684970, void, __cdecl, (int player, void* record)) {
    if (!equal_quest_rules) original_40684970(player, record);
}
ORIGINAL(40684350, void, __cdecl, (int player, void* record));
REPLACE(40684350, void, __cdecl, (int player, void* record)) {
    if (!equal_quest_rules) original_40684350(player, record);
}
ORIGINAL(405573d0, int, __fastcall, (void* player, void*));
REPLACE(405573d0, int, __fastcall, (void* player, void*)) { return equal_quest_rules ? 0 : original_405573d0(player, nullptr); }
ORIGINAL(405540e0, int, __fastcall, (void* player, void*));
REPLACE(405540e0, int, __fastcall, (void* player, void*)) { return equal_quest_rules ? 0 : original_405540e0(player, nullptr); }

// No transformation into paladin or dark knight, no pet (NA 18020bf00, 180a210d0).
ORIGINAL(407409d0, int, __fastcall, (void* rules, void*));
REPLACE(407409d0, int, __fastcall, (void* rules, void*)) { return equal_quest_rules ? 0 : original_407409d0(rules, nullptr); }
ORIGINAL(406d6ae0, int, __cdecl, (void));
REPLACE(406d6ae0, int, __cdecl, (void)) { return equal_quest_rules ? 0 : original_406d6ae0(); }

// The fight does not hold the doors between sectors (NA 180b34aa0).
ORIGINAL(4068f170, void, __fastcall, (void* status, void*));
REPLACE(4068f170, void, __fastcall, (void* status, void*)) {
    if (!equal_quest_rules) original_4068f170(status, nullptr);
}

// A monster that walks or runs does not hurt who touches it: its hit boxes are turned on by CAI_BaseNPC, that every monster of the
// game asks last (NA 1805783f0). Only this last step is skipped, so what is done before for any event still is.
ORIGINAL(4003e920, void, __fastcall, (void* monster, void*, const int* event));
REPLACE(4003e920, void, __fastcall, (void* monster, void*, const int* event)) {
    constexpr int HIT_BOX_GROUP = 0x4b, EXACT_HIT_BOX_GROUP = 0x4c, WALK = 7, RUN = 11;
    constexpr unsigned IDEAL_ACTIVITY = 0xd34;
    if (equal_quest_rules && (*event == HIT_BOX_GROUP || *event == EXACT_HIT_BOX_GROUP)) {
        const int activity = field<int>(monster, IDEAL_ACTIVITY);
        if ((activity == WALK || activity == RUN) && server_40993f57(monster, 0, &data_40c99c20, &data_40c9d068, 0)) return;
    }
    original_4003e920(monster, nullptr, event);
}
