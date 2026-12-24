// CNPC_Aessidhe_Summon and CAessidheSpear of the NA server (180bdfbb0 to 180be1a60 and 1808015a0 to 180801e60): the monsters
// that wait hidden behind the portals until the Aes Sidhe calls them, and her spears.
#include "../include/aessidhe.h"

namespace {
using namespace entity;
using namespace npc;
using namespace aessidhe;

SERVER(400380e0, void, __fastcall, (void* entity, void*, unsigned flag));          // Adds a spawn flag
SERVER(40117a30, void, __fastcall, (void* entity, void*, unsigned effects));       // Adds
SERVER(401178b0, void, __fastcall, (void* entity, void*, unsigned effects));       // Removes
SERVER(401181b0, void, __fastcall, (void* entity, void*, float time, const char* context));  // Next think
SERVER(40118370, void, __fastcall, (void* entity, void*, int group));              // Collision group
SERVER(40136190, void, __fastcall, (void* collision, void*, int solid));
SERVER(40135f40, void, __fastcall, (void* collision, void*, unsigned short flags));
SERVER(4010cb60, void, __fastcall, (void* entity, void*, int type, int collide));
SERVER(4004a000, bool, __fastcall, (void* self, void*, int schedule));
SERVER(403b8f50, void, __fastcall, (void* self, void*, bool));                     // Out of the battle
SERVER(403b9de0, void, __fastcall, (void* self, void*, bool));
SERVER(403ab640, void, __fastcall, (void* self, void*));                           // Activate
SERVER(403deb40, int, __fastcall, (void* self, void*, void* damage));              // Takes damage alive
SERVER(403e0680, void, __fastcall, (void* self, void*, void* damage));             // Killed
SERVER(40151b20, void*, __fastcall, (void* list, void*, void* after, const char* class_name));
SERVER(40994755, int, __cdecl, (const char* a, const char* b));
SERVER(400d3430, int, __fastcall, (void* entity, void*, const char* sequence));
SERVER(40275c80, void, __fastcall, (void* prop, void*, int sequence));
SERVER(4001ab40, void, __fastcall, (void* entity, void*, unsigned offset));        // A network field changed
SERVER_DATA(40cb3740, unsigned char*);  // List of entities
SERVER_DATA(40e06218, int);             // ACT_HEROES_SPAWN
SERVER_DATA(40cefab0, int);             // AE_NPC_SUICIDE

constexpr const char* CLASS = "CNPC_Aessidhe_Summon";
constexpr const char* NAME_OF_NPC = "npc_aessidhe_summon";
constexpr unsigned SPAWN_FLAG = 0x40000, SUMMONED_FLAG = 0x8000000, NO_SHADOW = 0x10, NO_DRAW = 0x20, COLLISION = 0x104, COLLISION_FLAGS = 0x134, SOLID = 0x35, CYCLE = 0x45c,
                   VARIATION = 0x1764, AMOUNT = 0x30, NETWORK = 0x178, FACING_KEPT = 0x70;
constexpr unsigned short NOT_SOLID = 4;
constexpr int WAITING = 0x56, ACTING = 0x8d, FIGHTS = 9, CLASS_ID = 58, KILLED = 75, ACTIVATE = 35, TAKE_DAMAGE_ALIVE = 347;
constexpr unsigned ATTACKER = 0x2c;
constexpr float SHARE_OF_KRAKEN = 0.125f, WIDTH = 70.0f;

int on_storm, on_storm_end, on_fire, on_fire_end, on_end;
constexpr Number EVENTS[] = {{"AE_AESSIDHE_SUMMON_ACTIVATE_STORM", &on_storm}, {"AE_AESSIDHE_SUMMON_DEACTIVATE_STORM", &on_storm_end},
                             {"AE_AESSIDHE_SUMMON_LAZER_FIRE", &on_fire}, {"AE_AESSIDHE_SUMMON_LAZER_END", &on_fire_end},
                             {"AE_AESSIDHE_SUMMON_END_SUMMON_ACTION", &on_end}};
Mind mind(CLASS);
Table<SLOTS> table;

void* collision_of(void* self) { return static_cast<unsigned char*>(self) + COLLISION; }

void hide(Summon* self) {  // 180be1200
    server_403b8f50(self, nullptr, true);
    self->active = false;
    server_40118370(self, nullptr, 0);
    server_40117a30(self, nullptr, NO_DRAW);
    void* collision = collision_of(self);
    self->solid = field<unsigned char>(collision, SOLID);
    server_40136190(collision, nullptr, 0);
    server_40135f40(collision, nullptr, static_cast<unsigned short>(field<unsigned short>(self, COLLISION_FLAGS) | NOT_SOLID));
    server_4004a000(self, nullptr, WAITING);
    release_locked(self);
}

void __fastcall on_event(Summon* self, void*, const anim_event::Event* event) {  // 180be0920
    const int id = event->id;
    const anim_event::Words words(event->options);
    if (id == on_storm) return start(&self->storm, self, words);
    if (id == on_storm_end) return stop(&self->storm);
    if (id == on_fire) return fire(&self->beams, words);
    if (id == on_fire_end) return stop(&self->beams);
    if (id == on_end) return hide(self);
    if (id == data_40cefab0) self->suicide = true;  // This one really dies.
    server_403d7a90(self, nullptr, event);
}

void __fastcall think(Summon* self, void*) {  // 180be1170
    if (!self->active) return server_401181b0(self, nullptr, -1.0f, nullptr);
    server_403c1040(self, nullptr);
    pull(&self->storm);
    trace(&self->beams);
}

int __fastcall select_schedule(Summon* self, void*) { return self->active ? ACTING : WAITING; }  // 180be17d0

// The record of the combat of a player: the damage goes to it as an argument with a name and a type.
struct Arguments {
    unsigned char count, rest_[3];
    void* values[32];
    unsigned short names[32];
    void* types[32];
};
static_assert(sizeof(Arguments) == 0x144);
SERVER(403ae220, void*, __fastcall, (Arguments* self, void*));  // None yet
SERVER(4076de70, void*, __fastcall, (unsigned short* id, void*, const char* name));
SERVER(40685bc0, void, __cdecl, (void* player, int event, void* attacker, void* victim, Arguments* arguments));
SERVER_DATA(40e07508, unsigned char);  // Type of the damage

void record_damage(void* player, void* victim, void* damage) {
    constexpr int DAMAGE_DONE = 1;
    static unsigned short name;
    static const bool known = (server_4076de70(&name, nullptr, "TakeDamageInfo"), true);
    if (!known) return;
    Arguments arguments;
    server_403ae220(&arguments, nullptr);
    const unsigned char at = arguments.count++;
    arguments.values[at] = damage, arguments.names[at] = name, arguments.types[at] = &data_40e07508;
    server_40685bc0(player, DAMAGE_DONE, player, victim, &arguments);
}

// 180be13c0: what they suffer is of the Aes Sidhe, who does not die of it. They do not die either.
int __fastcall take_damage(Summon* self, void*, void* damage) {
    float& amount = field<float>(damage, AMOUNT);
    const float whole = amount;
    if (!self->suicide && !server_40994755(&field<char>(self, VARIATION), "kraken")) amount = whole * SHARE_OF_KRAKEN;
    const int taken = server_403deb40(self, nullptr, damage), lost = server::whole(amount);
    void *boss = rope::from_handle(self->boss), *player = rope::from_handle(field<unsigned>(damage, ATTACKER));
    if (boss && player && rope::is_player(player) && lost >= 0) {
        const int left = hidden(boss, HEALTH) - lost;
        if (left > 0) set_health(boss, left), record_damage(player, boss, damage);
    }
    amount = whole;
    if (!self->suicide && hidden(self, HEALTH) < 1) set_health(self, 1);
    return taken;
}

void __fastcall killed(Summon* self, void*, void* damage) {
    stop(&self->beams);
    free(&self->beams);
    server_403e0680(self, nullptr, damage);
}

const char* __cdecl class_name() { return CLASS; }
int __cdecl class_id() { return 0x78; }

void __fastcall spawn(Summon* self, void*) {  // 180be17f0
    server_400380e0(self, nullptr, SPAWN_FLAG);
    server_403e1db0(self, nullptr);
    ask(self, 449);
    void* boss = server_40151b20(data_40cb3740, nullptr, nullptr, "npc_aessidhe");
    self->boss = boss ? rope::handle_of(boss) : NOBODY;
    clear(&self->storm);
    server_400380e0(self, nullptr, SUMMONED_FLAG);
    make(&self->beams, self, SUMMON_BEAMS, WIDTH);
    server_40117a30(self, nullptr, NO_SHADOW);
    hide(self);
    server_403b9de0(self, nullptr, true);
    server_4010cb60(self, nullptr, 0, 0);
    if (void* motor = field<void*>(self, MOTOR)) field<bool>(motor, FACING_KEPT) = true;  // Never turns
}

void __fastcall activate(Summon* self, void*) {  // 180be0550
    server_403ab640(self, nullptr);
    self->turned_for_good = true;
}

void* __fastcall create(Factory*, void*, const char* name) {
    auto* self = static_cast<Summon*>(server_400ffe30(sizeof(Summon)));
    if (!self) return nullptr;
    server_40489760(self, nullptr);
    *reinterpret_cast<void**>(self) = table.pointer();
    mind.learn(EVENTS);
    self->boss = NOBODY;
    clear(&self->storm);
    self->beams = {};
    self->suicide = self->active = self->turned_for_good = false;
    self->solid = 0;
    self->place = self->angles = {};
    return finish(self, name);
}
int __fastcall size(Factory*, void*) { return sizeof(Summon); }

SERVER(40489830, void*, __fastcall, (void* self, void*, int flags));  // CNPC_NormalMonster: destructor
void* __fastcall destroy(Summon* self, void*, int flags) {
    stop(&self->storm);
    free(&self->beams);
    return server_40489830(self, nullptr, flags);
}
void* const factory_table[] = {reinterpret_cast<void*>(create), reinterpret_cast<void*>(server_40271a10), reinterpret_cast<void*>(size)};
Factory factory = {factory_table};

// --- The spear: a prop whose blows are of its owner (CAttackableDynamicProp) and whose own animation goes to the next one ---

constexpr int PROP_SLOTS = 323, ANIMATION_CHANGED = 319;
constexpr unsigned PROP_SIZE = 0x994, OWNER = 0x210, ATTACKS[] = {0x5bc, 0x5b8}, IGNORED = 0x28;
SERVER(4034e250, unsigned char*, __cdecl, (int, const char* name));  // Makes one
SERVER_DATA(40b09d44, void*);                                        // Virtual table of CAttackableDynamicProp
SERVER(4034dec0, void, __fastcall, (void* self, void*));             // Spawn
SERVER(4034dee0, void, __fastcall, (void* self, void*));             // The animation changed
SERVER(4026e1b0, void, __fastcall, (void* self, void*, const void* event));
SERVER(4075ea30, bool, __fastcall, (void* ignored, void*, void* entity));
SERVER(40893880, void, __fastcall, (void* attack, void*, void* entity));  // The attack does not hit this one
Table<PROP_SLOTS> spear_table;

const char* __cdecl spear_name() { return "CAessidheSpear"; }
void __fastcall spawn_spear(void* self, void*) {
    server_4034dec0(self, nullptr);
    server_40117a30(self, nullptr, NO_SHADOW);
}
void __fastcall spare_owner(void* self, void*) {  // 180801790
    void* owner = rope::from_handle(field<unsigned>(self, OWNER));
    for (unsigned at : ATTACKS) {
        void* attack = owner ? field<void*>(self, at) : nullptr;
        if (attack && !server_4075ea30(field<void*>(attack, IGNORED), nullptr, owner)) server_40893880(attack, nullptr, owner);
    }
    server_4034dee0(self, nullptr);
}
void __fastcall on_spear_event(void* self, void*, const anim_event::Event* event) {  // 1808018c0
    if (event->id != anim_event::PROP_SET_SEQUENCE) return server_4026e1b0(self, nullptr, event);
    const anim_event::Words words(event->options);
    if (words.count() == 1) server_40275c80(self, nullptr, server_400d3430(self, nullptr, words.text(0)));
}
void* __fastcall create_spear(Factory*, void*, const char* name) {
    unsigned char* self = server_4034e250(0, name);
    if (!self) return nullptr;
    *reinterpret_cast<void**>(self) = spear_table.pointer();
    return self + NETWORKABLE;
}
int __fastcall spear_size(Factory*, void*) { return PROP_SIZE; }
void* const spear_factory_table[] = {reinterpret_cast<void*>(create_spear), reinterpret_cast<void*>(server_40271a10), reinterpret_cast<void*>(spear_size)};
Factory spear_factory = {spear_factory_table};
}  // namespace

