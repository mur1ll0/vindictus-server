// Status effects of the NA that the enchant scrolls of the artifacts use and the 1.69 does not know. Names of status_effect.txt:
//   use_artifact_item_invoker      whoever uses an artifact gets another status effect (NA 180ae6280, 180ae6500): status_type, level,
//                                  cooltime (seconds), probability (of 10000; "3000;40" is the chance and the cooltime)
//   stat_percent_adder             part of a stat more (180aef0e0, 180aef240): stat_name, stat_value (0.05 is 5%)
//   vampiric_sp_aura               stamina for each blow that lands (180afb6d0, 180afb7a0): vampiric_ratio (of 10000 of the damage),
//                                  max_recovery_sp (of a blow), max_recovery_sp_total (of the whole effect)
//   total_damage_by_health_modify  the less life left, the more damage (180af7c30, 180af7c90): damage_rate1 / (life + damage_rate2)
// The virtual table of the NA has two methods more than the one of the 1.69: 5, a second pass after every effect of the player
// heard of the blow, and 8, an artifact was used. Both walks are here. The NA also raises the limit of each stat
// (180698910) in stat_percent_adder; the 1.69 has no such limit.
#include "../include/npc169.h"

SERVER(404f6290, void*, __fastcall, (void* effect, void*));                                  // Base of the status effects
SERVER(404f58e0, void*, __fastcall, (void* effect, void*, int target));                      // Who has it (1)
SERVER(404f5930, void*, __fastcall, (void* effect, void*, int target));                      // The same, when it is a player
SERVER(404f6ac0, double, __fastcall, (void* effect, void*, const char* name, float other));  // Number of the row
SERVER(404f5c50, const char*, __fastcall, (void* effect, void*, const char* name, const char* other));  // Text of the row
SERVER(404fd6d0, void*, __fastcall, (void* memory, void*, const char* name, void*(__cdecl* make)()));  // A name of status_effect.txt
SERVER(401d3890, void*, __cdecl, (unsigned bytes));
SERVER(408b7b40, float, __cdecl, (const char* text));                                        // Number at the beginning of a text
SERVER(408b7d30, const char*, __cdecl, (const char* text, const char* part));
SERVER(408b39c0, int, __cdecl, (const char* stat));                                          // Number of a stat, -1 without it
SERVER(405329b0, int, __fastcall, (void* player, void*, int stat));                          // Of the sheet
SERVER(405329a0, int, __fastcall, (void* player, void*, int stat));                          // Added by effects
SERVER(40550710, void, __fastcall, (void* player, void*, int stat, int more));
SERVER(408b3a70, bool, __cdecl, (void));                                                     // As the vampiric_aura of the 1.69 (4050f9c0) asks
SERVER(408bcca0, const char*, __fastcall, (void* text, void*));
SERVER(404f6e10, void*, __fastcall, (void* group, void*));                                   // Values it came with
SERVER(408b56b0, float, __fastcall, (void* values, void*, const char* name, float other));
using Methods = void*[7];
SERVER_DATA(40b94394, Methods);  // Methods of the effect "statue"
using RandomInt = int(__cdecl*)(int least, int most);
SERVER_DATA(40a372dc, RandomInt);

