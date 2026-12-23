// The local player as a character of the story (NA client 1801f4830..1801f5ae0). The server says which sheet of
// scripts/change_csf_info.txt he has on (m_polymorphSheet); class, numbers, skills, names and quick slots come from the file.
// The refusals of the NA about its raids, workshops and objects to sit on have nothing to refuse here: the 1.69 has none.
#include "../include/polymorph_player.h"
#include "../include/rope_movement.h"

namespace rope { Movement* movement(void* player); }

using client::field;

CLIENT(38916210, void*, __cdecl, (unsigned bytes));  // KeyValues
CLIENT(38916310, void*, __fastcall, (void* keys, void*, const char* name));
CLIENT(38916390, bool, __fastcall, (void* keys, void*, void* files, const char* path, const char* where, int));
CLIENT(38917930, void, __fastcall, (void* keys, void*));
CLIENT(38916d40, void*, __fastcall, (void* keys, void*, const char* name, int create));
ORIGINAL(38917ff0, const char*, __fastcall, (void* keys, void*, const char* name, const char* other));
CLIENT(38916ef0, int, __fastcall, (void* keys, void*, const char* name, int other));
CLIENT(389160a0, void*, __fastcall, (void* keys, void*));  // First
CLIENT(389160b0, void*, __fastcall, (void* keys, void*));  // Next
CLIENT(38915e70, const char*, __fastcall, (void* keys, void*));
CLIENT_DATA(38cd2f3c, unsigned char*);  // Files
CLIENT(38a5dfc6, int, __cdecl, (const char* a, const char* b));  // Compares ignoring the case

CLIENT(38919210, void*, __cdecl, (const char* dll));  // Maker of interfaces of a DLL
CLIENT(38063690, void*, __cdecl, (void));             // Local player
CLIENT(389a00e0, void*, __cdecl, (void));             // Texts in the language of the game
CLIENT(385cc6a0, void*, __cdecl, (void));             // HeroesGFxUpdateManager
CLIENT(385f7ef0, void*, __cdecl, (void));             // Windows
CLIENT(3851e5f0, void*, __cdecl, (void));             // HeroesGameStateService
CLIENT(388895d0, void, __fastcall, (void* player, void*));  // Skills, expressions and actions of the class
CLIENT(38889ac0, void, __fastcall, (void* player, void*));  // Speed of the attacks
CLIENT(3885acd0, void, __fastcall, (void* skills, void*, void* ranks, bool only));
CLIENT(387ea050, void, __fastcall, (void* actions, void*, const char* name, void*));
CLIENT(3891cd70, void*, __fastcall, (void* string, void*, const char* text));
CLIENT(3891ca30, const char*, __fastcall, (const void* string, void*));
CLIENT(3800a180, void, __fastcall, (void* string, void*));
CLIENT(38232df0, const void*, __fastcall, (const void* item, void*));  // Its name
CLIENT_DATA(38cd2f80, void*);  // What the client knows of the character

ORIGINAL(386f1b70, int, __fastcall, (void* player, void*));
ORIGINAL(386f3d60, void, __fastcall, (void* player, void*));

