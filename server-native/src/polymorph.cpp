// Transformation into a character of the story (NA): the status effect "polymorph_csf" gives the host of the local game the
// look, class, numbers, skills and quick slots of a sheet of scripts/change_csf_info.txt. In town the player object stays the
// one of the character, with another look; in a battle it is born already with the class of the sheet, and the effect fills it.
// The NA hands that class over to the next map in the variable cl_polymorph_playerclass; here the state itself does it, for it
// lives as long as the DLL.
#include "../include/equal_quest.h"
#include "../include/linkrope.h"
#include "../include/npc169.h"
#include "../include/polymorph_player.h"
#include "../include/rope_player.h"

using npc::ask;
using server::field;

SERVER(402f9c30, void*, __cdecl, (void));                                                   // Host of the local game
SERVER(408c3550, void*, __cdecl, (const char* module));                                     // Its CreateInterface
SERVER(408b4870, void*, __cdecl, (unsigned bytes));                                         // KeyValues
SERVER(408b4990, void*, __fastcall, (void* keys, void*, const char* name));
SERVER(408b4a10, bool, __fastcall, (void* keys, void*, void* files, const char* path, const char* where, int));
SERVER(408b5fb0, void, __fastcall, (void* keys, void*));
SERVER(408b53c0, void*, __fastcall, (void* keys, void*, const char* name, int create));
SERVER(408b66a0, const char*, __fastcall, (void* keys, void*, const char* name, const char* other));
SERVER(408b5570, int, __fastcall, (void* keys, void*, const char* name, int other));
SERVER(408b4700, void*, __fastcall, (void* keys, void*));                                   // First inside
SERVER(408b4710, void*, __fastcall, (void* keys, void*));                                   // Next beside
SERVER(408b44d0, const char*, __fastcall, (void* keys, void*));                             // Name
SERVER(40994755, int, __cdecl, (const char* a, const char* b));                             // Compares ignoring the case
SERVER(4081bae0, void, __fastcall, (void* costume, void*, int look));                       // Class of the look
SERVER(40819360, void, __fastcall, (void* costume, void*, const void* shape, int look));    // Shape of the body
SERVER(4056a140, bool, __cdecl, (void* player, const char* path, int, int, int, int, int weapon, int second));
SERVER(405465d0, void, __fastcall, (void* player, void*));                                  // Builds the model again
SERVER(4040e8e0, void, __fastcall, (void* player, void*, float height));
SERVER(4081e130, void, __fastcall, (void* player, void*));                                  // Speed of the attacks
SERVER(400f2b00, void, __fastcall, (void* player, void*, int most));                        // Stamina
SERVER(40537ed0, int, __fastcall, (void* player, void*));                                   // Number in the party
SERVER(405380a0, void*, __fastcall, (void* player, void*));                                 // State of the actions
SERVER(407efcb0, void, __fastcall, (void* state, void*));                                   // Reads the actions of the class
SERVER(407c4510, void, __fastcall, (void* skills, void*, int look));                        // Words of the class
SERVER(407c46d0, void, __fastcall, (void* skills, void*));                                  // Forgets all
SERVER(407c51d0, void, __fastcall, (void* skills, void*, const char* name, int rank));
SERVER(40540910, void, __fastcall, (void* player, void*, bool all));                        // Empties the quick slots
SERVER(407de430, void, __fastcall, (void* slots, void*, int from));                         // Selected skill
SERVER(407ded60, void, __fastcall, (void* slots, void*, int slot, int skill));
SERVER(407deee0, void, __fastcall, (void* slots, void*));
SERVER(405270a0, int, __cdecl, (const char* name));                                         // Skill or item by name
SERVER(40532660, void, __fastcall, (void* player, void*, int slot, int what, int count, int));
SERVER(40598ec0, void, __fastcall, (void* player, void*, int kind));                        // Shield it holds
SERVER(405473f0, void, __fastcall, (void* player, void*));                                 // As 4055a270 does before a class
SERVER(4055a190, int, __fastcall, (void* player, void*, int look));
SERVER(405301b0, void*, __cdecl, (const char* kind, void* edict));                          // A player for who connects
SERVER(405395d0, void, __fastcall, (void* player, void*, const char* name));
SERVER(4081f010, void*, __fastcall, (void* player, void*));                                 // Null until its class is ready
SERVER(40701d70, void, __fastcall, (void* flag, void*, const bool* value));
SERVER(404f6290, void*, __fastcall, (void* effect, void*));                                 // Status effects, as in freeze_player.cpp
SERVER(404f5930, void*, __fastcall, (void* effect, void*, int target));
SERVER(404f5c50, const char*, __fastcall, (void* effect, void*, const char* name, const char* other));
SERVER(404f6db0, void, __fastcall, (void* target, void*));
SERVER(404fd6d0, void*, __fastcall, (void* memory, void*, const char* name, void*(__cdecl* make)()));
SERVER(401d3890, void*, __cdecl, (unsigned bytes));
using EffectMethods = void*[7];
SERVER_DATA(40b94394, EffectMethods);  // Methods of the effect "statue"
SERVER_DATA(40d6ee50, void*);          // Engine
SERVER_DATA(40d6ee5c, unsigned char*); // Files
SERVER_DATA(40f5a0dc, void*);          // State of the game, once somebody asked for it
using Names = const char*[10];
SERVER_DATA(40cfa1b0, Names);          // Classes

