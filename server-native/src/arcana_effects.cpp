// Status effects and commands of the battle against npc_arcana (NA 180816a60 to 180816d90, 18081b180 to 18081b450, 1806ce370).
//   tie_up            the player can only move and kick
//   arcana_infighter  the next strong attack breaks the monster: attack_count (how much), add_damage
#include "../../client-native/include/rope_conditions.h"
#include "../include/arcana.h"

namespace {
using namespace npc;
using namespace arcana;

SERVER(404f6290, void*, __fastcall, (void* effect, void*));                                  // Base of the status effects
SERVER(404f5930, void*, __fastcall, (void* effect, void*, int target));                      // Player that has it (1)
SERVER(404f6ac0, double, __fastcall, (void* effect, void*, const char* name, float other));  // Number of the row
SERVER(404fd6d0, void*, __fastcall, (void* memory, void*, const char* name, void*(__cdecl* make)()));  // A name of status_effect.txt
SERVER(401d3890, void*, __cdecl, (unsigned bytes));
SERVER(405380a0, void*, __fastcall, (void* player, void*));                                  // State of the actions
SERVER(407ec1d0, int, __fastcall, (void* state, void*, const char* action));
SERVER(40187800, void*, __cdecl, (void));                                                    // Player who sent the command
SERVER(408bc430, void*, __fastcall, (void* self, void*, const char* name, void* run, const char* help, int flags, void* complete));
using Methods = void*[6];
SERVER_DATA(40b94394, Methods);  // Methods of the effect "statue"
SERVER(407f4800, int, __fastcall, (void* map, void*, const rope::ByName* entry));            // As_Cond_*: number of a name
SERVER(407f4870, int, __fastcall, (void* map, void*, const rope::ById* entry));              // As_Cond_*: name of a number
SERVER_DATA(40f5d430, unsigned char);
SERVER_DATA(40f5d44c, unsigned char);

constexpr int EFFECT_SIZE = 0x98, BEGIN = 1, END = 3, GIVES_DAMAGE = 4, ARGUMENT_COUNT = 52, ARGUMENT = 53;
constexpr unsigned STRONG_ATTACK = 0x33, CAN_USE_ITEMS = 0x21a4;  // Of an attack; of a player
constexpr const char* TIED = "confinement_player";
constexpr const char* INFIGHTER = "infighter_player";

struct Infighter {
    unsigned char base[EFFECT_SIZE];
    int count;
    float more;
};

void *tie_methods[6], *infighter_methods[6];

int number(const char* text) {
    const bool negative = text && *text == '-';
    int value = 0;
    for (text += negative; text && *text >= '0' && *text <= '9'; ++text) value = value * 10 + (*text - '0');
    return negative ? -value : value;
}

// --- Effects ---

void only_kick(void* effect, bool on) {
    if (void* player = server_404f5930(effect, nullptr, 1)) rope::set_only_kick(player, on);
}
// The beginning and the end receive one word, that nothing here needs.
void __fastcall tie(void* effect, void*, int) { only_kick(effect, true); }     // 180816a60
void __fastcall untie(void* effect, void*, int) { only_kick(effect, false); }  // 180816a90

void __fastcall infighter_begin(Infighter* effect, void*, int) {  // 180816b00
    effect->count = server::whole(static_cast<float>(server_404f6ac0(effect, nullptr, "attack_count", 0.0f)));
    effect->more = static_cast<float>(server_404f6ac0(effect, nullptr, "add_damage", 0.0f));
}

void __fastcall infighter_hits(Infighter* effect, void*, void* damage, void* target) {  // 180816b50
    if (!is_arcana(target) || !static_cast<Arcana*>(target)->infighter_break) return;
    void* player = server_404f5930(effect, nullptr, 1);
    void* attack = player ? attack_of(player, damage) : nullptr;
    if (!attack || !field<bool>(attack, STRONG_ATTACK)) return;
    rope::command(player, "cc_arcana_infighter_attack_effect");
    add_breaks(static_cast<Arcana*>(target), effect->count);
    field<float>(damage, AMOUNT) += effect->more;
    remove_status(player, INFIGHTER, -1);
}

void* __cdecl make_tie() {
    void* effect = server_401d3890(EFFECT_SIZE);
    if (!effect) return nullptr;
    server_404f6290(effect, nullptr);
    *static_cast<void***>(effect) = tie_methods;
    return effect;
}
void* __cdecl make_infighter() {
    auto* effect = static_cast<Infighter*>(server_401d3890(sizeof(Infighter)));
    if (!effect) return nullptr;
    server_404f6290(effect, nullptr);
    *reinterpret_cast<void***>(effect) = infighter_methods;
    effect->count = 0;
    effect->more = 0;
    return effect;
}

// --- Commands ---

bool one_argument(int* value) {
    if (ask<int>(data_40d6ee50, ARGUMENT_COUNT) != 2) return false;
    *value = number(ask<const char*>(data_40d6ee50, ARGUMENT, 1));
    return true;
}

void __cdecl shooting_mode() {  // Of every player
    int on;
    if (!one_argument(&on)) return;
    for (int i = 1; i <= most_players(); ++i) {
        void* player = player_at(i);
        if (!player) continue;
        if (on != 1) {
            remove_status(player, TIED, 1);
            continue;
        }
        add_status(player, TIED);
        if (void* state = server_405380a0(player, nullptr)) server_407ec1d0(state, nullptr, "BattleIdle");
        rope::command(player, "cl_attack_keyclear;");
    }
}

void __cdecl reconnect_shooting_mode() {  // Of the player whose camera went to the place, also of one who came back
    int on;
    void* player = one_argument(&on) ? server_40187800() : nullptr;
    if (!player || !rope::is_player(player)) return;
    if (on == 1) add_status(player, TIED);
    else remove_status(player, TIED, 1);
}

void __cdecl target_input() {
    if (Arcana* boss = first()) input(boss);
}

void __cdecl item_skill_useable() {
    int on;
    void* player = one_argument(&on) ? server_40187800() : nullptr;
    if (player && rope::is_player(player)) field<bool>(player, CAN_USE_ITEMS) = on == 1;
}

struct { const char* name; void(__cdecl* run)(); } constexpr COMMANDS[] = {
    {"arcana_shooting_mode", shooting_mode}, {"arcana_reconnet_shooting_mode", reconnect_shooting_mode},  // Spelled so in the NA
    {"arcana_target_input", target_input}, {"item_skill_useable", item_skill_useable},
};
struct Command { unsigned char raw[0x40]; } commands[4];
}  // namespace

