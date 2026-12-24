// CWeaponLinkrope of the NA server (180d3c7a0 to 180d3ea50) on the CWeaponHookshot of the 1.69.
#include "../include/linkrope.h"
#include "../include/habitant.h"
#include "../include/sub_weapon_time.h"
#include "../../client-native/include/rope_conditions.h"

namespace {
using namespace entity;
using namespace rope;
using hook::Anchor;
using server::field;
using server::method;

// Base class
SERVER(4086c940, void*, __fastcall, (void* self, void*));                       // Constructor
SERVER(40868f60, void, __fastcall, (void* self, void*, int));                   // CWeaponHeroesBase: virtual 293
SERVER(408694b0, void, __fastcall, (void* self, void*));                        // Takes it in the hand
SERVER(4086f100, void, __fastcall, (void* self, void*, const char* event));     // Events of the animation
SERVER(40865b20, void*, __fastcall, (void* handle, void*, void* projectile));   // Field at +0x8d4
SERVER(40865bb0, void*, __fastcall, (void* handle, void*, void* prop));         // Field at +0x8dc
SERVER(4086ae80, void*, __fastcall, (void* handle, void*, void* npc));          // Field at +0x8d8
SERVER(4086c040, void, __fastcall, (void* self, void*, int state));             // Way of holding
SERVER(4086ca20, void, __fastcall, (void* self, void*, int state));             // State
SERVER(4086cd60, void, __fastcall, (void* self, void*));                        // Lets the hook go
SERVER(4086b340, void, __fastcall, (void* self, void*, const void* trace));     // Keeps where it hit
SERVER(4086c760, void*, __cdecl, (const Vector* position, const Vector* angles, void* owner, void* weapon, bool shot, const char* name));
SERVER(40869500, void*, __fastcall, (void* self, void*, const Vector* position, const Vector* angles));  // Rope of the physics
SERVER_DATA(40c1692c, void*);         // Virtual table
SERVER_DATA(40f72cd4, SendTable);     // Network table
SERVER_DATA(40c16164, const char);    // Class of the projectile
constexpr unsigned STATE = 0x814, HOLDING = 0x818, USAGE = 0x81c, CONSTRAINT = 0x820, PROJECTILE = 0x8d4, MODEL = 0x8d8, PROP = 0x8dc, AMMO_TYPE = 0x724;
constexpr int OWNER = 442, FRAME = 293, READY = 451, EVENT = 466, HELD = 481, RANGE = 482, SPEED = 483, THROW = 484, DROP = 486, HIT = 490, DRAW_ROPE = 492, PREPARE = 496, PRIMARY_AMMO = 409;
constexpr int THROWN = 4, HOOKED = 3, RETURNING = 5, ON_ANCHOR = 5, ON_MONSTER = 0;

// Entities and players
SERVER(4010cb60, void, __fastcall, (void* entity, void*, int type, int collide));
SERVER(40136190, void, __fastcall, (void* collision, void*, int solid));
SERVER(40118370, void, __fastcall, (void* entity, void*, int group));
SERVER(4010a270, void, __fastcall, (void* entity, void*, const Vector* velocity));
SERVER(40028310, void*, __fastcall, (void* entity, void*));                     // Entity it is attached to
SERVER(40234710, void, __fastcall, (void* player, void*, void* ground));
SERVER(400d3430, int, __fastcall, (void* entity, void*, const char* sequence));
SERVER(400d44a0, int, __fastcall, (void* entity, void*, const char* attachment));
SERVER(400cfce0, bool, __fastcall, (void* entity, void*, int attachment, Vector* position, Vector* angles));
SERVER(40539060, int, __fastcall, (void* player, void*));                       // Class of the character
SERVER(40537ed0, int, __fastcall, (void* player, void*));                       // Number of the player in the battle
SERVER(4035faa0, void, __cdecl, (int player, const char* what));                // Tells the mission something was done
SERVER(4054ff70, void, __fastcall, (void* player, void*, Vector place));         // The same, as a place
SERVER(4086d450, int, __fastcall, (void* weapon, void*));                       // The projectile stays on the monster it hit
SERVER(405551e0, void, __fastcall, (void* player, void*, void* target));        // Where the movement goes to
SERVER(405398b0, void, __fastcall, (void* player, void*, Vector* position));
SERVER(40532480, void, __fastcall, (void* player, void*, float x, float y, float z));  // Puts the player there
SERVER(40552570, void, __fastcall, (void* player, void*, bool on));             // Uses the scale below in the movement
SERVER(405525a0, void, __fastcall, (void* player, void*, float scale));
SERVER(407214a0, void, __fastcall, (void* player, void*, const Vector* angles));  // Turns the body
SERVER(40820f40, const Vector*, __fastcall, (void* player, void*));             // Angles of the camera
SERVER(4081e200, bool, __fastcall, (void* player, void*, int condition));       // As_Cond_*
SERVER(405380f0, void*, __fastcall, (void* player, void*));                     // COND_*
SERVER(405380a0, void*, __fastcall, (void* player, void*));                     // State of the actions
SERVER(407ef540, bool, __fastcall, (void* state, void*, const char* action, int, bool));
SERVER(407ec1d0, int, __fastcall, (void* state, void*, const char* action));
SERVER(4081f020, int, __fastcall, (void* player, void*));                       // Place of the secondary weapon
SERVER(4081f030, const char*, __fastcall, (void* player, void*));               // Its class
SERVER(400fd2b0, void*, __fastcall, (void* player, void*, int place));          // Weapon in a place
SERVER(400fd220, int, __fastcall, (void* player, void*, int type));             // Ammunition
SERVER(400fd1e0, void, __fastcall, (void* player, void*, int count, int type));
SERVER(40825a60, int, __fastcall, (void* player, void*, const char* weapon));   // Chooses the secondary weapon
SERVER(40559a40, void, __fastcall, (void* player, void*, int number));          // The one of the quick slot of the battle
SERVER(4055f720, void, __fastcall, (void* player, void*, int number));
constexpr unsigned COLLISION = 0x104, PHYSICS = 0x21c, EDICT = 0x178, SEQUENCE = 0x460, SECONDARY = 0x21a6, SECONDARY_GIVEN = 0x21e6;
constexpr int FLY = 4, WALK = 2, SOLID_BOX = 2, COLLIDE_SLIDE = 2, GROUP_OF_THE_HOOK = 5, RIGHT_HANDED = 3;
constexpr int POSITION = 18, ANGLES = 19, HANDLE = 2, IS_PLAYER = 99, FILTER = 193, CLEAR_CONDITION = 13, GIVE_ITEM = 514, SWITCH_SECONDARY = 551;

// Engine
SERVER(40027f40, void, __cdecl, (const Vector* from, const Vector* to, unsigned mask, void* filter, void* trace));
SERVER(40027fb0, void, __cdecl, (const Vector* from, const Vector* to, const Vector* low, const Vector* high, unsigned mask, void* ignored, int group, void* trace));
SERVER(40027ec0, void, __cdecl, (const Vector* from, const Vector* to, unsigned mask, void* ignored, int group, void* trace));
SERVER(403005c0, void*, __fastcall, (void* filter, void*, void* ignored, int group));
SERVER(408ef790, void, __cdecl, (const Vector* angles, Vector* forward));
SERVER(408efad0, void, __cdecl, (const Vector* forward, Vector* angles));
SERVER(408b88c0, int, __cdecl, (char* out, int size, const char* format, ...));
SERVER(408b8840, void, __cdecl, (char* out, const char* text, int size));
SERVER(40994f61, double, __cdecl, (const char* text));
SERVER(40187800, void*, __cdecl, (void));                                       // Player who sent the command
SERVER(400cac90, void*, __fastcall, (void* animation, void*));                  // Its player
SERVER(4076c430, bool, __cdecl, (void* actions, int));
SERVER(408bc4e0, void*, __fastcall, (void* self, void*, const char* name, const char* value, int flags));
SERVER(408bc430, void*, __fastcall, (void* self, void*, const char* name, void* run, const char* help, int flags, void* complete));
SERVER(408b9e00, void, __fastcall, (void* variable, void*, int value));
SERVER(408b9de0, void, __fastcall, (void* variable, void*, float value));
SERVER(400c9a00, void, __fastcall, (void* ammunition, void*, const char* name, int, int, int, int, int, float, int, int, int));
SERVER(400c9720, int, __fastcall, (void* ammunition, void*, const char* name));
SERVER(40027e20, void*, __fastcall, (ServerClass* self, void*, const char* name, SendTable* table));
SERVER(40143ed0, void, __fastcall, (SendTable* self, void*, void* props, int count, const char* name));
SERVER(40144440, void, __cdecl, (void* prop, const char* name, int offset, void* table, void* proxy));
SERVER(40143c00, void, __cdecl, (void));                                        // Proxy of "baseclass"
SERVER(402ac240, void*, __cdecl, (void* prop, const char* name, int offset, int size));
SERVER_DATA(40cb3740, unsigned char*);  // Entities by handle
SERVER_DATA(40d6ee50, void*);           // Engine
SERVER_DATA(40e1c380, unsigned char);   // plr_falling_height_check_hull_mode
SERVER_DATA(40e1c3e8, unsigned char);   // plr_falling_motion_minimum_height
SERVER_DATA(40aae04c, void*);           // Virtual table of CTraceFilterNoNPCsOrPlayer
SERVER_DATA(40d6f5e4, void*);           // Rules of the game
SERVER(40740320, unsigned char*, __cdecl, (void));                              // Kinds of ammunition
constexpr int ADD_STATUS = 224;  // CHeroesPlayer
constexpr int ENTITY_INDEX = 20, CLIENT_COMMAND = 40, ARGUMENT_COUNT = 52, ARGUMENT = 53, MEASURES = 21;
constexpr int REPLICATED = 0x2000;

constexpr const char* CLASS = "CWeaponLinkrope";
constexpr const char* NAME = "weapon_linkrope";
constexpr float DEGREE = 0.017453292f;
constexpr unsigned NOBODY = 0xffffffff;
constexpr const char *AMMUNITION = "AMMO_TYPE_LINKROPE", *JAVELINS = "AMMO_TYPE_JAVELIN";

struct Trace {
    Vector from, to;
    unsigned char plane[20];
    float fraction;
    int contents;
    short flags;
    bool all_solid, starts_solid;
    unsigned char rest[0x48];
};
static_assert(__builtin_offsetof(Trace, fraction) == 0x2c && __builtin_offsetof(Trace, all_solid) == 0x36);

struct Variable {  // ConVar: its value is in the parent, which is itself or the one another DLL registered first.
    unsigned char raw[0x68];
    void add(const char* name, const char* value, int flags) { server_408bc4e0(this, nullptr, name, value, flags); }
    operator float() { return field<float>(field<void*>(raw, 0x18), 0x28); }
};
Variable air_speed, continue_scale, moving_length, moving_speed_z, height_limit, dash_length;
struct Command { unsigned char raw[0x40]; } commands[8];

Table<502> table;
ServerClass network_class;
SendTable network_table;
unsigned char props[6][0x4c];
int shows_until_next = 5;  // The trigger is touched every tick: the client hears about the target once in six.

const char* __cdecl class_name() { return CLASS; }
ServerClass* __cdecl server_class() { return &network_class; }

template <typename Answer = void, typename... Arguments>
Answer ask(void* object, int slot, Arguments... arguments) {
    return method<Answer(__fastcall*)(void*, void*, Arguments...)>(object, slot)(object, nullptr, arguments...);
}

void* owner_of(Weapon* weapon) { return ask<void*>(weapon, OWNER); }
void* attached(Weapon* weapon, unsigned at) { return from_handle(field<unsigned>(weapon, at)); }

Anchor* anchor_of(unsigned handle) {
    void* entity = from_handle(handle);
    for (int i = 0; entity && i < hook::anchor_count; ++i)
        if (hook::anchors[i] == entity) return hook::anchors[i];
    return nullptr;
}

bool sequence_is(void* player, Weapon* weapon) {
    if (weapon->fire_sequence == -1) weapon->fire_sequence = server_400d3430(player, nullptr, "chain_move_begin_b");
    return weapon->fire_sequence == field<int>(player, SEQUENCE);
}

void turn_to(void* player, Vector target) {  // NA CHeroesPlayer virtual 678
    const Vector way = unit(flat(target - origin(player)));
    Vector angles;
    server_408efad0(&way, &angles);
    server_407214a0(player, nullptr, &angles);
}

void scale_movement(void* player, float scale) {
    server_40552570(player, nullptr, scale >= 0);
    server_405525a0(player, nullptr, scale);
}

// The anchor the camera points at (NA 180d3bc40).
Anchor* aimed_anchor(void* player, int except, float range, float threshold) {
    Vector camera{};
    if (const Vector* angles = server_40820f40(player, nullptr)) server_408ef790(angles, &camera);
    camera = unit(camera);
    const Vector ahead = unit(flat(camera)), from = origin(player);
    Anchor* best = nullptr;
    float best_score = -1;
    for (int i = 0; i < hook::anchor_count; ++i) {
        Anchor* anchor = hook::anchors[i];
        if (i == except || !anchor->active) continue;
        const Vector way = origin(anchor) - from;
        const float distance = length(way);
        if (!(dot(unit(flat(way)), ahead) > threshold) || !(distance < range)) continue;
        const float score = dot(unit(way), camera) + 1 - distance / range;
        if (score > best_score) best_score = score, best = anchor;
    }
    return best;
}

// The one after the anchor in use (NA 180d3b9c0).
Anchor* next_anchor(Weapon* weapon, void* player, Anchor* now) {
    if (weapon->aiming) return aimed_anchor(player, now->index, NEXT_DISTANCE, weapon->threshold);
    const Vector ahead = unit(forward_of(player));
    const float height = origin(player).z;
    Anchor* chosen = nullptr;
    for (int i = 0; i < hook::anchor_count; ++i) {
        Anchor* anchor = hook::anchors[i];
        if (anchor == now || !anchor->active || origin(anchor).z < height) continue;
        const Vector way = flat(origin(anchor) - origin(now));
        const float distance = length(way);
        if (distance > 0 && distance < NEXT_DISTANCE && dot(way * (1 / distance), ahead) > weapon->threshold) chosen = anchor;
    }
    return chosen;
}

bool way_is_free(void* player, Vector to) {
    constexpr unsigned MASK = 0x400b;
    const Vector from = origin(player);
    const auto* measures = ask<const unsigned char*>(data_40d6f5e4, MEASURES);
    Trace trace{};
    server_40027fb0(&from, &to, reinterpret_cast<const Vector*>(measures + 0x0c), reinterpret_cast<const Vector*>(measures + 0x18), MASK, player, 0, &trace);
    return trace.fraction >= 1 && !trace.all_solid && !trace.starts_solid;
}

// Floor under a point. Players and monsters are not floor.
bool floor_under(Weapon* weapon, Vector point, float depth, Vector* floor) {
    constexpr unsigned MASK = 0x202420b;
    void* filter[4];
    server_403005c0(filter, nullptr, weapon, GROUP_OF_THE_HOOK);
    filter[0] = &data_40aae04c;
    const Vector low = {point.x, point.y, point.z - depth};
    Trace trace{};
    server_40027f40(&point, &low, MASK, filter, &trace);
    *floor = trace.to;
    return trace.fraction != 1;
}

void find_next(Weapon* weapon) {
    void* player = owner_of(weapon);
    Anchor* now = anchor_of(field<unsigned>(weapon, PROP));
    if (!player || !now) return;
    Anchor* next = next_anchor(weapon, player, now);
    const bool free = next && way_is_free(player, origin(next));
    if (free && !weapon->aiming) show_target(player, next, NO_BONE, true);
    set(weapon, &Weapon::has_next_anchor, free);
}

void fire(Weapon* weapon) {
    ask(weapon, DROP);
    weapon->firing = false;
    void* player = owner_of(weapon);
    Anchor* now = anchor_of(field<unsigned>(weapon, PROP));
    if (!player || !now) return;
    Anchor* next = next_anchor(weapon, player, now);
    if (!next) {
        if (void* state = server_405380a0(player, nullptr)) server_407ec1d0(state, nullptr, "S3RopeActionEnd");
        return;
    }
    if (weapon->aiming) show_target(player, next, NO_BONE, true);
    server_405551e0(player, nullptr, next);
    weapon->continuing = true;
    weapon->next = handle_of(next);
    ask(weapon, THROW);
    server_405525a0(player, nullptr, continue_scale);
}

bool starts(const char* event, const char* word) {
    while (*word)
        if (*event++ != *word++) return false;
    return true;
}

void __fastcall on_event(Weapon* weapon, void*, const char* event) {  // NA virtual 525
    if (starts(event, "charge_hook")) set(weapon, &Weapon::aim_during, true);
    else if (starts(event, "cancel") || starts(event, "invisible") || starts(event, "reset_rope")) reset(weapon);
    else if (starts(event, "find")) find_next(weapon);
    else if (starts(event, "fire_rope")) fire(weapon);
    else if (starts(event, "fallen")) {
        if (weapon->firing) {  // The end of the old throw, already with a new one on the way.
            weapon->firing = false;
            return;
        }
        return_to_safe_point(weapon);
        reset(weapon);
    } else server_4086f100(weapon, nullptr, event);
}

void pull_begins(Weapon* weapon, void* player, Anchor* anchor, Vector end) {
    if (anchor->target_ladder) return set_speed_z(player, anchor->force_height);
    Vector floor;
    if (!floor_under(weapon, end, 9999, &floor)) {
        weapon->has_safe_point = false;
        return;
    }
    const float limit = height_limit;
    float rise = floor.z - origin(player).z, speed = moving_speed_z;
    if (rise <= limit && rise >= -limit) {
        if (rise < -speed) rise += 200;
        speed = anchor->extra_rope_velocity + rise;
    }
    set_speed_z(player, speed);
    weapon->has_safe_point = floor.z - end.z > -100;
    if (weapon->has_safe_point) weapon->safe_point = floor;
}

void pull_goes_on(Weapon* weapon, void* player, Anchor* anchor, Vector end, Vector way) {
    set_sequence(player, server_400d3430(player, nullptr, "chain_move_begin_b"));
    set_continuing(player, true);
    float speed = 0;
    if (Anchor* next = anchor_of(weapon->next)) {
        const float rise = origin(anchor).z - origin(next).z;
        speed = anchor->extra_rope_velocity + rise;
        end = end + way * 130 + Vector{0, 0, rise};
    }
    set_speed_z(player, speed);
    Vector floor;
    weapon->has_safe_point = floor_under(weapon, end, 400, &floor);
    if (!weapon->has_safe_point) return;
    set_speed_z(player, anchor->extra_rope_velocity + floor.z - origin(player).z + 150);
    weapon->safe_point = floor;
}

void hold_anchor(Weapon* weapon, void* player, Anchor* anchor) {
    if (Movement* known = movement(player)) known->last_sequence = -1;
    if (void* projectile = attached(weapon, PROJECTILE)) server_4010cb60(projectile, nullptr, 0, 0);
    turn_to(player, origin(anchor));
    if (!weapon->continuing) {
        set_continuing(player, false);
        if (void* state = server_405380a0(player, nullptr)) server_407ef540(state, nullptr, "S3RopeActionBegin", 0, false);
        set_sequence(player, server_400d3430(player, nullptr, "chain_move_begin"));
        server_4010cb60(player, nullptr, FLY, 0);
        server_40234710(player, nullptr, nullptr);
        set_moving(player, true);
        server_408b9e00(&data_40e1c380, nullptr, 1);
        server_408b9de0(&data_40e1c3e8, nullptr, 10.0f);
    }
    hook::fire_on_active(anchor, player);
    server_4035faa0(server_40537ed0(player, nullptr), "battle_rope_move");
    const Vector way = unit(flat(origin(anchor) - origin(player)));
    const Vector end = origin(anchor) + way * anchor->move_distance;
    scale_movement(player, length(flat(end - origin(player))) / moving_length);
    if (weapon->continuing) pull_goes_on(weapon, player, anchor, end, way);
    else pull_begins(weapon, player, anchor, end);
}

// The rope took hold of a monster: the animation of the pull goes to it, and the monster takes the player.
void hold_monster(Weapon* weapon, void* player, void* monster) {
    server_4086d450(weapon, nullptr);
    server_4010cb60(player, nullptr, FLY, 0);
    server_40234710(player, nullptr, nullptr);
    set_moving(player, true);
    turn_to(player, origin(monster));
    if (void* state = server_405380a0(player, nullptr)) server_407ef540(state, nullptr, "RopeDashToTarget", 0, false);
}

void __fastcall on_held(Weapon* weapon, void*, int holding) {  // NA virtual 542
    void* player = owner_of(weapon);
    void* monster = holding == ON_MONSTER ? attached(weapon, MODEL) : nullptr;
    if (monster && player) return hold_monster(weapon, player, monster);
    Anchor* anchor = anchor_of(field<unsigned>(weapon, PROP));
    if (holding == ON_ANCHOR && player && anchor) hold_anchor(weapon, player, anchor);
}

unsigned passing[64];  // Projectiles of the rope: they cross what only stops players and monsters.
int passing_next;

void __fastcall throw_rope(Weapon* weapon, void*) {  // NA virtual 545
    void* player = owner_of(weapon);
    if (!player) return;
    Vector from, angles, target;
    server_400cfce0(player, nullptr, server_400d44a0(player, nullptr, server_40539060(player, nullptr) == RIGHT_HANDED ? "anim_attachment_RH" : "anim_attachment_LH"), &from, &angles);
    if (weapon->direct && !weapon->continuing)
        if (void* direct = from_handle(weapon->target)) {
            set(weapon, &Weapon::direct, false);
            server_405551e0(player, nullptr, direct);
            if (weapon->hold != NO_BONE && !anchor_of(weapon->target)) {
                Vector at, turn;
                server_400cfce0(direct, nullptr, weapon->hold, &at, &turn);
                server_405525a0(player, nullptr, length(flat(at - origin(player))) / dash_length);
                server_4054ff70(player, nullptr, at);
                set_target_height(player, at.z);
            }
        }
    server_405398b0(player, nullptr, &target);
    const Vector way = unit(target - from);
    server_408efad0(&way, &angles);
    if (!attached(weapon, PROJECTILE)) {
        void* projectile = server_4086c760(&from, &angles, player, weapon, field<int>(weapon, USAGE) == 1, &data_40c16164);
        if (projectile) {
            passing[passing_next++ % 64] = handle_of(projectile);
            server_40865b20(&field<unsigned>(weapon, PROJECTILE), nullptr, projectile);
            server_40136190(&field<unsigned char>(projectile, COLLISION), nullptr, SOLID_BOX);
            server_4010cb60(projectile, nullptr, FLY, COLLIDE_SLIDE);
            if (void* filter = ask<void*>(projectile, FILTER)) field<int>(filter, 8) = GROUP_OF_THE_HOOK;
            server_40118370(projectile, nullptr, GROUP_OF_THE_HOOK);
            ask(weapon, PREPARE);
            if (!field<void*>(weapon, CONSTRAINT)) field<void*>(weapon, CONSTRAINT) = server_40869500(weapon, nullptr, &from, &angles);
            ask(weapon, DRAW_ROPE);
            const Vector velocity = way * ask<float>(weapon, SPEED);
            if (void* physics = field<void*>(projectile, PHYSICS)) {
                ask(physics, 41, &velocity, 0);
                ask(physics, 32, &velocity);
            } else server_4010a270(projectile, nullptr, &velocity);
        }
    }
    set(weapon, &Weapon::has_next_anchor, false);
    set(weapon, &Weapon::aim_during, false);
}

void __fastcall on_hit(Weapon* weapon, void*, void** hit) {  // NA virtual 551
    if (field<int>(weapon, STATE) == THROWN) return;
    void* entity = hit[0];
    server_4086b340(weapon, nullptr, hit + 1);
    constexpr unsigned SOLID_FLAGS = 0x134, SOLID = 0x139, NOT_SOLID = 4, TRIGGER = 8, VOLUME = 0x20;
    if (!field<char>(entity, SOLID) || field<unsigned char>(entity, SOLID_FLAGS) & (NOT_SOLID | TRIGGER | VOLUME) || !attached(weapon, PROJECTILE)) return;
    if (is_player(entity)) return server_4086ca20(weapon, nullptr, RETURNING);
    server_4086ca20(weapon, nullptr, HOOKED);
    if (anchor_of(handle_of(entity))) {
        server_40865bb0(&field<unsigned>(weapon, PROP), nullptr, entity);
        server_4086c040(weapon, nullptr, ON_ANCHOR);
    } else if (npc::ask<bool>(entity, npc::IS_NPC)) {
        server_4086ae80(&field<unsigned>(weapon, MODEL), nullptr, entity);
        server_4086c040(weapon, nullptr, ON_MONSTER);
    } else server_4086ca20(weapon, nullptr, RETURNING);
}

void __fastcall on_frame(Weapon* weapon, void*, int argument) {  // NA virtual 334
    void* player = owner_of(weapon);
    if (player && sequence_is(player, weapon)) weapon->firing = true;
    server_40868f60(weapon, nullptr, argument);
}

void __fastcall ready(Weapon* weapon, void*) {  // NA virtual 508
    if (void* player = owner_of(weapon)) {
        server_407214a0(player, nullptr, ask<const Vector*>(player, ANGLES));
        hold_transformation(player, true);
    }
    server_408694b0(weapon, nullptr);
}

float __fastcall range(Weapon* weapon, void*) { return weapon->max_distance; }
float __fastcall speed(Weapon*, void*) { return air_speed; }

void* __fastcall create(Factory*, void*, const char* name) {
    auto* self = static_cast<Weapon*>(server_400ffe30(sizeof(Weapon)));
    if (!self) return nullptr;
    server_4086c940(self, nullptr);
    *reinterpret_cast<void**>(self) = table.pointer();
    self->has_next_anchor = self->useable = self->cancel_enable = self->direct = self->aim_during = false;
    self->continuing = self->aiming = self->firing = self->has_safe_point = false;
    self->max_distance = DEFAULT_DISTANCE;
    self->threshold = cosine(25 * DEGREE);
    self->target = self->next = NOBODY;
    self->fire_sequence = -1;
    self->hold = NO_BONE;
    self->safe_point = {};
    return finish(self, name);
}
int __fastcall size(Factory*, void*) { return sizeof(Weapon); }

void* const factory_table[] = {reinterpret_cast<void*>(create), reinterpret_cast<void*>(server_40271a10), reinterpret_cast<void*>(size)};
Factory factory = {factory_table};

void* sender() {
    void* player = server_40187800();
    return player && is_player(player) ? player : nullptr;
}

void change_ammunition(const char* ammunition, int carried) {
    unsigned char* kinds = server_40740320();
    const int kind = server_400c9720(kinds, nullptr, ammunition);
    if (kind != -1) field<int>(kinds, kind * 0x34 + 0x2c) = carried;
}
void __cdecl ammunition_never_ends() { change_ammunition(AMMUNITION, -2); }
void __cdecl ammunition_as_it_was() { change_ammunition(AMMUNITION, 1); }
void __cdecl javelins_never_end() { change_ammunition(JAVELINS, -2); }
void __cdecl javelins_as_they_were() { change_ammunition(JAVELINS, 10); }

void __cdecl fell() {
    void* player = sender();
    const Movement* known = player ? movement(player) : nullptr;
    Weapon* weapon = known && known->moving ? held(player) : nullptr;
    if (!weapon) return;
    return_to_safe_point(weapon);
    reset(weapon);
}

// The maps fire it on whoever falls, so the blow of the floor does not count (NA 1806cf590).
void __cdecl safe_while_falling() {
    void* player = sender();
    if (player && held(player)) ask(player, ADD_STATUS, "revive_invincible_habitant_raid", 1, player, 0, 0);
}

void __cdecl change_angle() {
    void* player = ask<int>(data_40d6ee50, ARGUMENT_COUNT) == 2 ? sender() : nullptr;
    if (Weapon* weapon = player ? held(player) : nullptr)
        weapon->threshold = cosine(static_cast<float>(server_40994f61(ask<const char*>(data_40d6ee50, ARGUMENT, 1))) * DEGREE);
}

void __cdecl own_subweapon_again() {
    void* player = sender();
    if (!player) return;
    field<bool>(player, SECONDARY_GIVEN) = false;
    const int number = server_40537ed0(player, nullptr);
    server_40559a40(player, nullptr, number);
    ask(player, SWITCH_SECONDARY, number);
}

bool contains(const char* text, const char* word) {
    for (; text && *text; ++text)
        if (starts(text, word)) return true;
    return false;
}
}  // namespace

