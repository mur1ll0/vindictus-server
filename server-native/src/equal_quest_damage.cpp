// Damage, critical blows, life of the monsters and potions of the equalized mode (NA 1801e1c20, 1801e2bd0, 1801e5da0, 180287840,
// 180248930, 180645030). Every function here is the one of the DLL, untouched, while the mode is off (TAKE_OVER).
#include "../include/equal_quest.h"
#include "../include/npc169.h"

using namespace equal_quest;
using server::field;

SERVER(40537ed0, int, __fastcall, (void* player, void*));                                       // Number in the party
SERVER(40532920, int, __fastcall, (void* player, void*, int stat));
SERVER(408a0b40, void*, __cdecl, (void));                                                       // Rules of the damage: who, against whom
SERVER(408a0b60, void, __fastcall, (void* rules, void*, void* attacker));
SERVER(408a0b70, void, __fastcall, (void* rules, void*, void* victim));
SERVER(408a7520, float, __cdecl, (void* attacker, void* victim, float coefficient, int hit));  // Balance of the monster
SERVER(408252a0, float, __fastcall, (void* player, void*));                                     // Adds to the most a critical chance can be
SERVER(40993f57, void*, __cdecl, (void* object, int, const void* from, const void* to, int));
SERVER(402f9c30, void*, __cdecl, (void));                                                       // Host of the local game
SERVER(4051d350, void*, __fastcall, (void* item, void*));                                       // Who owns it
SERVER(4051d360, void*, __fastcall, (void* item, void*));                                       // Its data
SERVER(40520b00, int, __fastcall, (void* item, void*, int level));                              // Life it gives at that level
SERVER(400fd410, int, __fastcall, (void* character, void*));                                    // Level
SERVER_DATA(40c99c20, unsigned char);   // CBaseEntity
SERVER_DATA(40c9a0e0, unsigned char);   // CBaseCombatCharacter
SERVER_DATA(40c9d068, unsigned char);   // CHeroes_AI_BaseActor
SERVER_DATA(40d6eeac, void*);           // What the server says of each player
SERVER_DATA(40f79554, unsigned*);       // Most balance, scrambled
SERVER_DATA(40f79558, unsigned char*);
SERVER_DATA(408a919f, unsigned char);   // Where 408a8940 has just asked for the additional damage

namespace {
enum Stat { DEFENCE = 2, ATTACK_SPEED = 14, ADDITIONAL = 15, CRITICAL = 16, CRITICAL_RESISTANCE = 18, BALANCE = 19 };

void* cast(void* entity, const void* to) { return entity ? server_40993f57(entity, 0, &data_40c99c20, to, 0) : nullptr; }

// What the functions of the DLL do differently while one of ours calls them. The damage of one blow is never inside another's.
int no_roll;            // 408a1040 answers 1: the balance of the player is rolled by us
int watching;           // 408a1130 leaves here whether the blow got the chance bonus of the player
bool lucky;
int critical_between;   // The blow is between a player and a monster
void* striker;
void* only_added;       // The attack of this player is only what status effects add
}  // namespace

extern "C" {
int equal_quest_roll, equal_quest_luck, equal_quest_critical;  // Flags TAKE_OVER looks at
}

// --- Balance and chance bonus, only while our 408a7740 runs the one of the DLL.
TAKE_OVER(408a1040, equal_quest_roll, float, __cdecl, (int, void*, int)) { return 1.0f; }
TAKE_OVER(408a1130, equal_quest_luck, int, __cdecl, (void* victim, int hit, float chance)) {
    const int answer = original_408a1130(victim, hit, chance);
    lucky = (answer & 0xff) != 0;
    return answer;
}

// --- Coefficient of the damage.
ORIGINAL(408a7740, float, __cdecl, (void* attacker, void* victim, int attack, int defence, int hit, void* info));
static float taken(void* attacker, void* victim, int defence, int hit) {
    constexpr int NUMBER_OF_SERVER = 16;
    constexpr float EACH = 0.00506f;
    void* rules = server_408a0b40();
    server_408a0b60(rules, nullptr, attacker);
    server_408a0b70(rules, nullptr, victim);
    float coefficient = factor.b;
    if (void* player = hero(victim)) {  // What the armour lost in this battle
        void* server = data_40d6eeac;
        const int whole = server::method<int(__fastcall*)(void*, void*, int, int)>(server, NUMBER_OF_SERVER)(server, nullptr, server_40537ed0(player, nullptr), DEFENCE);
        coefficient += static_cast<float>(whole - defence) * EACH;
    }
    void* character = cast(attacker, &data_40c9a0e0);
    return is_monster(character) ? server_408a7520(character, victim, coefficient, hit) : coefficient;
}