namespace {
constexpr unsigned CLASS = 0x18ec, ACTIONS = 0x437c, SKILLS = 0x4380, SKILLS_OF = 8, KEYS_BYTES = 0x28;
constexpr int CLASSES = 10, MOST_SKILLS = 128, QUICK_SLOTS = 65, FIRST_QUICK_SLOT = 100;
constexpr int IN_TOWN = 14, OUTDOORS = 8, REPLAYING = 13, LEAVING = 20;  // Questions to the state of the game (NA 18, 12, 17, 28)
const char NOTHING[] = "";

template <typename Result, typename... Arguments>
Result ask(void* object, int slot, Arguments... arguments) {
    return client::method<Result(__fastcall*)(void*, void*, Arguments...)>(object, slot)(object, nullptr, arguments...);
}

struct Tree {
    static void* find(void* keys, const char* name) { return client_38916d40(keys, nullptr, name, 0); }
    static const char* text(void* keys, const char* name, const char* other) { return original_38917ff0(keys, nullptr, name, other); }
    static int number(void* keys, const char* name, int other) { return client_38916ef0(keys, nullptr, name, other); }
    static void* first(void* keys) { return client_389160a0(keys, nullptr); }
    static void* next(void* keys) { return client_389160b0(keys, nullptr); }
    static const char* name(void* keys) { return client_38915e70(keys, nullptr); }
    static bool same(const char* a, const char* b) { return a && b && client_38a5dfc6(a, b) == 0; }
};

// The containers of the game, over memory of ours: a negative growth is memory it never frees.
struct String {
    char* text;
    int room, growth, length;
};
struct Links { unsigned short left, right, parent, tag; };
struct Rank { Links links; const char* name; int rank; };
struct Slot { Links links; int slot; String name; };
struct Map {
    void* less;
    void* nodes;
    int room, growth;
    unsigned short root, count, free, last;
};
constexpr unsigned short NONE = 0xffff;

struct Entry { char name[polymorph::TEXT]; int value; };

struct State {
    bool active;
    const void* owner;
    int number, look, level;
    int stats[polymorph::STATS];
    char player[polymorph::TEXT], guild[128];
    Entry skills[MOST_SKILLS];
    int skill_count;
    Entry slots[QUICK_SLOTS];  // How many of an item, or nothing for a skill
} state;

bool in_quick_slots, naming, in_page_menu, taking_off;

void* game() {
    static void* known;
    if (!known)
        if (void* create = client_38919210("engine.dll")) known = reinterpret_cast<void*(__cdecl*)(const char*, int*)>(create)("GameStateManager001", nullptr);
    return known;
}
bool game_is(int question) { return game() && ask<bool>(game(), question); }

// NA 1801f49a0.
bool transformed() { return state.active && !game_is(LEAVING) && !game_is(REPLAYING); }
bool local_is() { return state.active && polymorph::is(client_38063690()); }

int class_of(const char* name) {
    static const char* const NAMES[CLASSES] = {"lethita", "fiona", "evy", "kalok", "kay", "vella", "hurk", "lynn", "arisha", "hagie"};
    for (int i = 0; i < CLASSES; ++i)
        if (Tree::same(NAMES[i], name)) return i;
    return 0;
}

void translate(char* to, int size, const char* name) {
    constexpr int FIND = 3, NARROW = 5;
    *to = 0;
    void* texts = client_389a00e0();
    const wchar_t* found = texts && *name ? ask<const wchar_t*>(texts, FIND, name) : nullptr;
    if (found) ask<int>(texts, NARROW, found, to, size);
}

const Entry* skill(const char* name) {
    for (int i = 0; i < state.skill_count; ++i)
        if (Tree::same(state.skills[i].name, name)) return &state.skills[i];
    return nullptr;
}

void take(const polymorph::Sheet& sheet) {
    state.look = class_of(sheet.look), state.level = sheet.level;
    for (int i = 0; i < polymorph::STATS; ++i) state.stats[i] = sheet.stats[i];
    translate(state.player, sizeof state.player, sheet.player);
    translate(state.guild, sizeof state.guild, sheet.guild);
    state.skill_count = 0;
    for (void* one = sheet.skills ? Tree::first(sheet.skills) : nullptr; one && state.skill_count < MOST_SKILLS; one = Tree::next(one)) {
        Entry& to = state.skills[state.skill_count++];
        polymorph::put(to.name, sizeof to.name, Tree::name(one)), to.value = Tree::number(one, nullptr, 0);
    }
    for (Entry& slot : state.slots) slot.name[0] = 0, slot.value = 0;
    for (void* one = sheet.quick_slots ? Tree::first(sheet.quick_slots) : nullptr; one; one = Tree::next(one)) {
        const char* name = Tree::name(one);
        int slot = Tree::number(one, nullptr, -1), count = 0;
        if (!polymorph::starts(name, "skill_") && !polymorph::slot_and_count(Tree::text(one, nullptr, ""), &slot, &count)) continue;
        if (slot < 0 || slot >= QUICK_SLOTS) continue;
        polymorph::put(state.slots[slot].name, polymorph::TEXT, name), state.slots[slot].value = count;
    }
}

// Each node to the right of the one before: a tree in order, which the game only walks through.
Links chain(int i, int count) {
    return {NONE, i + 1 < count ? static_cast<unsigned short>(i + 1) : NONE, i ? static_cast<unsigned short>(i - 1) : NONE, 1};
}

void set_skills(void* player) {
    void* skills = field<void*>(player, SKILLS);
    if (!skills) return;
    static Rank ranks[MOST_SKILLS];
    const int count = state.skill_count;
    for (int i = 0; i < count; ++i) ranks[i] = {chain(i, count), state.skills[i].name, state.skills[i].value};
    Map map = {nullptr, ranks, MOST_SKILLS, -1, count ? static_cast<unsigned short>(0) : NONE, static_cast<unsigned short>(count), NONE, NONE};
    map.room = count;  // The game walks while the index is below this one
    client_3885acd0(static_cast<unsigned char*>(skills) + SKILLS_OF, nullptr, &map, true);
}

const Map* quick_slots() {
    static Slot nodes[QUICK_SLOTS];
    static Map map;
    for (int i = 0; i < QUICK_SLOTS; ++i) {
        char* name = state.slots[i].name;
        int length = 1;
        while (name[length - 1]) ++length;
        nodes[i] = {chain(i, QUICK_SLOTS), FIRST_QUICK_SLOT + i, {name, length, -1, length}};
    }
    map = {nullptr, nodes, QUICK_SLOTS, -1, 0, QUICK_SLOTS, NONE, NONE};
    return &map;
}

// The class of the player is another one from now on.
void changed(void* player) {
    constexpr int CHARACTER_WINDOW = 1;
    client_388895d0(player, nullptr);
    client_38889ac0(player, nullptr);
    if (polymorph::is(player)) set_skills(player);
    else original_386f3d60(player, nullptr);
    if (void* actions = field<void*>(player, ACTIONS); actions && game_is(IN_TOWN)) client_387ea050(actions, nullptr, "TownIdle", nullptr);
    if (void* windows = client_385cc6a0()) ask<void>(windows, CHARACTER_WINDOW);
}

bool apply(void* player, int number) {
    void* memory = client_38916210(KEYS_BYTES);
    if (!memory) return false;
    void* root = client_38916310(memory, nullptr, "csfInfo");
    void* files = data_38cd2f3c ? data_38cd2f3c + 4 : nullptr;
    static polymorph::Sheet sheet;
    const bool known = client_38916390(root, nullptr, files, polymorph::FILE, nullptr, 1) && polymorph::read<Tree>(&sheet, root, polymorph::name_of<Tree>(root, number));
    if (known) take(sheet);
    client_38917930(root, nullptr);
    state.active = known, state.owner = player, state.number = number;
    if (known) changed(player);
    return known;
}

template <typename Value>
struct Instead {  // Another value while this lives
    Value& place;
    Value before;
    Instead(Value& where, Value value) : place(where), before(where) { where = value; }
    ~Instead() { place = before; }
};
template <typename Work>
void as_the_sheet(void* player, Work work) {
    const Instead<int> look(field<int>(player, CLASS), polymorph::is(player) ? state.look : field<int>(player, CLASS));
    work();
}

// Parts of what the client knows of its character.
void* known_of_character(int part) {
    void* all = data_38cd2f80 ? field<void*>(data_38cd2f80, 0x18) : nullptr;
    void* character = all ? ask<void*>(all, 1) : nullptr;
    void* one = character ? field<void*>(character, part) : nullptr;
    return one ? ask<void*>(one, 1) : nullptr;
}
constexpr int HIS_NUMBERS = 0x30, HIS_TITLES = 0x38;
constexpr unsigned LEVEL = 0x30, TITLE = 0x48;
}  // namespace