namespace rope {

Vector origin(void* entity) { return *ask<const Vector*>(entity, POSITION); }
Vector forward_of(void* entity) {
    Vector forward;
    server_408ef790(ask<const Vector*>(entity, ANGLES), &forward);
    return forward;
}
bool is_player(void* entity) { return ask<bool>(entity, IS_PLAYER); }
unsigned handle_of(void* entity) { return *ask<const unsigned*>(entity, HANDLE); }
bool animation_condition(void* player, int id) { return server_4081e200(player, nullptr, id); }

void* from_handle(unsigned handle) {
    if (handle == NOBODY) return nullptr;
    unsigned char* place = data_40cb3740 + (handle & 0x3fff) * 0x10 + 4;
    return field<unsigned>(place, 4) == handle >> 14 ? field<void*>(place, 0) : nullptr;
}

void set(Weapon* weapon, bool Weapon::*what, bool value) {
    if (weapon->*what == value) return;
    weapon->*what = value;
    mark_changed(weapon);
}

void command(void* player, const char* text) {
    method<void(__cdecl*)(void*, void*, const char*, ...)>(data_40d6ee50, CLIENT_COMMAND)(data_40d6ee50, field<void*>(player, EDICT), text);
}

void show_target(void* player, void* target, int bone, bool now) {
    if (!player) return;
    if (shows_until_next && !now) {
        --shows_until_next;
        return;
    }
    char text[64] = "cc_clear_rope_hitbox_effect";
    if (target) server_408b88c0(text, sizeof(text), "cc_show_rope_hitbox_effect %d %d\n", ask<int>(data_40d6ee50, ENTITY_INDEX, field<void*>(target, EDICT)), bone);
    command(player, text);
    shows_until_next = 5;
}

Weapon* held(void* player) {
    void* weapon = server_400fd2b0(player, nullptr, server_4081f020(player, nullptr));
    return weapon && *static_cast<void**>(weapon) == table.pointer() ? static_cast<Weapon*>(weapon) : nullptr;
}

bool useable(Weapon* weapon) {
    void* player = owner_of(weapon);
    return player && server_400fd220(player, nullptr, field<int>(weapon, AMMO_TYPE)) > 0 && weapon->useable;
}

Anchor* first_anchor(Weapon* weapon, void* player) {  // NA 180d3b540
    if (weapon->aiming) return aimed_anchor(player, -1, weapon->max_distance, weapon->threshold);
    const Vector from = origin(player), ahead = unit(flat(forward_of(player)));
    Anchor* best = nullptr;
    float best_match = weapon->threshold;
    for (int i = 0; i < hook::anchor_count; ++i) {
        Anchor* anchor = hook::anchors[i];
        const Vector way = origin(anchor) - from;
        const float match = dot(unit(flat(way)), ahead);
        if (anchor->active && way.z >= 0 && match > best_match && length(way) < weapon->max_distance) best_match = match, best = anchor;
    }
    return best;
}

void clear_target(Weapon* weapon) {
    weapon->continuing = weapon->has_safe_point = weapon->firing = false;
    weapon->max_distance = DEFAULT_DISTANCE;
    weapon->target = weapon->next = NOBODY;
    weapon->hold = NO_BONE;
    server_4086ae80(&field<unsigned>(weapon, MODEL), nullptr, nullptr);
    server_40865bb0(&field<unsigned>(weapon, PROP), nullptr, nullptr);
    constexpr bool Weapon::*sent[] = {&Weapon::has_next_anchor, &Weapon::useable, &Weapon::direct, &Weapon::cancel_enable, &Weapon::aim_during};
    for (bool Weapon::*what : sent) set(weapon, what, false);
}

void clear_conditions(void* player) {
    if (void* conditions = server_405380f0(player, nullptr)) {
        ask(conditions, CLEAR_CONDITION, COND_ACTIVATED);
        ask(conditions, CLEAR_CONDITION, COND_DIRECT_ACTIVATED);
    }
}

void reset(Weapon* weapon) {
    ask(weapon, DROP);
    server_408b9e00(&data_40e1c380, nullptr, 0);
    server_408b9de0(&data_40e1c3e8, nullptr, 120.0f);
    clear_target(weapon);
    void* player = owner_of(weapon);
    if (!player) return;
    if (!server_40028310(player, nullptr)) server_4010cb60(player, nullptr, WALK, 0);
    scale_movement(player, -1.0f);
    set_moving(player, false);
    hold_transformation(player, false);
    set_speed_z(player, 0);
    set_target_height(player, 0);
    show_target(player, nullptr, NO_BONE, true);
}

bool reset_weapon(void* player) {
    Weapon* weapon = held(player);
    if (weapon) reset(weapon);
    return weapon;
}

void return_to_safe_point(Weapon* weapon) {
    void* player = weapon->has_safe_point ? owner_of(weapon) : nullptr;
    if (!player) return;
    constexpr unsigned MASK = 0x202420b;
    const Vector now = origin(player), safe = weapon->safe_point, away = flat(now - safe), low = {now.x, now.y, now.z - 100};
    if (dot(away, away) <= 200 && now.z >= safe.z) return;
    Trace trace{};
    server_40027ec0(&now, &low, MASK, weapon, GROUP_OF_THE_HOOK, &trace);
    if (trace.fraction == 1) server_40532480(player, nullptr, safe.x, safe.y, safe.z + 50);
}

}  // namespace rope