static float done(void* attacker, void* victim, int attack, int defence, int hit, void* info) {
    constexpr unsigned LUCKY_ATTACK = 0x2a10, LUCKY_BALANCE = 0x2a14;
    constexpr int NO_ROLL = 100;
    equal_quest_roll = equal_quest_luck = 1;
    lucky = false;
    float coefficient = original_408a7740(attacker, victim, attack, defence, hit, info);
    equal_quest_roll = equal_quest_luck = 0;
    void* player = hero(attacker);
    if (lucky && player) attack += field<int>(player, LUCKY_ATTACK);
    coefficient = attack > 0 ? coefficient + factor.a : factor.a;
    if (!player) return coefficient;

    const int most = static_cast<int>(*data_40f79554 ^ *data_40f79558 * 0x01010101u);
    const auto within = [most](int value) { return value > most ? (most < 0 ? 0 : most) : value < 0 ? 0 : value; };
    const int balance = within(server_40532920(player, nullptr, BALANCE));
    const int rolled = lucky ? within(balance + field<int>(player, LUCKY_BALANCE)) : balance;
    float before = 1.0f;  // As in the NA: with a balance of 100 the missing part counts on 1, not on the coefficient
    if (rolled != NO_ROLL) {
        before = coefficient;
        coefficient = before * original_408a1040(rolled, victim, hit);
    }
    return coefficient + static_cast<float>(static_cast<double>(static_cast<float>(most - balance) * before) * 0.005);
}

TAKE_OVER(408a7740, equal_quest_numbers, float, __cdecl, (void* attacker, void* victim, int attack, int defence, int hit, void* info)) {
    if (is_monster(attacker) && is_player(victim)) return taken(attacker, victim, defence, hit);
    if (is_player(attacker) && victim) return done(attacker, victim, attack, defence, hit, info);
    return original_408a7740(attacker, victim, attack, defence, hit, info);
}

// --- Critical blows. The NA keeps in the attacker the chance of its last test; the 1.69 has no room for it there.
namespace {
struct Chance { unsigned who; float chance; };
constexpr int CHANCES = 64;  // One per attacker; the oldest gives its place
constexpr unsigned NOBODY = 0;
Chance chances[CHANCES];
int next_chance;

unsigned handle(void* entity) {
    constexpr int HANDLE = 2;
    return *server::method<unsigned*(__fastcall*)(void*, void*)>(entity, HANDLE)(entity, nullptr) + 1;  // The one of nobody is -1
}
void keep(void* attacker, float chance) {
    const unsigned who = handle(attacker);
    if (who == NOBODY) return;
    for (int i = 0; i < CHANCES; ++i)
        if (chances[i].who == who) return void(chances[i].chance = chance);
    chances[next_chance] = {who, chance};
    next_chance = (next_chance + 1) % CHANCES;
}
float kept(void* attacker) {
    const unsigned who = handle(attacker);
    for (int i = 0; who != NOBODY && i < CHANCES; ++i)
        if (chances[i].who == who) return chances[i].chance;
    return 0.0f;
}
}  // namespace

TAKE_OVER(40812400, equal_quest_numbers, float, __fastcall, (void* rules, void*, float chance, void* attacker, void* victim)) {
    constexpr unsigned MONSTER_RESISTANCE = 0x1f4c;
    void* const player = hero(attacker);
    float own = player ? chance - static_cast<float>(added(player, CRITICAL)) / 100.0f : chance;
    int resistance = 0;
    if (is_monster(victim)) {
        if (void* monster = cast(victim, &data_40c9d068)) resistance = field<int>(monster, MONSTER_RESISTANCE);
    } else if (void* other = hero(victim)) {
        resistance = server_40532920(other, nullptr, CRITICAL_RESISTANCE);
    }
    if (resistance > 0) own -= static_cast<float>(resistance) / 100.0f;
    const float most = player ? server_408252a0(player, nullptr) / 100.0f + 0.5f : 0.5f;
    if (own > most) own = most;
    keep(attacker, own < 0.01f ? 0.01f : own);
    return original_40812400(rules, nullptr, chance, attacker, victim);
}

// 408a83b0 asks how much a critical blow multiplies.
TAKE_OVER(408122d0, equal_quest_critical, float, __fastcall, (void* rules, void*, void* attacker, char kind)) {
    const float m = original_408122d0(rules, nullptr, attacker, kind);
    if (!kind || attacker != striker || !(m > 0.0f)) return m;  // The NA would divide by 0
    float r = (m * 1.25f - 1.0f) / (m + m);
    const float chance = kept(attacker);
    if (chance <= r) r = chance;
    return (0.25f - r) * m + m;
}

