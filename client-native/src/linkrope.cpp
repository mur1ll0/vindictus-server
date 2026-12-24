// C_WeaponLinkrope (NA client tWChQKPcCkooXoOx, 181592f20): the rope hook as the client sees it. The server decides the
// anchor; here are the network class, the events of the animation, the choice of the action and the mark on the anchor.
#include "../include/arcana.h"
#include "../include/network169.h"
#include "../include/rope_conditions.h"
#include "../include/rope_movement.h"

namespace rope {
Movement* movement(void* player);  // rope_movement.cpp
}

namespace {
using namespace network;
using client::field;
using client::method;

struct Weapon {
    unsigned char base[0xe68];  // C_WeaponHookshot
    bool has_next_anchor, useable, cancel_enable, direct, aim_during;  // From the server.
    bool falling;               // The player began the pull and the rope has not been thrown again.
    int fall_sequence;          // Number of FALL in the model of the player.
};
constexpr const char *NAME = "weapon_linkrope", *CLASS = "CWeaponLinkrope", *FALL = "chain_move_begin_b";
constexpr const char *AMMUNITION = "AMMO_TYPE_LINKROPE", *JAVELINS = "AMMO_TYPE_JAVELIN";
constexpr int IS_PLAYER = 133, EYE_ANGLES = 10;                                       // C_BaseEntity
constexpr int SERVER_NAME = 13, ANIMATE = 249, OWNER = 401, READY = 412, EVENT = 429, USAGE = 447, SPEED = 449, THROWN = 450;
constexpr int SET_CONDITION = 13, CLEAR_CONDITION = 15, LOOK_AHEAD = 35;              // Conditions of a player
constexpr int SERVER_COMMAND = 6, CLIENT_COMMAND = 7, ARGUMENT_COUNT = 31, ARGUMENT = 32;  // Engine
constexpr unsigned CONDITIONS = 0x187c, SEQUENCE = 0x760, WEAPON_AMMUNITION = 0xce8, ON_ANCHOR = 5;
constexpr int REPLICATED = 0x2000;

CLIENT(38821710, void*, __fastcall, (void* self, void*));                       // C_WeaponHookshot: constructor
CLIENT(38820650, void, __fastcall, (void* self, void*));                        // taken in the hand
CLIENT(38822020, void, __fastcall, (void* self, void*, const char* event));     // events of the animation
CLIENT(3881fff0, void, __fastcall, (void* self, void*, int));                   // C_WeaponHeroesBase: each frame of the animation
CLIENT_DATA(38bf87fc, void*);                                                   // Tables of the entity and of its network part
CLIENT_DATA(38bf8700, void*);
CLIENT_DATA(38fae3ac, RecvTable);                                               // DT_WeaponHookshot
CLIENT_DATA(38fae494, unsigned char);
CLIENT(380bcb50, void, __cdecl, (void* prop, const char* name, int offset, int size, int flags, void* proxy));
CLIENT(380a30d0, void*, __cdecl, (void));                                       // Names of the classes
CLIENT(381242d0, void, __fastcall, (void* node, void*, void* load, const char* name));
CLIENT(38124320, void, __cdecl, (void));                                        // Loads a weapon by name
CLIENT(38024ba0, int, __fastcall, (void* entity, void*, const char* sequence));
CLIENT(38886da0, void, __fastcall, (void* player, void*, int condition));       // As_Cond_*
CLIENT(38063690, void*, __cdecl, (void));                                       // The local player
CLIENT(38054ef0, void*, __cdecl, (int entity));
CLIENT(38a29316, void*, __cdecl, (void* object, int, void* from, void* to, int));  // dynamic_cast
CLIENT_DATA(38c8a4d8, unsigned char);                                           // C_BaseEntity, C_BaseAnimating: type
CLIENT_DATA(38c8a4b8, unsigned char);
CLIENT(3891fb40, void*, __fastcall, (void* self, void*, const char* name, void* run, const char* help, int flags, void* complete));
CLIENT(3891fbf0, void*, __fastcall, (void* self, void*, const char* name, const char* value, int flags));

// Mark on a part of an entity, the one Arisha uses.
CLIENT(38729bf0, void*, __fastcall, (void* self, void*, const char* effect, int count, float scale));
CLIENT(38729370, bool, __fastcall, (void* self, void*, void* entity, int part));
CLIENT(38729d50, void, __fastcall, (void* self, void*, void* entity, int part));
CLIENT(38729a10, void, __fastcall, (void* self, void*));

// Secondary weapon
CLIENT(3800b3e0, void*, __fastcall, (void* animation, void*));                  // Player of an animation
CLIENT(38887bd0, int, __fastcall, (void* player, void*));                       // Its place
CLIENT(38887be0, const char*, __fastcall, (void* player, void*));               // Its name
CLIENT(3800fc50, void*, __fastcall, (void* player, void*, int place));
CLIENT(38010050, int, __fastcall, (void* player, void*, int kind));             // Ammunition left
CLIENT(387ab880, bool, __cdecl, (void* player, int));                           // Not forbidden in this battle
CLIENT(38009bd0, void, __fastcall, (void* kinds, void*, const char* name, int damage, int tracer, int, int carried, int, float force, int, int splash_from, int splash_to));
CLIENT(380098f0, int, __fastcall, (void* kinds, void*, const char* name));

Table<457> entity_table;
Table<12> networkable_table;
RecvTable table;
unsigned char props[6][0x3c], loader[12], air_speed[0x68], commands[6][0x24];
unsigned char mark[0x30];

bool same_text(const char* a, const char* b) {
    while (*a && *a == *b) ++a, ++b;
    return *a == *b;
}
bool begins(const char* text, const char* with) {
    while (*with && *text == *with) ++text, ++with;
    return !*with;
}

void* owner(void* weapon) { return method<void*(__fastcall*)(void*, void*)>(weapon, OWNER)(weapon, nullptr); }
bool is_player(void* entity) { return entity && method<bool(__fastcall*)(void*, void*)>(entity, IS_PLAYER)(entity, nullptr); }
void ask_server(const char* text) {
    method<void(__fastcall*)(void*, void*, const char*, int)>(data_38cd2f0c, SERVER_COMMAND)(data_38cd2f0c, nullptr, text, 1);
}

const char* __cdecl class_name() { return "C_WeaponLinkrope"; }
const char* __cdecl server_name() { return CLASS; }

void __fastcall on_event(Weapon* self, void*, const char* event) {
    void* player;
    if (begins(event, "setcond_continue")) {
        if (self->has_next_anchor && (player = owner(self))) client_38886da0(player, nullptr, rope::AS_CONTINUE);
    } else if (begins(event, "setcond_cancel")) {
        if (self->cancel_enable && (player = owner(self))) client_38886da0(player, nullptr, rope::AS_CANCEL);
    } else if (begins(event, "fire_rope")) {
        self->falling = false;
    } else if (begins(event, "fallen")) {
        if (!self->falling) ask_server("falling_rope_reset");
        self->falling = false;
    } else {
        client_38822020(self, nullptr, event);
    }
}

void __fastcall animate(Weapon* self, void*, int value) {
    if (void* player = owner(self)) {
        if (self->fall_sequence == -1) self->fall_sequence = client_38024ba0(player, nullptr, FALL);
        if (self->fall_sequence == field<int>(player, SEQUENCE)) self->falling = true;
    }
    client_3881fff0(self, nullptr, value);
}

void __fastcall ready(Weapon* self, void*) {
    void* player = owner(self);
    if (void* conditions = player ? field<void*>(player, CONDITIONS) : nullptr) {
        const float* angles = method<const float*(__fastcall*)(void*, void*)>(player, EYE_ANGLES)(player, nullptr);
        method<void(__fastcall*)(void*, void*, float)>(conditions, LOOK_AHEAD)(conditions, nullptr, angles[1]);
    }
    client_38820650(self, nullptr);
}

void __fastcall on_usage(Weapon* self, void*, int usage) {
    void* player = usage == ON_ANCHOR ? owner(self) : nullptr;
    if (rope::Movement* known = player ? rope::movement(player) : nullptr) known->last_sequence = -1;
}
float __fastcall speed(Weapon*, void*) { return field<float>(field<void*>(air_speed, 0x18), 0x28); }
void __fastcall on_thrown(Weapon* self, void*) { self->has_next_anchor = self->aim_during = false; }

void* __cdecl make() {
    auto* self = static_cast<Weapon*>(client_380528b0(sizeof(Weapon)));
    if (!self) return nullptr;
    client_38821710(self, nullptr);
    self->fall_sequence = -1;
    field<void*>(self, 0) = entity_table.pointer();
    field<void*>(self, NETWORKABLE) = networkable_table.pointer();
    return self;
}
void* __cdecl create(int entity, int serial) {
    void* self = make();
    if (!self) return nullptr;
    method<void(__fastcall*)(void*, void*, int, int)>(self, INITIALIZE)(self, nullptr, entity, serial);
    return static_cast<unsigned char*>(self) + NETWORKABLE;
}
ClientClass network_class = {create, nullptr, CLASS, &table, nullptr, 0};
ClientClass* __cdecl client_class() { return &network_class; }

// Commands the server sends to mark the anchor the rope would take.
int argument(int place) {
    const char* text = method<const char*(__fastcall*)(void*, void*, int)>(data_38cd2f0c, ARGUMENT)(data_38cd2f0c, nullptr, place);
    const bool negative = *text == '-';
    int value = 0;
    for (text += negative; *text >= '0' && *text <= '9'; ++text) value = value * 10 + *text - '0';
    return negative ? -value : value;
}
void __cdecl show_mark() {
    if (method<int(__fastcall*)(void*, void*)>(data_38cd2f0c, ARGUMENT_COUNT)(data_38cd2f0c, nullptr) != 3) return;
    if (!is_player(client_38063690())) return;
    void* entity = client_38054ef0(argument(1));
    if (entity) entity = client_38a29316(entity, 0, &data_38c8a4d8, &data_38c8a4b8, 0);
    if (!entity) return;
    // An anchor has a single part and the server names none (-1); the NA reads what comes before the first one.
    int part = argument(2);
    if (part < 0) part = 0;
    if (!field<void*>(mark, 0)) client_38729bf0(mark, nullptr, "effects/m3_20_token_01.efx", 1, -1.0f);
    if (client_38729370(mark, nullptr, entity, part)) return;
    client_38729a10(mark, nullptr);
    client_38729d50(mark, nullptr, entity, part);
}
void __cdecl clear_mark() {
    if (field<void*>(mark, 0)) client_38729a10(mark, nullptr);
}
}  // namespace