// Ammunition of the rope, after the ones of the 1.69.
ORIGINAL(40740320, unsigned char*, __cdecl, (void));
REPLACE(40740320, unsigned char*, __cdecl, (void)) {
    unsigned char* kinds = original_40740320();
    static bool added;
    if (!added) {
        added = true;
        server_400c9a00(kinds, nullptr, AMMUNITION, 0, 1, 0, 0, 1, 1.0f, 0, 4, 8);
    }
    return kinds;
}

// What the projectile of a hook stops at (CHookshotHook virtual 192).
ORIGINAL(40869990, unsigned, __fastcall, (void* projectile, void*));
REPLACE(40869990, unsigned, __fastcall, (void* projectile, void*)) {
    constexpr unsigned CLIPS = 0x30600;
    const unsigned mask = original_40869990(projectile, nullptr), handle = handle_of(projectile);
    for (unsigned known : passing)
        if (known == handle && handle) return mask & ~CLIPS;
    return mask;
}

// Condition of the secondary weapon, in every frame of the player.
ORIGINAL(40830690, void, __fastcall, (void* animation, void*));
REPLACE(40830690, void, __fastcall, (void* animation, void*)) {
    constexpr int SET_CONDITION = 11;
    constexpr unsigned STATES = 0x94, ACTIONS = 0xc8;
    void* player = server_400cac90(animation, nullptr);
    if (!player || !is_player(player)) return;
    settle(player);
    sub_weapon::look_at(player);
    Weapon* weapon = held(player);
    if (!weapon) return original_40830690(animation, nullptr);
    void* conditions = &field<unsigned char>(animation, STATES);
    ask(conditions, SET_CONDITION, !useable(weapon) ? COND_NO_SUBWEAPON : weapon->direct ? COND_DIRECT_ACTIVATED : COND_ACTIVATED, 1);
    if (!server_4076c430(field<void*>(animation, ACTIONS), 1)) ask(conditions, SET_CONDITION, COND_NO_SUBWEAPON, 1);
}