namespace polymorph {

bool is(const void* player) { return player && transformed() && client_38063690() == player; }

void forget(const void* player) {
    if (player == state.owner) state.owner = nullptr;
}

void follow(void* player) {
    if (!player || client_38063690() != player) return;
    const rope::Movement* sent = rope::movement(player);
    const int number = sent ? sent->sheet : 0;
    if (number) {
        if (number != state.number || player != state.owner) apply(player, number);
    } else if (state.number) {
        const bool was = state.active;
        state.active = false, state.number = 0, state.owner = nullptr;
        if (was) changed(player);
    }
}

}  // namespace polymorph

using polymorph::is;

// The look, the class and the sheet come together: the sheet goes last (NA 180ae25e0).
ORIGINAL(387033b0, void, __fastcall, (void* player, void*, int));
REPLACE(387033b0, void, __fastcall, (void* player, void*, int how)) {
    original_387033b0(player, nullptr, how);
    polymorph::follow(player);
}

// Class, numbers and skills the rest of the client asks for (NA 180adb030, 180acf030).
REPLACE(386f1b70, int, __fastcall, (void* player, void*)) { return is(player) ? state.look : original_386f1b70(player, nullptr); }
ORIGINAL(386f3e60, int, __fastcall, (void* player, void*, int stat));
REPLACE(386f3e60, int, __fastcall, (void* player, void*, int stat)) {
    if (stat < 0 || stat >= polymorph::STATS || !is(player)) return original_386f3e60(player, nullptr, stat);
    return state.stats[stat] > 0 ? state.stats[stat] : 0;
}
REPLACE(386f3d60, void, __fastcall, (void* player, void*)) {
    if (is(player)) set_skills(player);
    else original_386f3d60(player, nullptr);
}