ORIGINAL(4054ecf0, void, __fastcall, (void* player, void*, int number));
ORIGINAL(40539060, int, __fastcall, (void* player, void*));
ORIGINAL(40532920, int, __fastcall, (void* player, void*, int stat));
extern "C" void* _ReturnAddress(void);
#pragma intrinsic(_ReturnAddress)

namespace {
constexpr unsigned CLASS = 0x1400, COSTUME = 0x156c, BUST = 0xb70, SKILLS = 0x2ee0, SLOTS = 0x31b8, EDICT = 0x178, HELD = 0x21c, SENT_MAX = 0x80, KEYS_BYTES = 0x28;
constexpr unsigned SHIELD_KIND = 0x830, SHIELD_KIND_BYTES = 0x104;
constexpr int STATE = 2, MAX_CHANGED = 138, SET_STAMINA = 402, BARE = 448, EXPRESSIONS = 290, QUICK_SLOTS = 551, SHIELD = 584;
constexpr int IN_BATTLE = 10, REPLAYING = 13, IN_TOWN = 14, LEAVING = 20;  // Questions to the state of the game (NA 14, 17, 18, 28)
constexpr int ENTERING = 0x17, BORN_AGAIN = 0x26;                          // Its states (NA 0x1a, 0x2b)
constexpr int INDEX_OF = 20, HOST = 1, CLASSES = 10, SKILL_SLOTS = 32, ITEM_SLOTS = 20;

struct Tree {
    static void* find(void* keys, const char* name) { return server_408b53c0(keys, nullptr, name, 0); }
    static const char* text(void* keys, const char* name, const char* other) { return server_408b66a0(keys, nullptr, name, other); }
    static int number(void* keys, const char* name, int other) { return server_408b5570(keys, nullptr, name, other); }
    static void* first(void* keys) { return server_408b4700(keys, nullptr); }
    static void* next(void* keys) { return server_408b4710(keys, nullptr); }
    static const char* name(void* keys) { return server_408b44d0(keys, nullptr); }
    static bool same(const char* a, const char* b) { return a && b && server_40994755(a, b) == 0; }
};

struct State {
    bool active = false;
    int look = 0, number = 0;
    const void* shown = nullptr;  // Player object the clients see with the sheet
    int used[ITEM_SLOTS] = {};  // Of each quick slot, in this battle
    polymorph::Sheet sheet;
} state;


void* game() {
    if (!data_40f5a0dc)
        if (void* create = server_408c3550("engine.dll"))
            data_40f5a0dc = reinterpret_cast<void*(__cdecl*)(const char*, int*)>(create)("GameStateManager001", nullptr);
    return data_40f5a0dc;
}

bool game_is(int question) { return game() && ask<bool>(game(), question); }
int game_state() { return game() ? ask<int>(game(), STATE) : 0; }

// NA 1801f6c40.
bool transformed() { return state.active && !game_is(LEAVING) && !game_is(REPLAYING); }

int class_of(const char* name) {
    for (int i = 0; i < CLASSES; ++i)
        if (Tree::same(data_40cfa1b0[i], name)) return i;
    return 0;
}

void set_max_health(void* player, int value) {
    npc::server_4002aa90(&field<unsigned char>(player, npc::MAX_HEALTH), nullptr, value);
    int& sent = field<int>(player, SENT_MAX);
    if (sent == value) return;
    ask(player, MAX_CHANGED, &sent);
    sent = value;
}

void set_stamina(void* player, int value) {
    server_400f2b00(player, nullptr, value);
    ask(player, SET_STAMINA, value);
}

// NA CHeroesShield +0x3378: which shield it is, whatever the one the character owns.
void set_shield(void* shield, void* player) {
    if (!shield || !Tree::same(state.sheet.sub_weapon, "SHIELD")) return;
    char* kind = &field<char>(shield, SHIELD_KIND);
    if (Tree::same(kind, "SHIELD")) return;
    polymorph::put(kind, SHIELD_KIND_BYTES, "SHIELD");
    rope::mark_changed(shield);
    server_40598ec0(player, nullptr, 1);
}

void set_look(void* player) {
    void* costume = &field<unsigned char>(player, COSTUME);
    server_4081bae0(costume, nullptr, state.look);
    server_4056a140(player, state.sheet.csf, 1, 1, 1, 1, 1, 1);
    // The sheet has no shape of body: the one of the class.
    const int no_shape[8] = {};
    server_40819360(costume, nullptr, no_shape, state.look);
    static const float HEIGHTS[CLASSES] = {1, 1, 0.95f, 1, 1, 1, 1, 0.89f, 1, 0.95f}, BUSTS[CLASSES] = {1, 1, 0.7f, 1, 1, 1, 1, 0.55f, 1.33f, 1};
    server_4040e8e0(player, nullptr, HEIGHTS[state.look]);
    field<float>(player, BUST) = BUSTS[state.look];
    server_405465d0(player, nullptr);
}

void set_skills(void* player) {
    void* skills = field<void*>(player, SKILLS);
    if (!skills) return;
    server_407c4510(skills, nullptr, state.look);
    if (!state.sheet.skills) return;
    server_407c46d0(static_cast<unsigned char*>(skills) + 8, nullptr);
    for (void* one = Tree::first(state.sheet.skills); one; one = Tree::next(one)) server_407c51d0(skills, nullptr, Tree::name(one), Tree::number(one, nullptr, 0));
}

void set_quick_slots(void* player) {
    void* slots = &field<unsigned char>(player, SLOTS);
    server_40540910(player, nullptr, true);
    for (int i = 0; i < SKILL_SLOTS; ++i) server_407ded60(slots, nullptr, i, -1);
    server_407de430(slots, nullptr, -1);
    if (!game_is(IN_BATTLE))
        for (int& used : state.used) used = 0;
    for (void* one = state.sheet.quick_slots ? Tree::first(state.sheet.quick_slots) : nullptr; one; one = Tree::next(one)) {
        const char* name = Tree::name(one);
        const int what = server_405270a0(name);
        int slot, count = 1;
        if (polymorph::starts(name, "skill_")) {
            slot = Tree::number(one, nullptr, -1);
            if (what == -1 || slot < 0 || slot >= SKILL_SLOTS) continue;
            server_407ded60(slots, nullptr, slot, what);
        } else {
            if (!polymorph::slot_and_count(Tree::text(one, nullptr, ""), &slot, &count) || what == -1 || slot >= ITEM_SLOTS) continue;
            count = count > state.used[slot] ? count - state.used[slot] : 0;
        }
        server_40532660(player, nullptr, slot, what, count, 0);
    }
    server_407deee0(slots, nullptr);
}

bool host(void* edict) { return ask<int>(data_40d6ee50, INDEX_OF, edict) == HOST; }
}  // namespace