// A blow takes the player off the rope (CHeroesPlayer virtual 67).
ORIGINAL(40557570, int, __fastcall, (void* player, void*, void* damage));
REPLACE(40557570, int, __fastcall, (void* player, void*, void* damage)) {
    const int taken = original_40557570(player, nullptr, damage);
    if (!taken) return taken;
    const Movement* known = movement(player);
    if ((known && known->moving) || animation_condition(player, AS_FIRE))
        if (Weapon* weapon = held(player)) {
            server_4086ca20(weapon, nullptr, 0);
            reset(weapon);
        }
    return taken;
}

// Secondary weapon given by the map: trigger_givesubweapon, itemclass "linkrope".
ORIGINAL(4055a360, void, __fastcall, (void* player, void*, const char* name, int count));
REPLACE(4055a360, void, __fastcall, (void* player, void*, const char* name, int count)) {
    if (!contains(name, "linkrope")) return original_4055a360(player, nullptr, name, count);
    mark_changed(player);
    server_408b8840(&field<char>(player, SECONDARY), name, 0x40);
    void* weapon = held(player);
    if (!weapon) weapon = ask<void*>(player, GIVE_ITEM, NAME, 0, name);
    if (!weapon) return;
    server_400fd1e0(player, nullptr, count, ask<int>(weapon, PRIMARY_AMMO));
    server_40825a60(player, nullptr, NAME);
}