// These look at the class by themselves.
ORIGINAL(386f23b0, void, __fastcall, (void* player, void*));
REPLACE(386f23b0, void, __fastcall, (void* player, void*)) {
    as_the_sheet(player, [&] { original_386f23b0(player, nullptr); });
}
ORIGINAL(386f3bf0, void, __fastcall, (void* player, void*));
REPLACE(386f3bf0, void, __fastcall, (void* player, void*)) {
    as_the_sheet(player, [&] { original_386f3bf0(player, nullptr); });
}
ORIGINAL(386f45d0, void, __fastcall, (void* player, void*));
REPLACE(386f45d0, void, __fastcall, (void* player, void*)) {
    as_the_sheet(player, [&] { original_386f45d0(player, nullptr); });
}
ORIGINAL(386f8600, bool, __cdecl, (void* player));
REPLACE(386f8600, bool, __cdecl, (void* player)) {
    bool answer = false;
    as_the_sheet(player, [&] { answer = original_386f8600(player); });
    return answer;
}
ORIGINAL(3888cdb0, void*, __fastcall, (void* player, void*));
REPLACE(3888cdb0, void*, __fastcall, (void* player, void*)) {
    void* answer = nullptr;
    as_the_sheet(player, [&] { answer = original_3888cdb0(player, nullptr); });
    return answer;
}