void arcana::add_status(void* player, const char* name) {
    if (ask<int>(player, FIND_STATUS, name, 1) < 0) ask<int>(player, ADD_STATUS, name, 1, static_cast<void*>(nullptr), 0, 0);
}
void arcana::remove_status(void* player, const char* name, int level) {
    const int at = ask<int>(player, FIND_STATUS, name, level);
    if (at >= 0) ask(player, REMOVE_STATUS, at, 0);
}

void arcana::register_effects() {
    for (int i = 0; i < 6; ++i) tie_methods[i] = infighter_methods[i] = data_40b94394[i];
    tie_methods[BEGIN] = reinterpret_cast<void*>(tie), tie_methods[END] = reinterpret_cast<void*>(untie);
    infighter_methods[BEGIN] = reinterpret_cast<void*>(infighter_begin), infighter_methods[GIVES_DAMAGE] = reinterpret_cast<void*>(infighter_hits);
    static unsigned char tie_memory[4], infighter_memory[4];
    server_404fd6d0(tie_memory, nullptr, "tie_up", make_tie);
    server_404fd6d0(infighter_memory, nullptr, "arcana_infighter", make_infighter);
    int next = 0;
    for (const auto& c : COMMANDS) server_408bc430(&commands[next++], nullptr, c.name, reinterpret_cast<void*>(c.run), "", 0, nullptr);
}

// Entry of the global constructors right after the one that fills the names of the conditions. The action tables ask for this one
// in both DLLs, with the number of client-native/include/condition_sets.h.
SERVER(40a192d0, void, __cdecl, (void));
SLOT(40a3c674, void, __cdecl, (void)) {
    server_40a192d0();
    constexpr rope::ByName ONLY_KICK = {"As_Cond_Only_Kick", conditions::ONLY_KICK};
    constexpr rope::ById NUMBER = {ONLY_KICK.id, ONLY_KICK.name};
    server_407f4800(&data_40f5d430, nullptr, &ONLY_KICK);
    server_407f4870(&data_40f5d44c, nullptr, &NUMBER);
}