// Kinds of ammunition: the numbers must be the ones of server.dll.
ORIGINAL(3878a040, unsigned char*, __cdecl, (void));
REPLACE(3878a040, unsigned char*, __cdecl, (void)) {
    unsigned char* kinds = original_3878a040();
    static bool added;
    if (!added) {
        added = true;
        client_38009bd0(kinds, nullptr, AMMUNITION, 0, 1, 0, 0, 1, 1.0f, 0, 4, 8);
    }
    return kinds;
}
namespace {
void change_ammunition(const char* ammunition, int carried) {
    unsigned char* kinds = replace_3878a040();
    const int kind = client_380098f0(kinds, nullptr, ammunition);
    if (kind != -1) field<int>(kinds, kind * 0x34 + 0x2c) = carried;
}
void __cdecl ammunition_never_ends() { change_ammunition(AMMUNITION, -2); }
void __cdecl ammunition_as_it_was() { change_ammunition(AMMUNITION, 1); }
void __cdecl javelins_never_end() { change_ammunition(JAVELINS, -2); }
void __cdecl javelins_as_they_were() { change_ammunition(JAVELINS, 10); }
}  // namespace

// Condition of the secondary weapon the action tables test (NA client 180227be0).
ORIGINAL(38894fe0, void, __fastcall, (void* animation, void*));
REPLACE(38894fe0, void, __fastcall, (void* animation, void*)) {
    constexpr unsigned STATES = 0x94, PLAYER = 0xf0;
    void* player = client_3800b3e0(animation, nullptr);
    if (!is_player(player)) return;
    void* conditions = &field<unsigned char>(animation, STATES);
    auto clear = method<void(__fastcall*)(void*, void*, int)>(conditions, CLEAR_CONDITION);
    auto set = method<bool(__fastcall*)(void*, void*, int, int)>(conditions, SET_CONDITION);
    clear(conditions, nullptr, rope::COND_ACTIVATED);
    clear(conditions, nullptr, rope::COND_DIRECT_ACTIVATED);
    const char* name = client_38887be0(player, nullptr);
    if (name && !same_text(name, NAME) && arcana::only_moves(player)) {
        set(conditions, nullptr, rope::COND_NO_SUBWEAPON, 1);
        return;
    }
    if (!name || !same_text(name, NAME)) return original_38894fe0(animation, nullptr);
    auto* weapon = static_cast<Weapon*>(client_3800fc50(player, nullptr, client_38887bd0(player, nullptr)));
    int condition = rope::COND_NO_SUBWEAPON;
    if (weapon && same_text(method<const char*(__cdecl*)()>(weapon, SERVER_NAME)(), CLASS) && weapon->useable &&
        client_38010050(player, nullptr, field<int>(weapon, WEAPON_AMMUNITION)) > 0)
        condition = weapon->direct ? rope::COND_DIRECT_ACTIVATED : rope::COND_ACTIVATED;
    set(conditions, nullptr, condition, 1);
    if (!client_387ab880(field<void*>(animation, PLAYER), 1)) set(conditions, nullptr, rope::COND_NO_SUBWEAPON, 1);
}