// Quick slots on the screen: in the town, the ones of the sheet and how many it lends (NA 18116df80, 1801f4730); in a battle
// the server sends them, and only the rank of a skill is of the sheet (NA 181170c10).
ORIGINAL(385d9860, void, __fastcall, (void* windows, void*));
REPLACE(385d9860, void, __fastcall, (void* windows, void*)) {
    const Instead<bool> on(in_quick_slots, local_is());
    original_385d9860(windows, nullptr);
}
ORIGINAL(385da330, void, __fastcall, (void* windows, void*, void* player));
REPLACE(385da330, void, __fastcall, (void* windows, void*, void* player)) {
    const Instead<bool> on(in_quick_slots, is(player));
    original_385da330(windows, nullptr, player);
}
ORIGINAL(3835e330, int, __fastcall, (void* skills, void*, const void* name));
REPLACE(3835e330, int, __fastcall, (void* skills, void*, const void* name)) {
    if (!in_quick_slots) return original_3835e330(skills, nullptr, name);
    const Entry* known = skill(client_3891ca30(name, nullptr));
    return known ? known->value : 0;
}
REPLACE(38232d60, const void*, __fastcall, (unsigned char* possession, void*)) {
    constexpr unsigned OWN = 0x4c;
    if (in_quick_slots) return quick_slots();
    return possession + OWN;
}
ORIGINAL(3823d620, int, __fastcall, (void* possession, void*, const void* name));
REPLACE(3823d620, int, __fastcall, (void* possession, void*, const void* name)) {
    if (!in_quick_slots) return original_3823d620(possession, nullptr, name);
    const char* wanted = client_3891ca30(name, nullptr);
    for (const Entry& slot : state.slots)
        if (*slot.name && Tree::same(slot.name, wanted)) return slot.value;
    return 0;
}

// Window of the character (NA 181138f50): class, name, level and guild of the sheet, and nothing of who is under it.
ORIGINAL(385ea3b0, void, __cdecl, (const char* call, const int* look, const char* const* name, const int* level, const int* a, const char* title, const char* guild,
    const char* vocation, const void* b, const void* c, const void* d, const void* e, const void* f, const void* g, const void* h, const void* i, const int* j, void* answer));
REPLACE(385ea3b0, void, __cdecl, (const char* call, const int* look, const char* const* name, const int* level, const int* a, const char* title, const char* guild,
    const char* vocation, const void* b, const void* c, const void* d, const void* e, const void* f, const void* g, const void* h, const void* i, const int* j, void* answer)) {
    if (!local_is()) return original_385ea3b0(call, look, name, level, a, title, guild, vocation, b, c, d, e, f, g, h, i, j, answer);
    static const int zero[4] = {};
    const char* shown = state.player;
    original_385ea3b0(call, &state.look, &shown, &state.level, zero, NOTHING, state.guild, NOTHING, zero, zero, zero, zero, zero, zero, zero, zero, zero, answer);
}

// Names over the heads and of who sails (NA 180dd75d0, 180ddbb20).
ORIGINAL(380635b0, const char*, __fastcall, (const void* player, void*));
REPLACE(380635b0, const char*, __fastcall, (const void* player, void*)) { return naming && is(player) ? state.player : original_380635b0(player, nullptr); }
ORIGINAL(386f4330, const char*, __fastcall, (const void* player, void*));
REPLACE(386f4330, const char*, __fastcall, (const void* player, void*)) { return naming && is(player) ? state.guild : original_386f4330(player, nullptr); }
ORIGINAL(386f4340, const char*, __fastcall, (const void* player, void*));
REPLACE(386f4340, const char*, __fastcall, (const void* player, void*)) { return naming && is(player) ? NOTHING : original_386f4340(player, nullptr); }
ORIGINAL(3800fc90, int, __fastcall, (const void* player, void*));
REPLACE(3800fc90, int, __fastcall, (const void* player, void*)) { return naming && is(player) ? state.level : original_3800fc90(player, nullptr); }