namespace {
using namespace npc;

constexpr int EFFECT_SIZE = 0x98, BEGIN = 1, END = 3, GIVES_DAMAGE = 4, ADD_STATUS = 224, GIVE_STAMINA = 607;
constexpr unsigned GROUP = 4, AMOUNT = 0x30, ATTACK_NAME = 0x60, FLAGS = 0xb4, UNHURT = 0x1a20000;
constexpr unsigned ITEM_EFFECTS = 0x29ec, POTION_EFFECTS = 0x29f0;             // Containers of a player
constexpr unsigned NODES = 0x0c, FIRST = 0x18, NODE = 0x14, NEXT = 0x12, NONE = 0xffff;
constexpr unsigned EFFECTS = 0x58, COUNT = 0x64;                               // Of a group
constexpr float EVERY = 10000.0f;

struct Invoker {
    unsigned char base[EFFECT_SIZE];
    float cooltime, next;
    int level, chance;
};
struct Percent {
    unsigned char base[EFFECT_SIZE];
    int stat, added;
};
struct Vampiric {
    unsigned char base[EFFECT_SIZE];
    float ratio, most, left;
    bool limited;
};
struct ByHealth {
    unsigned char base[EFFECT_SIZE];
    float rate, more;
};

Methods invoker_methods, percent_methods, vampiric_methods, by_health_methods;

float number(void* effect, const char* name, float other) { return static_cast<float>(server_404f6ac0(effect, nullptr, name, other)); }

// --- use_artifact_item_invoker ---

void __fastcall invoker_begin(Invoker* effect, void*, int) {
    effect->level = server::whole(number(effect, "level", 0.0f));
    effect->cooltime = number(effect, "cooltime", -1.0f);
    effect->chance = 0;
    effect->next = 0.0f;
    const char* text = server_404f5c50(effect, nullptr, "probability", "");
    if (!text || !*text) return;
    effect->chance = server::whole(server_408b7b40(text));
    while (*text && *text != ';') ++text;
    if (*text && text[1]) effect->cooltime = server_408b7b40(text + 1);
}

void artifact_used(Invoker* effect) {
    if (effect->cooltime > 0.0f && effect->next > now()) return;
    if (data_40a372dc(1, 10000) > effect->chance) return;
    // The last word but one leaves it for the next think of the container, as the invokers of the 1.69 do (40507ac0).
    if (void* owner = server_404f58e0(effect, nullptr, 1))
        ask<int>(owner, ADD_STATUS, server_404f5c50(effect, nullptr, "status_type", ""), effect->level, owner, 1, 0);
    effect->next = now() + effect->cooltime;
}

// --- stat_percent_adder ---

void __fastcall percent_begin(Percent* effect, void*, int) {
    effect->stat = -1, effect->added = 0;
    void* player = server_404f5930(effect, nullptr, 1);
    if (!player) return;
    effect->stat = server_408b39c0(server_404f5c50(effect, nullptr, "stat_name", ""));
    if (effect->stat < 0) return;
    const float part = number(effect, "stat_value", 0.0f);
    effect->added = server::whole(static_cast<float>(server_405329b0(player, nullptr, effect->stat)) * part +
                                  static_cast<float>(server_405329a0(player, nullptr, effect->stat)) * part);
    server_40550710(player, nullptr, effect->stat, effect->added);
}
void __fastcall percent_end(Percent* effect, void*, int) {
    void* player = server_404f5930(effect, nullptr, 1);
    if (player && effect->stat >= 0) server_40550710(player, nullptr, effect->stat, -effect->added);
}

// --- vampiric_sp_aura ---

void __fastcall vampiric_begin(Vampiric* effect, void*, int) {
    effect->ratio = number(effect, "vampiric_ratio", 100.0f) / EVERY;
    effect->most = number(effect, "max_recovery_sp", 1250.0f);
    effect->left = number(effect, "max_recovery_sp_total", -1.0f);
    if (void* values = server_404f6e10(field<void*>(effect, GROUP), nullptr)) effect->left = server_408b56b0(values, nullptr, "total_recovery_sp", -1.0f);
    effect->limited = effect->left >= 0.0f;
}

void landed(Vampiric* effect, void* damage, void* target) {
    void* player = server_404f5930(effect, nullptr, 1);
    if (!player || !target) return;
    if (server_408b3a70() && server_408b7d30(server_408bcca0(&field<unsigned char>(damage, ATTACK_NAME), nullptr), "_super_power_attack_")) return;
    if (is_dead(target)) return;
    if (ask<bool>(target, IS_NPC) && (field<unsigned>(target, FLAGS) & UNHURT)) return;
    float amount = field<float>(damage, AMOUNT) * effect->ratio;
    if (!(amount > 1.0f)) amount = 1.0f;
    if (amount > effect->most) amount = effect->most;
    if (effect->limited) {
        if (!(effect->left > 0.0f)) return;
        if (amount > effect->left) amount = effect->left;
        effect->left -= amount;
    }
    ask(player, GIVE_STAMINA, amount, true);
}

// --- total_damage_by_health_modify ---

void __fastcall by_health_begin(ByHealth* effect, void*, int) {
    effect->rate = number(effect, "damage_rate1", 5.0f);
    effect->more = number(effect, "damage_rate2", 4.0f);
}
void __fastcall by_health_hits(ByHealth* effect, void*, void* damage, void* target) {
    if (!server_404f5930(effect, nullptr, 1) || !target || !ask<bool>(target, IS_NPC)) return;
    const int most = hidden(target, MAX_HEALTH);
    const float left = most > 0 ? static_cast<float>(hidden(target, HEALTH)) / static_cast<float>(most) : 1.0f;
    field<float>(damage, AMOUNT) *= effect->rate / (left + effect->more);
}

// Every effect of ours of one kind in a container. What `run` does never takes a group away.
template <typename Effect, typename Run>
void each(void* container, const Methods& kind, Run run) {
    if (!container) return;
    for (unsigned at = field<unsigned short>(container, FIRST); at != NONE; at = field<unsigned short>(field<unsigned char*>(container, NODES) + at * NODE, NEXT)) {
        void* group = field<void*>(field<unsigned char*>(container, NODES) + at * NODE, 0);
        for (int i = 0; group && i < field<int>(group, COUNT); ++i) {
            void* effect = field<void**>(group, EFFECTS)[i];
            if (effect && field<const void*>(effect, 0) == kind) run(static_cast<Effect*>(effect));
        }
    }
}

template <typename Effect, Methods& Kind>
void* __cdecl make() {
    void* effect = server_401d3890(sizeof(Effect));
    if (!effect) return nullptr;
    server_404f6290(effect, nullptr);
    *static_cast<void***>(effect) = Kind;
    for (unsigned at = EFFECT_SIZE; at < sizeof(Effect); at += 4) field<int>(effect, at) = 0;
    return effect;
}
}  // namespace