// Entry of the global constructors that precaches weapon_hookshot.
SERVER(40a1d1e0, void, __cdecl, (void));
SERVER(40267520, void*, __fastcall, (void* self, void*, void* precache, const char* name));
SERVER(40267570, void, __cdecl, (const char* name));
SLOT(40a3cbfc, void, __cdecl, (void)) {
    static void* precached[3];
    server_40a1d1e0();
    server_40267520(precached, nullptr, reinterpret_cast<void*>(server_40267570), NAME);

    server_40144440(props[0], "baseclass", 0, &data_40f72cd4, reinterpret_cast<void*>(server_40143c00));
    server_402ac240(props[1], "m_hasNextAnchor", __builtin_offsetof(Weapon, has_next_anchor), 1);
    server_402ac240(props[2], "m_isUseable", __builtin_offsetof(Weapon, useable), 1);
    server_402ac240(props[3], "m_isCancelEnable", __builtin_offsetof(Weapon, cancel_enable), 1);
    server_402ac240(props[4], "m_isDirect", __builtin_offsetof(Weapon, direct), 1);
    server_402ac240(props[5], "m_isAimDuring", __builtin_offsetof(Weapon, aim_during), 1);
    server_40143ed0(&network_table, nullptr, props, 6, "DT_WeaponLinkrope");
    server_40027e20(&network_class, nullptr, CLASS, &network_table);

    table.copy(&data_40c1692c);
    table.set(CLASS_NAME, class_name);
    table.set(SERVER_CLASS, server_class);
    table.set(NETWORK_NAME, class_name);
    table.set(FRAME, on_frame);
    table.set(READY, ready);
    table.set(EVENT, on_event);
    table.set(HELD, on_held);
    table.set(RANGE, range);
    table.set(SPEED, speed);
    table.set(THROW, throw_rope);
    table.set(HIT, on_hit);
    add_factory(&factory, NAME);

    air_speed.add("rope_air_speed", "2000", REPLICATED);
    continue_scale.add("rope_continue_move_scale", "0.1", 0);
    dash_length.add("default_rope_dash_length", "550.0", 0);
    moving_length.add("default_rope_moving_length", "400.0", 0);
    moving_speed_z.add("rope_moving_z_velocity", "100", 0);
    height_limit.add("rope_destination_height_diff", "500", REPLICATED);
    server_408bc430(&commands[0], nullptr, "ammo_linkrope_change_infinite", reinterpret_cast<void*>(ammunition_never_ends), "", 0, nullptr);
    server_408bc430(&commands[1], nullptr, "ammo_linkrope_change_original", reinterpret_cast<void*>(ammunition_as_it_was), "", 0, nullptr);
    server_408bc430(&commands[2], nullptr, "falling_rope_reset", reinterpret_cast<void*>(fell), "", 0, nullptr);
    server_408bc430(&commands[3], nullptr, "set_linkrope_thresoldangle", reinterpret_cast<void*>(change_angle), "", 0, nullptr);
    server_408bc430(&commands[4], nullptr, "update_battle_subweapon_sync", reinterpret_cast<void*>(own_subweapon_again), "", 0, nullptr);
    server_408bc430(&commands[5], nullptr, "rope_falling_invincible", reinterpret_cast<void*>(safe_while_falling), "", 0, nullptr);
    server_408bc430(&commands[6], nullptr, "ammo_javelin_change_infinite", reinterpret_cast<void*>(javelins_never_end), "", 0, nullptr);
    server_408bc430(&commands[7], nullptr, "ammo_javelin_change_original", reinterpret_cast<void*>(javelins_as_they_were), "", 0, nullptr);
}