// Entering a town: the ammunition a battle changed goes back.
ORIGINAL(385281b0, void, __fastcall, (void* self, void*));
REPLACE(385281b0, void, __fastcall, (void* self, void*)) {
    original_385281b0(self, nullptr);
    method<void(__fastcall*)(void*, void*, const char*)>(data_38cd2f0c, CLIENT_COMMAND)(data_38cd2f0c, nullptr, "ammo_linkrope_change_original;");
}

// Entry of the global constructors that gives the name of the hookshot to the list of classes.
CLIENT(38abdd50, void, __cdecl, (void));
SLOT(38adf200, void, __cdecl, (void)) {
    client_38abdd50();
    entity_table.copy(&data_38bf87fc);
    entity_table.set(CLASS_NAME, class_name);
    entity_table.set(SERVER_NAME, server_name);
    entity_table.set(ANIMATE, animate);
    entity_table.set(READY, ready);
    entity_table.set(EVENT, on_event);
    entity_table.set(USAGE, on_usage);
    entity_table.set(SPEED, speed);
    entity_table.set(THROWN, on_thrown);
    networkable_table.copy(&data_38bf8700);
    networkable_table.set(GET_CLIENT_CLASS, client_class);

    client_380bc8f0(props[0], "baseclass", 0, 0, &data_38fae3ac, reinterpret_cast<void*>(client_380bca60));
    client_380bcb50(props[1], "m_hasNextAnchor", __builtin_offsetof(Weapon, has_next_anchor), 1, 0, nullptr);
    client_380bcb50(props[2], "m_isUseable", __builtin_offsetof(Weapon, useable), 1, 0, nullptr);
    client_380bcb50(props[3], "m_isCancelEnable", __builtin_offsetof(Weapon, cancel_enable), 1, 0, nullptr);
    client_380bcb50(props[4], "m_isDirect", __builtin_offsetof(Weapon, direct), 1, 0, nullptr);
    client_380bcb50(props[5], "m_isAimDuring", __builtin_offsetof(Weapon, aim_during), 1, 0, nullptr);
    client_380bc7d0(&table, nullptr, props, 6, "DT_WeaponLinkrope");
    add_class(&network_class);

    void* names = client_380a30d0();
    method<void(__fastcall*)(void*, void*, const char*, const char*, int, void*)>(names, 1)(
        names, nullptr, NAME, CLASS, sizeof(Weapon), reinterpret_cast<void*>(make));
    client_381242d0(loader, nullptr, reinterpret_cast<void*>(client_38124320), NAME);

    client_3891fbf0(air_speed, nullptr, "rope_air_speed", "2000", REPLICATED);
    client_3891fb40(commands[0], nullptr, "cc_show_rope_hitbox_effect", reinterpret_cast<void*>(show_mark), "", 0, nullptr);
    client_3891fb40(commands[1], nullptr, "cc_clear_rope_hitbox_effect", reinterpret_cast<void*>(clear_mark), "", 0, nullptr);
    client_3891fb40(commands[2], nullptr, "ammo_linkrope_change_infinite", reinterpret_cast<void*>(ammunition_never_ends), "", 0, nullptr);
    client_3891fb40(commands[3], nullptr, "ammo_linkrope_change_original", reinterpret_cast<void*>(ammunition_as_it_was), "", 0, nullptr);
    client_3891fb40(commands[4], nullptr, "ammo_javelin_change_infinite", reinterpret_cast<void*>(javelins_never_end), "", 0, nullptr);
    client_3891fb40(commands[5], nullptr, "ammo_javelin_change_original", reinterpret_cast<void*>(javelins_as_they_were), "", 0, nullptr);
}