namespace polymorph {

bool is(const void* player) { return player && transformed() && server_402f9c30() == player; }
int sheet_number(const void* player) { return player && player == state.shown ? state.number : 0; }
void forget(const void* player) {
    if (player == state.shown) state.shown = nullptr;
}

bool apply(void* player, const char* name, bool again) {
    if (!player || (!again && state.active && Tree::same(state.sheet.name, name))) return false;
    void* memory = server_408b4870(KEYS_BYTES);
    if (!memory) return false;
    void* root = server_408b4990(memory, nullptr, "csfInfo");
    void* files = data_40d6ee5c ? data_40d6ee5c + 4 : nullptr;
    if (!server_408b4a10(root, nullptr, files, FILE, nullptr, 1) || !read<Tree>(&state.sheet, root, name)) {
        server_408b5fb0(root, nullptr);
        return false;
    }
    if (game_is(IN_TOWN)) ask(player, BARE, false);
    state.active = true;
    state.look = class_of(state.sheet.look);
    state.number = number_of<Tree>(root, name);
    state.shown = player;
    server_4081e130(player, nullptr);

    const int health = state.sheet.stats[HEALTH];
    set_max_health(player, health);
    if (!game_is(IN_BATTLE) || game_state() == ENTERING || npc::hidden(player, npc::HEALTH) > health) npc::set_health(player, health);
    set_stamina(player, state.sheet.stats[STAMINA]);
    set_look(player);
    set_shield(ask<void*>(player, SHIELD), player);
    ask(player, EXPRESSIONS);
    set_skills(player);
    if (void* actions = server_405380a0(player, nullptr)) server_407efcb0(actions, nullptr);
    set_quick_slots(player);
    state.sheet.skills = state.sheet.quick_slots = nullptr;
    rope::mark_changed(player);
    server_408b5fb0(root, nullptr);
    return true;
}

void undo(void* player) {
    if (!state.active) return;
    state.active = false;
    if (!player) return;
    state.sheet = Sheet();
    state.shown = nullptr;
    const int number = server_40537ed0(player, nullptr);
    original_4054ecf0(player, nullptr, number);
    const auto own = [&](int stat) { return original_40532920(player, nullptr, stat); };
    set_max_health(player, own(HEALTH));
    npc::set_health(player, own(HEALTH));
    set_stamina(player, own(STAMINA));
    server_4081e130(player, nullptr);
    if (void* skills = field<void*>(player, SKILLS)) server_407c4510(skills, nullptr, original_40539060(player, nullptr));
    ask(player, QUICK_SLOTS, number);
    ask(player, EXPRESSIONS);
    if (void* actions = server_405380a0(player, nullptr)) server_407efcb0(actions, nullptr);
    rope::mark_changed(player);
}

}  // namespace polymorph