template <typename Work>
static void with_the_names(Work work) {
    const Instead<bool> on(naming, local_is());
    void* numbers = naming ? known_of_character(HIS_NUMBERS) : nullptr;
    if (!numbers) return work();
    const Instead<int> level(field<int>(numbers, LEVEL), state.level);
    work();
}
ORIGINAL(386087b0, void, __fastcall, (void* names, void*));
REPLACE(386087b0, void, __fastcall, (void* names, void*)) {
    with_the_names([&] { original_386087b0(names, nullptr); });
}
ORIGINAL(38609290, void, __fastcall, (void* names, void*));
REPLACE(38609290, void, __fastcall, (void* names, void*)) {
    with_the_names([&] { original_38609290(names, nullptr); });
}
ORIGINAL(3860abd0, void, __fastcall, (void* names, void*, void* player));
REPLACE(3860abd0, void, __fastcall, (void* names, void*, void* player)) {
    with_the_names([&] {
        void* titles = naming && is(player) ? known_of_character(HIS_TITLES) : nullptr;
        if (!titles) return original_3860abd0(names, nullptr, player);
        static struct { int number; String name; } none = {0, {const_cast<char*>(NOTHING), 1, -1, 1}};
        const Instead<void*> title(field<void*>(titles, TITLE), &none);
        original_3860abd0(names, nullptr, player);
    });
}

// In the menu of a page of the town, only the way out (NA 1813ff370). A button of a feature that does not exist is not shown.
ORIGINAL(383d98a0, void, __fastcall, (void* menu, void*, const char* page));
REPLACE(383d98a0, void, __fastcall, (void* menu, void*, const char* page)) {
    const Instead<bool> on(in_page_menu, local_is());
    original_383d98a0(menu, nullptr, page);
}
REPLACE(38917ff0, const char*, __fastcall, (void* keys, void*, const char* name, const char* other)) {
    if (in_page_menu && name && Tree::same(name, "featureMatrixCondition") && !polymorph::starts(Tree::name(keys), "Exit")) return "NotDuringPolymorph";
    return original_38917ff0(keys, nullptr, name, other);
}

// Use of the item that transforms (NA 180f78810, 1814db7c0): out in the town, talking to nobody; once more takes the form off.
static bool transforms(const void* item) { return item && polymorph::starts(client_3891ca30(client_38232df0(item, nullptr), nullptr), "polymorph_"); }

ORIGINAL(3834df40, void, __fastcall, (void* possession, void*, void* item));
REPLACE(3834df40, void, __fastcall, (void* possession, void*, void* item)) {
    constexpr int IS_OPEN = 9, MESSAGE = 15;
    if (transforms(item)) {
        void* windows = client_385f7ef0();
        const char* refused = !game_is(IN_TOWN) ? "GameUI_Heroes_UseItemDialog_CannotUse_In_Ship"
            : !game_is(OUTDOORS)                ? "GameUI_Heroes_Must_Use_Polymorph_Item_Outdoor"
            : ask<bool>(windows, IS_OPEN, "NPCTalkDialog") ? "GameUI_Heroes_Cannot_Use_Polymorph_Item_NpcTalk" : nullptr;
        if (refused) return ask<void>(windows, MESSAGE, "GameUI_Heroes_Msg_Box_Title_Notify", refused, 1, 0, 1);
    }
    original_3834df40(possession, nullptr, item);
}
ORIGINAL(38317060, void, __cdecl, (void* item, void* food, void* player));
REPLACE(38317060, void, __cdecl, (void* item, void* food, void* player)) {
    const Instead<bool> on(taking_off, transforms(item));
    original_38317060(item, food, player);
}
ORIGINAL(38208260, void, __cdecl, (char* to, int size, const void* text, const void* a, const void* b, const void* c, const void* d, const void* e, int f, int g));
REPLACE(38208260, void, __cdecl, (char* to, int size, const void* text, const void* a, const void* b, const void* c, const void* d, const void* e, int f, int g)) {
    if (!taking_off) return original_38208260(to, size, text, a, b, c, d, e, f, g);
    String own;
    client_3891cd70(&own, nullptr, "GameUI_Heroes_Inventory_Dialog_Use_Item_StatusToggle");
    original_38208260(to, size, &own, a, b, c, d, e, f, g);
    client_3800a180(&own, nullptr);
}