// A blow of who has the container landed.
ORIGINAL(404fe3d0, void, __fastcall, (void* container, void*, void* damage, void* target));
REPLACE(404fe3d0, void, __fastcall, (void* container, void*, void* damage, void* target)) {
    original_404fe3d0(container, nullptr, damage, target);
    each<Vampiric>(container, vampiric_methods, [&](Vampiric* effect) { landed(effect, damage, target); });
}

// The player uses an artifact, of either kind (4070f560 gives a status effect, 4070fd60 summons), or only asks whether it can
// be used (negative cooltime). NA 1806af820.
ORIGINAL(4053bf20, bool, __fastcall, (void* player, void*, float cooltime));
REPLACE(4053bf20, bool, __fastcall, (void* player, void*, float cooltime)) {
    const bool good = original_4053bf20(player, nullptr, cooltime);
    if (good && cooltime >= 0.0f) {
        each<Invoker>(field<void*>(player, ITEM_EFFECTS), invoker_methods, artifact_used);
        each<Invoker>(field<void*>(player, POTION_EFFECTS), invoker_methods, artifact_used);
    }
    return good;
}

// Entry of the global constructors two after the one that registers "statue".
SERVER(40a088c0, void, __cdecl, (void));
SLOT(40a3a9d8, void, __cdecl, (void)) {
    server_40a088c0();
    for (int i = 0; i < 7; ++i) invoker_methods[i] = percent_methods[i] = vampiric_methods[i] = by_health_methods[i] = data_40b94394[i];
    invoker_methods[BEGIN] = reinterpret_cast<void*>(invoker_begin);
    percent_methods[BEGIN] = reinterpret_cast<void*>(percent_begin), percent_methods[END] = reinterpret_cast<void*>(percent_end);
    vampiric_methods[BEGIN] = reinterpret_cast<void*>(vampiric_begin);
    by_health_methods[BEGIN] = reinterpret_cast<void*>(by_health_begin), by_health_methods[GIVES_DAMAGE] = reinterpret_cast<void*>(by_health_hits);
    static unsigned char memory[4][4];
    server_404fd6d0(memory[0], nullptr, "use_artifact_item_invoker", make<Invoker, invoker_methods>);
    server_404fd6d0(memory[1], nullptr, "stat_percent_adder", make<Percent, percent_methods>);
    server_404fd6d0(memory[2], nullptr, "vampiric_sp_aura", make<Vampiric, vampiric_methods>);
    server_404fd6d0(memory[3], nullptr, "total_damage_by_health_modify", make<ByHealth, by_health_methods>);
}