using polymorph::is;

// Class and numbers the rest of the game asks for (NA 1806afdf0, 1806a2d80).
REPLACE(40539060, int, __fastcall, (void* player, void*)) { return is(player) ? state.look : original_40539060(player, nullptr); }
REPLACE(40532920, int, __fastcall, (void* player, void*, int stat)) {
    constexpr int BALANCE = 19, NO_CLASS_BALANCE = 0x50;
    if (int equal; equal_quest::number_changes(player, stat, _ReturnAddress(), &equal)) return equal;
    if (stat < 0 || stat >= polymorph::STATS || !is(player)) return original_40532920(player, nullptr, stat);
    if (stat == BALANCE && !server_4081f010(player, nullptr)) return NO_CLASS_BALANCE;
    return state.sheet.stats[stat] > 0 ? state.sheet.stats[stat] : 0;
}

// The look is the one of the sheet, whatever the character puts on or takes off (NA 1806ddf00, 1806c6300).
REPLACE(4054ecf0, void, __fastcall, (void* player, void*, int number)) {
    if (!is(player)) original_4054ecf0(player, nullptr, number);
}
ORIGINAL(40568c30, int, __cdecl, (void* player, void* look, int shape));
REPLACE(40568c30, int, __cdecl, (void* player, void* look, int shape)) { return is(player) ? 1 : original_40568c30(player, look, shape); }
ORIGINAL(40556920, void, __fastcall, (void* player, void*, bool bare));
REPLACE(40556920, void, __fastcall, (void* player, void*, bool bare)) {
    if (!is(player)) original_40556920(player, nullptr, bare);
}
// The water of the hot spring undresses who is in it: it must not think it did.
ORIGINAL(40702320, void, __fastcall, (void* spring, void*));
REPLACE(40702320, void, __fastcall, (void* spring, void*)) {
    constexpr unsigned HOST_IN_WATER = 0x400;
    const bool before = field<bool>(spring, HOST_IN_WATER);
    original_40702320(spring, nullptr);
    if (field<bool>(spring, HOST_IN_WATER) != before && is(server_402f9c30())) server_40701d70(&field<bool>(spring, HOST_IN_WATER), nullptr, &before);
}

// The character is put back as it was by the end of the effect, not by this (NA 1806c6090).
ORIGINAL(4055b910, void, __fastcall, (void* player, void*));
REPLACE(4055b910, void, __fastcall, (void* player, void*)) {
    if (!is(player)) original_4055b910(player, nullptr);
}

// Class the object looks at directly.
template <typename Work>
static void as_the_sheet(void* player, Work work) {
    int& look = field<int>(player, CLASS);
    const int own = look;
    if (is(player)) look = state.look;
    work();
    look = own;
}
ORIGINAL(4054dfa0, void, __fastcall, (void* player, void*));
REPLACE(4054dfa0, void, __fastcall, (void* player, void*)) {
    as_the_sheet(player, [&] { original_4054dfa0(player, nullptr); });
}