// CBaseEntity::SetAbsAngles (18047cb10)
ORIGINAL(4010cfe0, void, __fastcall, (void* self, void*, const Vector* angles));
REPLACE(4010cfe0, void, __fastcall, (void* self, void*, const Vector* angles)) {
    if (*static_cast<void**>(self) == table.pointer() && static_cast<Summon*>(self)->turned_for_good) return;
    original_4010cfe0(self, nullptr, angles);
}

void aessidhe::remember_place(Summon* self) {
    self->place = rope::origin(self);
    self->angles = *ask<const Vector*>(self, 19);
}

void aessidhe::appear(Summon* self) {
    ask(self, TELEPORT, static_cast<const Vector*>(&self->place), static_cast<const Vector*>(&self->angles), static_cast<const Vector*>(nullptr));
    server_403b8f50(self, nullptr, false);
    server_401181b0(self, nullptr, now(), nullptr);
    self->active = true;
    server_40118370(self, nullptr, FIGHTS);
    server_401178b0(self, nullptr, NO_DRAW);
    void* collision = collision_of(self);
    server_40136190(collision, nullptr, self->solid);
    server_40135f40(collision, nullptr, static_cast<unsigned short>(field<unsigned short>(self, COLLISION_FLAGS) & ~NOT_SOLID));
    float& cycle = field<float>(self, CYCLE);
    if (cycle != 0) {
        if (field<void*>(self, NETWORK)) server_4001ab40(self, nullptr, CYCLE);
        cycle = 0;
    }
    ask(self, PLAY_ACTIVITY, data_40e06218, false);
}

SERVER(40a04ff0, void, __cdecl, (void));
SLOT(40a3a368, void, __cdecl, (void)) {
    server_40a04ff0();
    table.copy(&data_40b63e7c);
    table.set(DESTRUCTOR, destroy);
    table.set(CLASS_NAME, class_name);
    table.set(SPAWN, spawn);
    table.set(CLASS_ID, class_id);
    table.set(ACTIVATE, activate);
    table.set(KILLED, killed);
    table.set(TAKE_DAMAGE_ALIVE, take_damage);
    table.set(ANIM_EVENT, on_event);
    table.set(THINK, think);
    table.set(SELECT_SCHEDULE, select_schedule);
    MindSlots<mind>::put(table);
    take_factory(&factory, NAME_OF_NPC);
    spear_table.copy(&data_40b09d44);
    spear_table.set(CLASS_NAME, spear_name);
    spear_table.set(SPAWN, spawn_spear);
    spear_table.set(ANIM_EVENT, on_spear_event);
    spear_table.set(ANIMATION_CHANGED, spare_owner);
    add_factory(&spear_factory, "prop_aessidhe_spear");
}
