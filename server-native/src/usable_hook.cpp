// trigger_usable_hook (CTriggerUsableHook of the NA server, 180d019f0 to 180d0be40): the area where the rope of the player
// can be used. While the player is inside, it chooses the anchor and tells the weapon and the client about it.
#include "../include/linkrope.h"
#include "../include/habitant.h"
#include "../../client-native/include/rope_conditions.h"

namespace {
using namespace entity;
using namespace rope;

struct Trigger {
    unsigned char base[0x60c];  // CTriggerMultiple
    int max_distance;
    bool direct, cancel_enable, by_aiming;
    const char* target_class;
};

SERVER(402e6870, void*, __fastcall, (void* self, void*));                 // CTriggerMultiple: constructor
SERVER(402e6d10, void, __fastcall, (void* self, void*, void* entity));    // Starts to touch
SERVER(402ec840, void, __fastcall, (void* self, void*, void* entity));    // Stops touching
SERVER(402ec7f0, void, __fastcall, (void* self, void*, void* entity));    // Touches, once per tick
SERVER(405380a0, void*, __fastcall, (void* player, void*));               // State of the actions
SERVER(407ef540, bool, __fastcall, (void* state, void*, const char* action, int, bool));
SERVER(40151b20, void*, __fastcall, (void* list, void*, void* after, const char* class_name));
SERVER(400d44a0, int, __fastcall, (void* entity, void*, const char* attachment));
SERVER(400cfce0, bool, __fastcall, (void* entity, void*, int attachment, Vector* position, Vector* angles));
SERVER_DATA(40cb3740, void*);                                             // List of entities
SERVER_DATA(40aeed94, void*);                                             // Virtual table of CTriggerMultiple
SERVER_DATA(40ce2d1c, DataMap);                                           // Its key table

constexpr const char* CLASS = "CTriggerUsableHook";
constexpr int START_TOUCH = 117, END_TOUCH = 119, MULTI_TOUCH = 259;

Table<262> table;
Field fields[] = {
    key(FieldType::Integer, "m_maxRopeDistance", __builtin_offsetof(Trigger, max_distance), "max_rope_distance"),
    key(FieldType::Boolean, "m_isCancelEnable", __builtin_offsetof(Trigger, cancel_enable), "cancel_enable"),
    key(FieldType::Boolean, "m_isDirect", __builtin_offsetof(Trigger, direct), "direct"),
    key(FieldType::String, "m_targetClass", __builtin_offsetof(Trigger, target_class), "target_class"),
    key(FieldType::Boolean, "m_isActionByAming", __builtin_offsetof(Trigger, by_aiming), "action_by_aming"),
};
DataMap data_map = {fields, sizeof(fields) / sizeof(fields[0]), CLASS, &data_40ce2d1c, {}};

const char* __cdecl class_name() { return CLASS; }
DataMap* __cdecl data_description() { return &data_map; }

void __fastcall start_touch(Trigger* self, void*, void* entity) {
    if (entity && is_player(entity)) server_402e6d10(self, nullptr, entity);
}

void __fastcall end_touch(Trigger* self, void*, void* entity) {
    if (!entity || !is_player(entity)) return;
    server_402ec840(self, nullptr, entity);
    command(entity, "cc_clear_rope_hitbox_effect");
    const Movement* known = movement(entity);
    if ((known && known->moving) || animation_condition(entity, AS_FIRE)) return;
    if (Weapon* weapon = held(entity)) clear_target(weapon);
}

// The monster in front of the player, for a trigger that pulls to one: its chest above the feet of the player.
void* monster_ahead(const Trigger* self, const Weapon* weapon, void* player) {
    if (!self->target_class || !*self->target_class) return nullptr;
    const Vector from = origin(player), ahead = forward_of(player);
    void* best = nullptr;
    float best_match = weapon->threshold;
    for (void* monster = nullptr; (monster = server_40151b20(data_40cb3740, nullptr, monster, self->target_class));) {
        if (server::field<char>(monster, npc::LIFE) || !npc::ask<bool>(monster, npc::IS_NPC)) continue;
        Vector chest = origin(monster), angles;
        const int attachment = server_400d44a0(monster, nullptr, "chest");
        if (attachment != -1) server_400cfce0(monster, nullptr, attachment, &chest, &angles);
        const Vector way = flat(chest - from);
        const float match = dot(unit(way), ahead);
        if (from.z <= chest.z && length(way) <= weapon->max_distance && match > best_match) best_match = match, best = monster;
    }
    return best;
}

void __fastcall touch(Trigger* self, void*, void* player) {
    if (!player || !is_player(player)) return;
    server_402ec7f0(self, nullptr, player);
    Weapon* weapon = held(player);
    if (!weapon) return;
    set(weapon, &Weapon::direct, self->direct);
    weapon->max_distance = static_cast<float>(self->max_distance);
    weapon->aiming = self->by_aiming;
    void* target = monster_ahead(self, weapon, player);
    int part = NO_BONE;
    if (!target) {
        target = first_anchor(weapon, player);
        weapon->hold = NO_BONE;
    } else if (habitant::is_rope_target(target)) {
        const habitant::Hold hold = habitant::nearest_hold(target, origin(player));
        weapon->hold = hold.attachment;
        part = hold.part;
    } else target = nullptr;  // Not now; the anchors wait too.
    if (target) {
        weapon->target = handle_of(target);
        set(weapon, &Weapon::useable, true);
        set(weapon, &Weapon::cancel_enable, self->cancel_enable);
    } else if (!animation_condition(player, AS_FIRE)) {
        const bool was_aiming = weapon->aim_during;
        clear_target(weapon);
        clear_conditions(player);
        void* state = was_aiming ? server_405380a0(player, nullptr) : nullptr;
        if (state) server_407ef540(state, nullptr, "RopeCancel", 0, false);
    }
    show_target(player, target, part, false);
}

void* __fastcall create(Factory*, void*, const char* name) {
    auto* self = static_cast<Trigger*>(server_400ffe30(sizeof(Trigger)));
    if (!self) return nullptr;
    server_402e6870(self, nullptr);
    *reinterpret_cast<void**>(self) = table.pointer();
    self->max_distance = 0;
    self->direct = self->cancel_enable = self->by_aiming = false;
    self->target_class = nullptr;
    return finish(self, name);
}
int __fastcall size(Factory*, void*) { return sizeof(Trigger); }

void* const factory_table[] = {reinterpret_cast<void*>(create), reinterpret_cast<void*>(server_40271a10), reinterpret_cast<void*>(size)};
Factory factory = {factory_table};
}  // namespace

// Entry of the global constructors that adds the factory of trigger_multiple.
SERVER(409f9bc0, void, __cdecl, (void));
SLOT(40a38e58, void, __cdecl, (void)) {
    server_409f9bc0();
    table.copy(&data_40aeed94);
    table.set(CLASS_NAME, class_name);
    table.set(DATA_MAP, data_description);
    table.set(START_TOUCH, start_touch);
    table.set(END_TOUCH, end_touch);
    table.set(MULTI_TOUCH, touch);
    add_factory(&factory, "trigger_usable_hook");
}