// The player the host becomes when he enters a battle (NA 1805d0e50, 1806c32d0).
ORIGINAL(403712c0, void, __cdecl, (void* edict, const char* name));
REPLACE(403712c0, void, __cdecl, (void* edict, const char* name)) {
    if (transformed() && !game_is(IN_TOWN) && host(edict)) {
        char kind[polymorph::TEXT + 8] = "player_";
        polymorph::put(kind + 7, polymorph::TEXT, data_40cfa1b0[state.look]);
        if (void* player = server_405301b0(kind, edict)) {
            server_405395d0(player, nullptr, name);
            return;
        }
    }
    original_403712c0(edict, name);
}
// 4055a270 looks the class up by the client's cl_playerclass; he takes the one of the sheet the same way.
ORIGINAL(4055a270, void, __fastcall, (void* player, void*));
REPLACE(4055a270, void, __fastcall, (void* player, void*)) {
    if (!transformed() || game_is(IN_TOWN) || !host(field<void*>(player, EDICT))) return original_4055a270(player, nullptr);
    void** methods = *static_cast<void***>(player);
    const int mode = reinterpret_cast<int(__fastcall*)(void*, void*)>(methods[489])(player, nullptr);
    reinterpret_cast<void(__fastcall*)(void*, void*, int)>(methods[486])(player, nullptr, mode == 1 ? 1 : 2);
    field<int>(player, CLASS) = -1;  // The next call announces the new one
    server_405473f0(player, nullptr);
    if (void* held = field<void*>(player, HELD)) reinterpret_cast<void(__fastcall*)(void*, void*)>((*static_cast<void***>(held))[3])(held, nullptr);
    server_4055a190(player, nullptr, state.look);
}

// He is born as he was, and the status effect transforms him again (NA 1806c0da0).
ORIGINAL(4055b480, void, __fastcall, (void* player, void*));
REPLACE(4055b480, void, __fastcall, (void* player, void*)) {
    const bool again = game_state() == BORN_AGAIN;
    if (!again && is(player)) polymorph::undo(nullptr);
    original_4055b480(player, nullptr);
    if (!again || !is(player)) return;
    char name[polymorph::TEXT];
    polymorph::put(name, polymorph::TEXT, state.sheet.name);
    polymorph::apply(player, name, true);
}

// No voice of the character (NA 1806c4b30).
ORIGINAL(40531280, void, __fastcall, (void* player, void*, int how));
REPLACE(40531280, void, __fastcall, (void* player, void*, int how)) {
    if (!is(player)) original_40531280(player, nullptr, how);
}

// What the sheet lends runs out in the battle (NA 1801f8e40).
ORIGINAL(405558c0, bool, __fastcall, (void* player, void*, int slot, bool* last));
REPLACE(405558c0, bool, __fastcall, (void* player, void*, int slot, bool* last)) {
    const bool done = original_405558c0(player, nullptr, slot, last);
    if (done && slot >= 0 && slot < ITEM_SLOTS && is(player)) ++state.used[slot];
    return done;
}

ORIGINAL(405a0730, void, __fastcall, (void* shield, void*));
REPLACE(405a0730, void, __fastcall, (void* shield, void*)) {
    constexpr unsigned OWNER = 0x708;
    original_405a0730(shield, nullptr);
    void* player = rope::from_handle(field<unsigned>(shield, OWNER));
    if (is(player)) set_shield(shield, player);
}

// The status effect (NA 180ad61c0, 180ad6330). The beginning and the end receive one word, that nothing here needs.
static void __fastcall begin(void* effect, void*, int) {
    constexpr unsigned TARGET = 4;
    if (game_is(LEAVING) || game_is(REPLAYING)) {
        if (void* target = field<void*>(effect, TARGET)) server_404f6db0(target, nullptr);
        return;
    }
    if (void* player = server_404f5930(effect, nullptr, 1)) polymorph::apply(player, server_404f5c50(effect, nullptr, "typeName", ""), false);
}
static void __fastcall end(void* effect, void*, int) {
    if (game_is(IN_BATTLE)) return;
    if (void* player = server_404f5930(effect, nullptr, 1)) polymorph::undo(player);
}

static void* methods[7];
static void* __cdecl make() {
    constexpr unsigned BYTES = 0x98;
    void* effect = server_401d3890(BYTES);
    if (!effect) return nullptr;
    server_404f6290(effect, nullptr);
    *static_cast<void***>(effect) = methods;
    return effect;
}

SERVER(40a04fd0, void, __cdecl, (void));
SLOT(40a3a360, void, __cdecl, (void)) {
    server_40a04fd0();
    for (int i = 0; i < 7; ++i) methods[i] = data_40b94394[i];
    methods[1] = reinterpret_cast<void*>(begin), methods[3] = reinterpret_cast<void*>(end);
    static unsigned char memory[4];
    server_404fd6d0(memory, nullptr, "polymorph_csf", make);
}