TAKE_OVER(408a83b0, equal_quest_numbers, float, __cdecl, (void* attacker, void* victim, char critical, float one, float two, float three, int hit, float more)) {
    const bool between = (is_player(attacker) && is_monster(victim)) || (is_monster(attacker) && is_player(victim));
    striker = attacker;
    equal_quest_critical = between && critical;
    const float damage = original_408a83b0(attacker, victim, critical, one, two, three, hit, more);
    equal_quest_critical = 0;
    void* player = hero(victim);
    if (!player || !(factor.c > 0.0f)) return damage;
    return damage * (static_cast<float>(life_max(player)) / factor.c);  // The same part of the life, whoever it is
}

// --- Attack of the player: what the equipment gives does not count, only what status effects add.
TAKE_OVER(4081f260, equal_quest_numbers, int, __fastcall, (void* player, void*, int action)) {
    void* const outer = only_added;
    only_added = player;
    const int attack = original_4081f260(player, nullptr, action);
    only_added = outer;
    return attack;
}

bool equal_quest::number_changes(void* player, int stat, const void* caller, int* answer) {
    if (!equal_quest_numbers) return false;
    if (stat == ADDITIONAL && caller == &data_408a919f) return *answer = 0, true;
    if (player && player == only_added) return *answer = added(player, stat), true;
    return false;
}

// --- Life of the monsters: grows with the attack speed the character owns, up to a fifth. Only the most changes, as in the NA.
ORIGINAL(408522e0, int, __fastcall, (void* rows, void*, void* entity, const char* name, const char* variation));
REPLACE(408522e0, int, __fastcall, (void* rows, void*, void* entity, const char* name, const char* variation)) {
    constexpr int MOST_CHANGED = 138;
    constexpr unsigned SENT_MOST = 0x80;
    constexpr float EACH = 0.002f, MOST = 1.2f;
    const int found = original_408522e0(rows, nullptr, entity, name, variation);
    if (!equal_quest_rules || !(found & 0xff)) return found;
    void* monster = cast(entity, &data_40c9d068);
    void* player = monster ? hero(server_402f9c30()) : nullptr;
    if (!player) return found;
    float own = static_cast<float>(server_40532920(player, nullptr, ATTACK_SPEED) - added(player, ATTACK_SPEED));
    if (own <= 0.0f) own = 0.0f;
    float times = own * EACH + 1.0f;
    if (times >= MOST) times = MOST;
    const int life = server::whole(static_cast<float>(npc::hidden(monster, npc::MAX_HEALTH)) * times);
    npc::server_4002aa90(&field<unsigned char>(monster, npc::MAX_HEALTH), nullptr, life);
    int& sent = field<int>(monster, SENT_MOST);
    if (sent != life) npc::ask(monster, MOST_CHANGED, &sent), sent = life;
    return found;
}

// --- Potions: the number of the item counts as a part of the life, as if everybody had about 7143.
static int potion(void* player, int value) {
    constexpr float EACH = 0.00014f;
    return server::whole(static_cast<float>(static_cast<int>(static_cast<unsigned>(life_max(player)) * static_cast<unsigned>(value))) * EACH);
}
TAKE_OVER(40520e20, equal_quest_rules, void, __fastcall, (void* item, void*, float value)) {
    void* player = server_4051d350(item, nullptr);
    original_40520e20(item, nullptr, player ? static_cast<float>(potion(player, server::whole(value))) : value);
}
TAKE_OVER(40520c80, equal_quest_rules, void, __fastcall, (void* item, void*, int value)) {
    void* player = server_4051d350(item, nullptr);
    original_40520c80(item, nullptr, player ? potion(player, value) : value);
}
// The one for the whole party does the sum itself: whoever it healed gets the life of the mode instead.
TAKE_OVER(405229a0, equal_quest_rules, void, __fastcall, (void* item, void*)) {
    constexpr int PLAYERS = 32;
    constexpr unsigned PART = 0xd8;
    int before[PLAYERS + 1];
    const int players = npc::most_players() < PLAYERS ? npc::most_players() : PLAYERS;
    for (int i = 1; i <= players; ++i) {
        void* player = npc::player_at(i);
        before[i] = player ? npc::hidden(player, npc::HEALTH) : 0;
    }
    original_405229a0(item, nullptr);
    void* const owner = server_4051d350(item, nullptr);
    for (int i = 1; i <= players; ++i) {
        void* player = hero(npc::player_at(i));
        if (!player || player == owner || npc::hidden(player, npc::HEALTH) == before[i]) continue;
        const unsigned bits = static_cast<unsigned>(npc::hidden(server_4051d360(item, nullptr), PART));
        float part;
        server::copy(&part, &bits, sizeof part);
        const int most = life_max(player);
        const int value = server::whole(static_cast<float>(most) * part + static_cast<float>(server_40520b00(item, nullptr, server_400fd410(player, nullptr))));
        const int life = before[i] + potion(player, value);
        npc::set_health(player, life < most ? life : most);
    }
}
