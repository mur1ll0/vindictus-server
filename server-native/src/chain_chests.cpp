// The two chests with hooks on the floor of the map 3_19 (Eochaid).
//
// A RULE OF OURS, not of the NA (the operator's decision of 2026-12-24). Both maps have them, switched off. The 1.69 opened
// them with the animation `eochaid_pm_change_lv2`; the NA of today commented those lines out, and only the chest up the cliff
// gives a hook. Here they are open for as long as he is infected, which is when a hook holds him. The map gives three
// `hookshot_eochaid_normal`, that ask for three players pulling at once; here they are three `hookshot_eochaid`, the kind of
// the chest up the cliff: one rope is enough, and there are three throws. The map itself closes a chest that was
// touched and opens it again ten seconds later.
#include "../include/chain_chests.h"
#include "../include/npc169.h"

namespace {
SERVER(401523e0, void*, __fastcall, (void* list, void*, void* after, const char* name, void*, void*, void*, void*));
SERVER(40130520, void, __fastcall, (void* queue, void*, void* target, const char* input, float delay, void* activator, void* caller, int output));
SERVER(40130ac0, void, __fastcall, (void* queue, void*, void* caller));  // Forgets the outputs of an entity still waiting for their time
SERVER_DATA(40cb3740, void*);                                            // Entities
SERVER_DATA(40cadc90, unsigned char);                                    // The queue of outputs
SERVER_DATA(40af652c, void*);                                            // Table of CTriggerGiveSubWeapon

constexpr int ENABLE = 244, DISABLE = 245;
constexpr unsigned DISABLED = 0x4a0, ITEM = 0x610;
constexpr const char* HOOK = "hookshot_eochaid";
constexpr struct { const char *trigger, *light; } CHESTS[] = {{"trigger_givehook1", "effect_stickybomb1"}, {"trigger_givehook2", "effect_stickybomb2"}};

void* named(const char* name) { return server_401523e0(data_40cb3740, nullptr, nullptr, name, nullptr, nullptr, nullptr, nullptr); }

void* trigger_named(const char* name) {
    void* trigger = named(name);
    return trigger && *static_cast<void**>(trigger) == &data_40af652c ? trigger : nullptr;
}

void light(const char* name, const char* input) {
    if (void* beam = named(name)) server_40130520(&data_40cadc90, nullptr, beam, input, 0.0f, nullptr, nullptr, 0);
}
}  // namespace

void chain_chests::open() {
    for (const auto& chest : CHESTS) {
        void* trigger = trigger_named(chest.trigger);
        if (!trigger) continue;
        server::field<const char*>(trigger, ITEM) = HOOK;
        if (server::field<bool>(trigger, DISABLED)) npc::ask(trigger, ENABLE);
        light(chest.light, "TurnOn");
    }
}

void chain_chests::close() {
    for (const auto& chest : CHESTS) {
        void* trigger = trigger_named(chest.trigger);
        if (!trigger) continue;
        server_40130ac0(&data_40cadc90, nullptr, trigger);  // One touched a moment ago would open again
        if (!server::field<bool>(trigger, DISABLED)) npc::ask(trigger, DISABLE);
        light(chest.light, "TurnOff");
    }
}
