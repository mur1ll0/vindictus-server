// Ein Lacher in the patched client: its messages, the list of the battles of the day, the medals and the titles, the rankings, cc_quest_ui and the menu of the ways out of
// the town. Part of classes.cpp.
#pragma once

namespace lacher {
// --- The windows: what is asked of them, in one line each ---
static std::vector<std::string> told;
static std::vector<std::string> open_panels;
static bool in_order, loading;  // The film of the panel to make a ship is already loaded or still loading
static void* create_panel;
static void (*on_show)(const char*);
static void (*on_hide)(const char*);
static std::string shown_value(const unsigned char* value) {
    const int type = *reinterpret_cast<const int*>(value);
    if (type == 2) return value[8] ? "yes" : "no";
    if (type == 3) return std::to_string(int(*reinterpret_cast<const double*>(value + 8)));
    const char* text = *reinterpret_cast<const char* const*>(value + 0x10);
    const int* sizes = reinterpret_cast<const int*>(value + 0x14);
    return type == 4 && sizes[0] == int(std::strlen(text)) + 1 && sizes[1] == -1 && sizes[2] == sizes[0] ? "'" + std::string(text) + "'" : "?";
}
static void __fastcall call_window(void*, void*, const char* function, const unsigned char* values, int count, void* answer) {
    std::string text = function;
    for (int i = 0; i < count; ++i) text += " " + shown_value(values + i * 0x20);
    told.push_back(text + (answer ? "?" : ""));
}
static bool __fastcall is_shown(void*, void*, const char* name) {
    for (auto& panel : open_panels) if (panel == name) return true;
    return false;
}
static void __fastcall show_window(void*, void*, const char* name, bool shown) {
    const bool was = is_shown(nullptr, nullptr, name);
    if (shown == was) return;  // As the BaseUI does
    told.push_back(std::string(name) + (shown ? " on" : " off"));
    if (shown) open_panels.push_back(name);
    else for (size_t i = 0; i < open_panels.size(); ++i) if (open_panels[i] == name) { open_panels.erase(open_panels.begin() + i); break; }
    if (on_show && shown) on_show(name);
    if (on_hide && !shown) on_hide(name);
}
static void __fastcall say(void*, void*, const char* title, const char* text, int buttons, void* answer, int last) {
    told.push_back(std::string("message ") + title + " " + text + " " + std::to_string(buttons) + (answer ? "?" : "") + " " + std::to_string(last));
}
static void* window_methods[16];
static void** window_table = window_methods;
static void* __cdecl windows() { return &window_table; }

// --- The language: the names it knows get a translation ---
static const wchar_t* __fastcall find_text(void*, void*, const char* name) {
    if (!std::strcmp(name, "#quest_name_a")) return L"The First";
    if (!std::strcmp(name, "#GameUI_Vella")) return L"Vella!";
    if (!std::strcmp(name, "#GameUI_Hagie")) return L"Hagie!";
    if (!std::strcmp(name, "#GameUI_Heroes_Weapon_2nd_Vella")) return L"Chain Blades";
    if (!std::strcmp(name, "#GameUI_Heroes_AchievementDialog_FontColor_None")) return L"<none>";
    if (!std::strcmp(name, "#GameUI_Heroes_AchievementDialog_FontColor_InProgress")) return L"<some>";
    if (!std::strcmp(name, "#GameUI_Heroes_AchievementDialog_FontColor_Complete")) return L"<all>";
    if (!std::strcmp(name, "#GameUI_Heroes_AchievementDialog_FontClose")) return L"</>";
    if (!std::strcmp(name, "GameUI_Heroes_CharacterInfo_ATK")) return L"Attack";
    if (!std::strcmp(name, "#HEROES_TITLE_PREVIEW_title_eq_gold_raid")) return L"Raids";
    return nullptr;
}
static int __fastcall to_ansi(void*, void*, const wchar_t* wide, char* out, int size) { return WideCharToMultiByte(CP_ACP, 0, wide, -1, out, size, nullptr, nullptr); }
static void* language_methods[8];
static void** language_table = language_methods;
static void* __cdecl language() { return &language_table; }

// --- The character ---
struct Utl { const char* text; int room, growth, used; };
static Utl utl(const char* text) { const int size = int(std::strlen(text)) + 1; return {text, size, -1, size}; }
struct Record { int head[3], played, limit; Utl id; };
static_assert(offsetof(Record, played) == 0xc && offsetof(Record, limit) == 0x10 && offsetof(Record, id) == 0x14);
static std::vector<Record*> records;
struct List { Record** items; int more[2]; int count; };
static List list;
static void* holder_methods[2];
static void** list_holder = holder_methods;
struct State { int head[2]; void* list; } static state = {{}, &list_holder};
static void* __fastcall held_list(void*, void*) { return list = {records.data(), {}, int(records.size())}, &list; }
static void* state_methods[2];
static void** state_holder = state_methods;
static void* __fastcall held_state(void*, void*) { return &state; }
static unsigned char said_of_character[0x40];
// The constructor of the facade of the character leaves its listeners in the things the server says.
static void __fastcall listen(void*, void*, void*) {}
static void* listened_methods[2] = {nullptr, reinterpret_cast<void*>(listen)};
static void** listened = listened_methods;
static void* parts[0x40];
static void* __fastcall the_parts(void*, void*) { return parts; }
static void* parts_methods[2] = {nullptr, reinterpret_cast<void*>(the_parts)};
static void** parts_holder = parts_methods;

static int level = 50, tickets;
static std::string item_asked;
static void* character_methods[69];
static void** character_table = character_methods;
static int __fastcall character_level(void*, void*) { return level; }
static int inventory;
static void* __fastcall the_inventory(void*, void*) { return &inventory; }
static void* __fastcall the_character(void*, void*) { return &character_table; }
static void* facade_methods[18];
static void** facade_table = facade_methods;
static void* __cdecl facade() { return &facade_table; }
static int __fastcall count_items(void* items, void*, const Utl* name) { return item_asked = items == &inventory ? name->text : "?", tickets; }
static unsigned char player[0x4c00];
static bool there_is_player = true;
static void* __cdecl local() { return there_is_player ? player : nullptr; }
static int __fastcall class_of(void* who, void*) { return who == player ? 5 : -1; }
static const char* class_name = "Vella";
static const char* __cdecl name_of_class(int id) { return id == 5 ? class_name : id == 9 ? "Hagie" : ""; }

// --- The quests of the content ---
struct Content { std::string id; unsigned char bytes[0x200]; unsigned char rows[2][0x74]; Utl name; };
static std::vector<Content*> contents;
static void* __fastcall find_quest(void*, void*, const char* id) {
    for (auto* content : contents) if (content->id == id) return content->bytes;
    return nullptr;
}
// The maps of the client, as its own functions walk them: {left, right, parent, colour}, then what is kept.
struct Links { unsigned short left, right, parent, colour; };
template <class Node> struct Map { int compare; Node* nodes; int more[2]; unsigned short root, count; };
template <class Node> static void grow(Map<Node>& map, std::vector<Node>& nodes) {  // The root is the second one: the first is at its left
    const unsigned short none = 0xffff, count = static_cast<unsigned short>(nodes.size());
    for (unsigned short i = 0; i < count; ++i) nodes[i].links = {none, static_cast<unsigned short>(i + 1 < count ? i + 1 : none), static_cast<unsigned short>(i ? i - 1 : none), 1};
    map.nodes = nodes.data(), map.count = count, map.root = count ? 0 : none;
    if (count > 1) map.root = 1, nodes[1].links.left = 0, nodes[1].links.parent = none, nodes[0].links.right = none, nodes[0].links.parent = 1;
}
struct StatNode { Links links; int key; int id, title; Utl name; int amount; };
static_assert(sizeof(StatNode) == 0x28 && offsetof(StatNode, id) == 0xc && offsetof(StatNode, name) == 0x14 && offsetof(StatNode, amount) == 0x24);
struct Title { int id; Utl name, goal; int category, level; char share; Map<StatNode> goals; int unused[2]; Map<StatNode> stats; std::vector<StatNode> nodes; };
static_assert(offsetof(Title, name) == 4 && offsetof(Title, goal) == 0x14 && offsetof(Title, share) == 0x2c && offsetof(Title, goals) == 0x30 && offsetof(Title, stats) == 0x4c);
static std::vector<Title*> titles;
static Title* __fastcall find_title(void*, void*, int id) {
    for (auto* title : titles) if (title->id == id) return title;
    return nullptr;
}
static void add_title(int id, const char* name, const char* goal, std::vector<std::pair<const char*, int>> stats) {
    auto* made = new Title{};
    made->id = id, made->name = utl(name), made->goal = utl(goal);
    for (auto& stat : stats) made->nodes.push_back({{}, 0, 0, id, utl(stat.first), stat.second});
    grow(made->stats, made->nodes), titles.push_back(made);
}
struct Had { int title, state; };
struct HadNode { Links links; int key; Had* had; };
static_assert(sizeof(HadNode) == 0x10);
static std::vector<HadNode> had;
static Map<HadNode> had_map;
static bool no_titles;
static void* __fastcall titles_of_character(void*, void*) { return no_titles ? nullptr : (grow(had_map, had), &had_map); }
static void* had_methods[2] = {nullptr, reinterpret_cast<void*>(titles_of_character)};
static void** had_holder = had_methods;

static void* content_methods[48];
static void** content_table = content_methods;
static void add_content(const char* id, const char* name, int set, int first_level) {
    auto* made = new Content{};
    made->id = id;
    *reinterpret_cast<Utl*>(made->bytes + 0x10) = utl(name);
    *reinterpret_cast<int*>(made->bytes + 0xa4) = set, *reinterpret_cast<void**>(made->bytes + 0x134) = made->rows, *reinterpret_cast<int*>(made->bytes + 0x140) = 2;
    *reinterpret_cast<int*>(made->rows[0] + 0x30) = first_level, *reinterpret_cast<int*>(made->rows[1] + 0x30) = first_level + 40;
    contents.push_back(made);
}
static void add_record(const char* id, int played, int limit) { records.push_back(new Record{{}, played, limit, utl(id)}); }

// --- The dock, the state of the game and what else is asked ---
static int quest_set;
static int __fastcall get_set(void*, void*) { return quest_set; }
static void __fastcall choose_set(void*, void*, int set) { quest_set = set, told.push_back("set " + std::to_string(set)); }
static void __fastcall open_ships(void*, void*) { told.push_back("ships"); }
static void* dock_methods[17];
static void** dock_table = dock_methods;
static void* __cdecl dock() { return &dock_table; }
static int game_state = 0x11;
static bool over;
static int __fastcall get_state(void*, void*) { return game_state; }
static bool __fastcall in_town(void*, void*) { return game_state == 0xe || game_state == 0x11 || game_state == 0x23; }
static bool __fastcall is_over(void*, void*) { return over; }
static bool __fastcall in_game(void*, void*) { return in_town(nullptr, nullptr) || game_state == 0x13; }
static void* game_methods[15];
static void** game_table = game_methods;
static void* __cdecl game() { return &game_table; }
static void __cdecl open_map(int map) { told.push_back("map " + std::to_string(map) + " " + std::to_string(*reinterpret_cast<int*>(image + 0xc9bb58))); }
static void __cdecl old_quest_ui() { told.push_back("old quest ui"); }
static bool blocked;
static bool __cdecl is_blocked() { return blocked; }
static void __fastcall quest_detail(void*, void*, const char* quest, int difficulty) { told.push_back(std::string("detail ") + quest + " " + std::to_string(difficulty)); }
static void __fastcall chat(void*, void*, int kind, const char* who, const char* text, int a, int b, int c, int d) {
    told.push_back("chat " + std::to_string(kind) + who + " " + text + " " + std::to_string(a + b + c + d));
}
static void* update_methods[50];
static void** update_table = update_methods;
static void* __cdecl updates() { return &update_table; }
static struct Variable { unsigned char base[0x18]; void* parent; unsigned char rest[0x10]; int value; } cutscene, hud;
static_assert(offsetof(Variable, value) == 0x2c);
static void* __fastcall find_variable(void*, void*, const char* name) { return std::strcmp(name, "cutscene_begined") ? nullptr : &cutscene; }
static void* variable_methods[9];
static void** variable_table = variable_methods;

// --- The messages ---
struct Taken { void* where; unsigned char guid[16]; void* handler; };
static std::vector<Taken> taken;
static void __fastcall take(void* where, void*, const void* guid, void* handler) {
    Taken one = {where, {}, handler};
    std::memcpy(one.guid, guid, 16), taken.push_back(one);
}
static int handlers_map;
static void* handlers = &handlers_map;
static void* __fastcall the_handlers(void*, void*) { return &handlers; }
static void* network_methods[20];
static void** network_table = network_methods;
static void deliver(void* handler, std::vector<unsigned char> body, int category = 0) {
    std::vector<unsigned char> bytes(8, 0xcc);
    bytes.push_back(static_cast<unsigned char>(category));
    if (body.size() < 0x80) bytes.push_back(static_cast<unsigned char>(body.size()));
    else if (body.size() < 0x800) bytes.push_back(static_cast<unsigned char>(0xc0 | body.size() >> 6)), bytes.push_back(static_cast<unsigned char>(0x80 | (body.size() & 0x3f)));
    else bytes.push_back(static_cast<unsigned char>(0xe0 | body.size() >> 12)), bytes.push_back(static_cast<unsigned char>(0x80 | (body.size() >> 6 & 0x3f))), bytes.push_back(static_cast<unsigned char>(0x80 | (body.size() & 0x3f)));
    bytes.insert(bytes.end(), body.begin(), body.end());
    // At the end of a page the program cannot read past: a reader that goes too far stops the test.
    static auto* pages = static_cast<unsigned char*>(VirtualAlloc(nullptr, 0x11000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    DWORD old;
    VirtualProtect(pages + 0x10000, 0x1000, PAGE_NOACCESS, &old);
    unsigned char* at = pages + 0x10000 - bytes.size();
    std::memcpy(at, bytes.data(), bytes.size());
    unsigned char* vector[2] = {at, pages + 0x10000};
    unsigned char** packet = vector;
    reinterpret_cast<void(__cdecl*)(void*, void*)>(handler)(&packet, nullptr);
}

// --- The reward ---
static std::string text_of(const Utl& text) { return text.text ? text.text : ""; }
static bool __fastcall npc_gave(unsigned char* self, void*, Utl unused, Utl item, Utl count) {
    // As the 1.69 does, the texts would be freed here if their growth were not negative
    told.push_back("npc gave " + text_of(unused) + "|" + text_of(item) + "|" + text_of(count) + (self[0x4c] && unused.growth < 0 && item.growth < 0 && count.growth < 0 ? "" : "?"));
    return true;
}
static void* __cdecl number_text(int number) {  // Kept in turns, as there
    static std::string kept[8];
    static Utl texts[8];
    static int next;
    next = (next + 1) % 8, kept[next] = std::to_string(number), texts[next] = utl(kept[next].c_str());
    return &texts[next];
}
static int items_made;
static void* __fastcall make_item(void* self, void*, const Utl* name) { ++items_made, std::memset(self, 0, 0x6c), *static_cast<Utl*>(self) = *name; return self; }
static void __fastcall end_item(void*, void*) { --items_made; }
static void* __fastcall find_item(void*, void*, const Utl* name) { return text_of(*name) == "not_there" ? nullptr : &items_made; }
static void __cdecl text_with(char* out, int size, const Utl* name, const int* values, int tags, int links) {
    std::string text = text_of(*name) + (size == 0x100 && (tags & 0xff) == 1 && !(links & 0xff) ? "" : "?");
    const auto* each = reinterpret_cast<const Utl*>(values[0]);
    for (int i = 0; i < values[3]; ++i) text += " " + text_of(each[i]);
    strcpy_s(out, size, text.c_str());
}

using Send = void(__fastcall*)(void*, void*, void*, const char*, const char*);
static void* list_dialog;
static void* menu_dialog;
static void send(void* dialog, const char* panel, const char* command) { method<Send>(dialog, 1)(dialog, nullptr, nullptr, panel, command); }
static void film_shown(const char* name) {
    if (!std::strcmp(name, "CreateShipDialog") && !loading) send(create_panel, name, "OnShow");
}
static void __fastcall create_command(void* self, void*, void* movie, const char* panel, const char* command) {
    told.push_back(std::string(self == create_panel ? "" : "?") + panel + " < " + command + (movie ? "?" : ""));
}
}  // namespace lacher

#include "equal_quest_rank.h"

static int equal_quest(unsigned char* dll) {
    using namespace lacher;
    int wrong = 0;
    auto check = [&](bool right, const char* what) {
        if (right) return;
        ++wrong, std::printf("equal quest: %s\n", what);
        for (auto& line : told) std::printf("    %s\n", line.c_str());
    };
    std::vector<std::pair<unsigned, std::string>> before;
    const auto stand = [&](unsigned address, auto function) {
        before.push_back({address, std::string(reinterpret_cast<char*>(dll) + (address - 0x38000000), 5)});
        answer(address, reinterpret_cast<void*>(function));
    };
    std::vector<std::pair<unsigned, void*>> data_before;
    const auto put = [&](unsigned address, void* value) {
        auto& place = *reinterpret_cast<void**>(dll + (address - 0x38000000));
        data_before.push_back({address, place}), place = value;
    };

    // --- What the client says when it starts ---
    for (void*& part : parts) part = &listened;
    *reinterpret_cast<void**>(said_of_character + 0x18) = &parts_holder;
    put(0x38cd2f80, said_of_character);
    network_methods[19] = reinterpret_cast<void*>(the_handlers);
    stand(0x3895de5d, take);
    entering(dll, check, stand, put);
    auto* character = static_cast<unsigned char*>(std::calloc(1, 0x400));
    void* made = reinterpret_cast<void*(__fastcall*)(void*, void*, void*)>(dll + 0x3aaae0)(character, nullptr, &network_table);
    check(made == character && *reinterpret_cast<void**>(character), "the facade of the character is made");
    void *medals = nullptr, *days = nullptr, *reward = nullptr, *title_list = nullptr;
    const unsigned char MEDALS[] = {0xd3, 0x5c, 0xbc, 0x6b, 0x6e, 0x77, 0x76, 0x37, 0xa1, 0x9d, 0x86, 0xd7, 0x74, 0xdc, 0x0d, 0xfb};
    const unsigned char DAYS[] = {0xe3, 0x7e, 0x8e, 0x07, 0x4f, 0x91, 0x88, 0x3f, 0x8c, 0xd6, 0x8a, 0x81, 0x86, 0xe7, 0x2c, 0xdf};
    const unsigned char REWARD[] = {0x8f, 0xa5, 0xc0, 0x9d, 0xd8, 0x17, 0x85, 0x35, 0xbd, 0x53, 0x4b, 0xbe, 0x0e, 0x2d, 0xb2, 0x9f};
    const unsigned char TITLES[] = {0x8c, 0x4a, 0x84, 0xe3, 0x7b, 0xd7, 0xc6, 0x34, 0xbd, 0x7a, 0x9c, 0xc3, 0x15, 0x3e, 0x66, 0xe4};
    int others = 0;
    for (auto& one : taken) {
        if (!std::memcmp(one.guid, MEDALS, 16) && one.where == &handlers_map) medals = one.handler;
        else if (!std::memcmp(one.guid, DAYS, 16) && one.where == &handlers_map) days = one.handler;
        else if (!std::memcmp(one.guid, REWARD, 16) && one.where == &handlers_map) reward = one.handler;
        else if (!std::memcmp(one.guid, TITLES, 16) && one.where == &handlers_map) title_list = one.handler;
        else ++others;
    }
    check(medals && days && reward && title_list && others > 0, "the four messages are taken with the other ones of the character");
    if (!medals || !days || !reward || !title_list) return wrong;

    auto* commands = static_cast<unsigned char*>(std::calloc(1, 0x400));
    reinterpret_cast<void*(__fastcall*)(void*, void*, int)>(dll + 0x58b630)(commands, nullptr, 1);
    struct Node { unsigned short links[4]; Utl name; void* dialog; };
    const auto dialog_named = [&](const char* name) -> void* {
        auto* map = commands + 4;
        const auto* nodes = *reinterpret_cast<unsigned char**>(map + 4);
        for (int i = 0; i < *reinterpret_cast<unsigned short*>(map + 0x12); ++i) {
            const auto* node = reinterpret_cast<const Node*>(nodes + i * sizeof(Node));
            if (node->name.used && !std::strcmp(node->name.text, name)) return node->dialog;
        }
        return nullptr;
    };
    list_dialog = dialog_named("EqualQuestDialog_List"), menu_dialog = dialog_named("SailingMenuDialog"), create_panel = dialog_named("CreateShipDialog");
    check(list_dialog && menu_dialog && create_panel && dialog_named("QuestList"), "the panels answer to their films");
    void *const medal_dialog = dialog_named("EqualQuestDialog_Achievement"), *const title_dialog = dialog_named("AchievementDialog");
    check(medal_dialog && title_dialog, "the medals and the titles too");
    if (!list_dialog || !menu_dialog || !create_panel || !medal_dialog || !title_dialog) return wrong;
    check(method<bool(__fastcall*)(void*, void*)>(list_dialog, 2)(list_dialog, nullptr) && method<void*(__fastcall*)(void*, void*, int)>(menu_dialog, 0)(menu_dialog, nullptr, 1) == menu_dialog,
          "they are never freed");

    // --- What stands around ---
    window_methods[4] = reinterpret_cast<void*>(lacher::call_window), window_methods[8] = reinterpret_cast<void*>(lacher::show_window);
    window_methods[9] = reinterpret_cast<void*>(lacher::is_shown), window_methods[15] = reinterpret_cast<void*>(say);
    language_methods[3] = reinterpret_cast<void*>(find_text), language_methods[5] = reinterpret_cast<void*>(to_ansi);
    holder_methods[1] = reinterpret_cast<void*>(held_list), state_methods[1] = reinterpret_cast<void*>(held_state);
    character_methods[68] = reinterpret_cast<void*>(character_level);
    facade_methods[6] = reinterpret_cast<void*>(the_inventory), facade_methods[17] = reinterpret_cast<void*>(the_character);
    content_methods[41] = reinterpret_cast<void*>(find_quest);
    dock_methods[9] = reinterpret_cast<void*>(get_set), dock_methods[11] = reinterpret_cast<void*>(choose_set), dock_methods[15] = reinterpret_cast<void*>(open_ships);
    game_methods[2] = reinterpret_cast<void*>(get_state), game_methods[8] = reinterpret_cast<void*>(in_town), game_methods[13] = reinterpret_cast<void*>(is_over);
    game_methods[14] = reinterpret_cast<void*>(in_game);
    update_methods[31] = reinterpret_cast<void*>(quest_detail), update_methods[49] = reinterpret_cast<void*>(chat);
    variable_methods[8] = reinterpret_cast<void*>(find_variable);
    *reinterpret_cast<void**>(said_of_character + 0x30) = &state_holder;
    cutscene.parent = &cutscene, hud.parent = &hud, hud.value = 1;
    *reinterpret_cast<int*>(player + 0x4b68) = 2;
    stand(0x385f7ef0, lacher::windows), stand(0x389a00e0, language), stand(0x38224cd0, facade), stand(0x3823d620, count_items), stand(0x38063690, local);
    stand(0x386f1b70, class_of), stand(0x388e6ac0, name_of_class), stand(0x382742c0, dock), stand(0x3826dfa0, game), stand(0x38274350, lacher::open_map);
    stand(0x38593010, old_quest_ui), stand(0x387761a0, is_blocked), stand(0x385cc6a0, updates);
    put(0x38cd2f7c, &content_table), put(0x38fcb4ec, &variable_table), put(0x38e67e78, &hud);
    put(0x38c9bb58, reinterpret_cast<void*>(-1));
    using Lines = std::vector<std::string>;
    const std::string L = "EqualQuestDialog_List.";
    const auto refilled = [&](Lines rows) {
        Lines all = {L + "ClearEqualQuestList"};
        for (auto& row : rows) all.push_back(L + "AddEqualQuestList " + row);
        return all.push_back(L + "RefreshScrollPane"), all;
    };

    // --- Without the messages: a list without battles, and the quest key as it was ---
    told.clear(), send(list_dialog, "EqualQuestDialog_List", "OnShow");
    check(told == Lines{"EqualQuestDialog_Achievement on", L + "InitShipLaunchState yes", L + "SetDisplayName 'Vella! (Chain Blades)'", L + "ClearEqualQuestList", L + "RefreshScrollPane"}, "nothing to show");
    told.clear(), run(dll, "cc_quest_ui"), check(told == Lines{"old quest ui"}, "the quest key of the 1.69");

    // --- The messages, with the bytes the server writes (tests of src/protocol/equal_quest.rs) ---
    const std::vector<unsigned char> medal_guid = {0x6b, 0xbc, 0x5c, 0xd3, 0x77, 0x6e, 0x37, 0x76, 0xa1, 0x9d, 0x86, 0xd7, 0x74, 0xdc, 0x0d, 0xfb};
    const std::vector<unsigned char> day_guid = {0x07, 0x8e, 0x7e, 0xe3, 0x91, 0x4f, 0x3f, 0x88, 0x8c, 0xd6, 0x8a, 0x81, 0x86, 0xe7, 0x2c, 0xdf};
    const auto body = [](std::vector<unsigned char> guid, std::vector<unsigned char> rest) { return guid.insert(guid.end(), rest.begin(), rest.end()), guid; };
    add_content("quest_mankind_ingkells_equal", "#quest_name_a", 4000, 60), add_content("quest_bear_return_equal", "#untranslated", 4000, 20);
    add_content("quest_toad_thor_equal", "#quest_name_a", 4000, 70), add_content("quest_of_the_dock", "", 2000, 10), add_content("quest_of_the_fish", "", 1000, 90);
    add_record("quest_mankind_ingkells_equal", 9, 10), add_record("quest_bear_return_equal", 10, 10), add_record("quest_of_the_dock", 0, -1);
    add_record("quest_of_the_fish", 0, -1), add_record("quest_unknown_here", 0, -1);
    told.clear();
    deliver(medals, body(medal_guid, {1, 3, 1, 0, 0, 0, 12, 0, 0, 0, 3, 1, 1, 0, 0, 0, 2, 0, 0, 0, 1, 0}));
    deliver(days, body(day_guid, {1, 6, 0, 0, 0, 12, 1, 0, 1, 0, 0, 0, 2, 1, 0, 1, 0, 0, 0, 11, 1, 0, 1, 0, 0, 0, 200, 1, 0, 1, 0, 0, 0, 45, 0}));
    check(told.empty(), "with the panel closed the messages only are kept");
    const Lines both = {"20 'quest_bear_return_equal' '#untranslated' no 1 no no no 3", "60 'quest_mankind_ingkells_equal' 'The First' yes 3 yes yes no 4"};
    const auto ask = [&] { told.clear(), send(list_dialog, "EqualQuestDialog_List", "ResetFilter"); };
    ask(), check(told == refilled(both) && item_asked == "ticket_equalquest", "two battles, in the order of their numbers");
    tickets = 1, ask(), check(told == refilled({"20 'quest_bear_return_equal' '#untranslated' yes 1 no no no 3", both[1]}), "a ticket opens the one already played");
    tickets = 0;
    records[1]->limit = -1, ask(), check(told == refilled({"20 'quest_bear_return_equal' '#untranslated' no 1 no yes no 3", both[1]}), "without a limit there is a reward"), records[1]->limit = 10;
    {
        // Its stars change with the weapon and with the class
        add_content("quest_s3_ep11_agares_equal", "", 4000, 95), add_record("quest_s3_ep11_agares_equal", 0, 10), deliver(days, body(day_guid, {1, 2, 0, 0, 0, 130, 1, 0, 0}));
        auto& weapon = *reinterpret_cast<int*>(player + 0x4b68);
        const auto stars = [&](const char* of, int with) { class_name = of, weapon = with, ask(); return told.size() == 3 ? told[1].back() : '?'; };
        check(stars("Evy", 1) == '5' && stars("Evy", 2) == '4' && stars("Fiona", 1) == '4' && stars("Kay", 2) == '5' && stars("Hagie", 1) == '4', "the stars of each class and weapon");
        const auto name = [&](const char* of, int with) { class_name = of, weapon = with, told.clear(), send(list_dialog, "EqualQuestDialog_List", "OnShow"); return told[1]; };
        check(name("Hagie", 1) == L + "SetDisplayName 'Hagie!'" && name("Vella", 1) == L + "SetDisplayName 'Vella!'", "a class with one weapon, and a weapon without a name");
        weapon = 2, class_name = "Vella", contents.pop_back(), records.pop_back();
        deliver(days, body(day_guid, {1, 3, 0, 0, 0, 12, 1, 0, 1, 0, 0, 0, 2, 1, 0, 1}));
    }
    class_name = "Nobody", ask(), check(told.size() == 4 && told[1].back() == '0', "a class without stars"), class_name = "Vella";
    there_is_player = false, ask(), check(told == refilled({}), "without a player"), there_is_player = true;

    open_panels = {"EqualQuestDialog_List", "EqualQuestDialog_Achievement", "CreateShipDialog"}, told.clear();
    deliver(medals, body(medal_guid, {1, 2, 1, 0, 0, 0, 2, 0, 0, 0, 2, 1}));
    check(told == refilled({"20 'quest_bear_return_equal' '#untranslated' no 2 yes no no 3", "60 'quest_mankind_ingkells_equal' 'The First' yes 0 no yes no 4"}), "an open list shows the medals that come"), told.clear();
    deliver(days, body(day_guid, {1, 3, 0, 0, 0, 12, 1, 0, 0, 0, 0, 0, 2, 1, 1, 1}));
    check(told == refilled({"20 'quest_bear_return_equal' '#untranslated' no 2 yes no no 3", "60 'quest_mankind_ingkells_equal' 'The First' no 0 no yes no 4"}),
          "the medals and the days are the new ones, nothing stays of the ones before");
    const auto kept = told;
    told.clear();
    const std::vector<unsigned char> good = body(day_guid, {1, 2, 0, 0, 0, 12, 1, 0, 1});
    for (size_t size = 0; size < good.size(); ++size) deliver(days, std::vector<unsigned char>(good.begin(), good.begin() + size));
    deliver(days, body(day_guid, {0, 2, 0, 0, 0, 12, 1, 0, 1})), deliver(days, body(day_guid, {1, 0xff, 0, 0, 0, 12, 1, 0, 1})), deliver(days, good, 5);
    deliver(days, body(day_guid, {1, 0xc8, 0x80, 0, 0, 0, 12, 1, 0, 1})), deliver(days, body(day_guid, {1, 0xc3, 0x01}));
    deliver(medals, body(medal_guid, {1, 2, 1, 0, 0, 0, 2, 0, 0, 0}));
    check(told.empty(), "messages that are not whole are thrown away"), open_panels.pop_back(), ask(), check(told == kept, "and change nothing");
    {
        std::vector<unsigned char> rest = {1, 0xc4, 0x80};  // 256: 255 battles, more than one byte says
        for (int i = 255; i > 0; --i) rest.insert(rest.end(), {0, 0, 0, static_cast<unsigned char>(i), 1, 0, 1});
        told.clear(), deliver(days, body(day_guid, rest));
        check(told == refilled({"20 'quest_bear_return_equal' '#untranslated' no 2 yes no no 3", "60 'quest_mankind_ingkells_equal' 'The First' yes 0 no yes no 4"}), "a long list");
    }
    told.clear(), deliver(days, body(day_guid, {1, 1})), check(told == refilled({}), "a day without battles");
    deliver(days, good), open_panels.clear();

    // --- The reward: {type, dictionary item -> how many} ---
    const std::vector<unsigned char> reward_guid = {0x9d, 0xc0, 0xa5, 0x8f, 0x17, 0xd8, 0x35, 0x85, 0xbd, 0x53, 0x4b, 0xbe, 0x0e, 0x2d, 0xb2, 0x9f};
    content_methods[11] = reinterpret_cast<void*>(find_item);
    stand(0x383c7260, npc_gave), stand(0x38356be0, make_item), stand(0x38205df0, end_item), stand(0x38207fc0, text_with), stand(0x385f71f0, number_text);
    const auto given = [&](std::vector<unsigned char> rest) { told.clear(), deliver(reward, body(reward_guid, rest)); };
    given({1, 0, 0, 0, 0, 2, 4, 'a', '_', 'b', 0, 0, 1, 4});
    check(told == Lines{"npc gave |a_b|260"}, "a battle won says the same as an item of an NPC");
    given({1, 0, 0, 3, 0xe7, 4, 4, 'a', '_', 'b', 0, 0, 0, 2, 10, 'n', 'o', 't', '_', 't', 'h', 'e', 'r', 'e', 0, 0, 0, 1, 2, 'c', 0, 0, 0, 7});
    check(told == Lines{"chat 3 GameUI_Heroes_EqualQuest_ItemReward_999 a_b 2 0", "chat 3 GameUI_Heroes_EqualQuest_ItemReward_999 c 7 0"} && !items_made,
          "a medal is a line in the chat for each item the client knows");
    const std::vector<unsigned char> whole = {1, 0, 0, 0, 1, 3, 2, 'a', 0, 0, 0, 1, 2, 'b', 0, 0, 0, 1};
    for (size_t size = 0; size < whole.size(); ++size) given({whole.begin(), whole.begin() + size}), check(told.empty(), "a reward that is not whole says nothing");
    given(whole), check(told.size() == 2, "the whole one does");
    std::vector<unsigned char> rows = {1, 0, 0, 0, 0, 17};
    for (int i = 0; i < 16; ++i) rows.insert(rows.end(), {2, 'a', 0, 0, 0, 1});
    given(rows), check(told.size() == 16, "sixteen items");
    rows[5] = 18, rows.insert(rows.end(), {2, 'a', 0, 0, 0, 1}), given(rows), check(told.empty(), "one more is refused");
    for (int size : {127, 128}) {
        std::vector<unsigned char> name = {1, 0, 0, 0, 0, 2, 0xc2, static_cast<unsigned char>(0x80 + size - 127)};  // 128 and 129: the length plus one
        name.insert(name.end(), size, 'x'), name.insert(name.end(), {0, 0, 0, 1}), given(name);
        check(told == (size == 127 ? Lines{"npc gave |" + std::string(127, 'x') + "|1"} : Lines{}), "the longest name");
    }
    given({0, 0, 0, 0, 0, 2, 2, 'a', 0, 0, 0, 1}), check(told.empty(), "a reward that is not there");

    // --- The titles, with the bytes the server writes: {title, how far, goal, goal of the account, whether that one is enough} ---
    // Bronze, silver and gold of the groups 38, 42, 49 and 50 (equal_quest_data.h)
    constexpr int RAID[] = {420824, 420769, 420714};
    constexpr int MANKIND[] = {420828, 420773, 420718};
    constexpr int SEASON[] = {420835, 420780, 420725};
    constexpr int ALL[] = {420836, 420781, 420726};
    struct Goal { int title, reached, goal, account_goal, account; };
    const std::vector<unsigned char> title_guid = {0xe3, 0x84, 0x4a, 0x8c, 0xd7, 0x7b, 0x34, 0xc6, 0xbd, 0x7a, 0x9c, 0xc3, 0x15, 0x3e, 0x66, 0xe4};
    const auto goals = [&](std::vector<Goal> all) {
        std::vector<unsigned char> rest = {1};
        const size_t count = all.size() + 1;
        if (count < 0x80) rest.push_back(static_cast<unsigned char>(count));
        else rest.push_back(static_cast<unsigned char>(0xc0 | count >> 6)), rest.push_back(static_cast<unsigned char>(0x80 | (count & 0x3f)));
        for (auto& one : all) {
            rest.push_back(1);
            for (int value : {one.title, one.reached, one.goal, one.account_goal}) for (int shift = 24; shift >= 0; shift -= 8) rest.push_back(static_cast<unsigned char>(value >> shift));
            rest.push_back(static_cast<unsigned char>(one.account));
        }
        return body(title_guid, rest);
    };
    check(goals({{420726, 30, 50, 25, 1}}) == body(title_guid, {1, 2, 1, 0, 6, 0x6b, 0x76, 0, 0, 0, 0x1e, 0, 0, 0, 0x32, 0, 0, 0, 0x19, 1}), "the bytes of the server");
    const std::string A = "EqualQuestDialog_Achievement.", T = "AchievementDialog.";
    const auto panel = [&](const char* won, std::vector<std::string> gauges) {  // The gauges not named are empty
        Lines all = {A + "SetMedalAchievement " + won};
        for (int i = 0; i < 10; ++i) {
            std::string line = std::to_string(i) + " 0 0";
            for (auto& gauge : gauges) if (gauge[0] == line[0]) line = gauge;
            all.push_back(A + "SetStatGauge " + line);
        }
        return all;
    };
    const auto with = [](Lines first, const Lines& more) { return first.insert(first.end(), more.begin(), more.end()), first; };
    const Lines opened = {A + "SetAchieveMission_Gold 4", A + "InitTotalRankState no"};
    const auto medal_command = [&](const char* command) { told.clear(), send(medal_dialog, "EqualQuestDialog_Achievement", command); };
    const auto title_command = [&](const char* command) { told.clear(), send(title_dialog, "AchievementDialog", command); };
    parts[0x12] = &had_holder, content_methods[47] = reinterpret_cast<void*>(find_title);
    open_panels.clear();
    medal_command("OnShow"), check(told == with(opened, panel("0 0 0 0 0 0", {})), "without the message the medals are empty");
    title_command("OnShow"), check(told == Lines{T + "clear", T + "arrange"}, "and the list of the titles too");

    add_title(RAID[2], "Raid gold", "Win every raid", {{"ATK", 57}, {"STR", 5}, {"Critical", 1}, {"Unknown", 9}, {"Last", 4}});
    add_title(RAID[1], "Raid silver", "Win raids", {{"ATK", 30}, {"STR", 5}, {"Last", 4}}), add_title(RAID[0], "Raid bronze", "Win a raid", {{"ATK", 10}});
    add_title(MANKIND[1], "Mankind silver", "Win against mankind", {{"HP", 25}, {"ATK", 3}}), add_title(MANKIND[0], "Mankind bronze", "Win one", {{"INT", 7}, {"WILL", 8}});
    add_title(ALL[2], "All gold", "Win them all", {});
    told.clear(), deliver(title_list, goals({{RAID[0], 12, 10, 5, 0}, {RAID[1], 12, 20, 12, 1}, {RAID[2], 12, 39, 20, 0}, {MANKIND[1], 3, 18, 9, 0}, {MANKIND[0], 3, 9, 3, 0},
                                             {ALL[2], 30, 126, 60, 0}, {123, 1, 1, 1, 0}, {SEASON[2], 0, 0, 0, 0}}));
    check(told.empty(), "with the panels closed the titles only are kept");
    // Raids: bronze reached, silver by the goal of the account. The stats are those of the highest title reached, over those of the highest one.
    const Lines medals_now = panel("0 1 1 2 2 2", {"0 5 5", "4 0 25", "5 30 60", "9 0 1"});
    medal_command("OnShow"), check(told == with(opened, medals_now), "the medals and the stats");
    Had one = {MANKIND[0], 2}, other = {MANKIND[1], 1}, third = {RAID[2], 2};
    had = {{{}, 0, &one}, {{}, 0, nullptr}, {{}, 0, &other}};
    medal_command("OnShow"), check(told == with(opened, panel("0 1 1 2 2 2", {"0 5 5", "2 7 0", "3 8 0", "4 0 25", "5 30 60", "9 0 1"})), "a title the character already has counts for the stats");
    had.push_back({{}, 0, &third}), medal_command("OnShow");
    check(told == with(opened, panel("0 1 1 2 2 2", {"0 5 5", "2 7 0", "3 8 0", "4 0 25", "5 57 60", "9 1 1"})), "the last of them too");
    no_titles = true, medal_command("OnShow"), check(told == with(opened, medals_now), "without the titles of the character"), no_titles = false, had.clear();

    const auto row = [&](std::string id, std::vector<std::string> pieces, const std::string& rest) {
        Lines all = {T + "clearAchieveStatText '" + id + "'"};
        for (auto& piece : pieces) all.push_back(T + "appendAchieveStatText '" + id + "' '" + piece + "'");
        return all.push_back(T + "updateAchieveInfo '" + id + "' " + rest), all;
    };
    const Lines raid = row("38", {"<some>Attack +57, ", "</><all>GameUI_Heroes_CharacterInfo_STR +5, ", "</><none>GameUI_Heroes_CharacterInfo_Critical +1, ", "GameUI_Heroes_CharacterInfo_Unknown +9, ", "</><all>GameUI_Heroes_CharacterInfo_Last +4", "</>"},
                           "'Raid gold' 'Raids' 'Win every raid' 10 10 5 'Attack +10' no 12 20 12 'Attack +30, GameUI_Heroes_CharacterInfo_STR +5, GameUI_Heroes_CharacterInfo_Last +4' yes 12 39 20 "
                           "'Attack +57, GameUI_Heroes_CharacterInfo_STR +5, GameUI_Heroes_CharacterInfo_Critical +1, GameUI_Heroes_CharacterInfo_Unknown +9, GameUI_Heroes_CharacterInfo_Last +4' no");
    const Lines mankind = row("42", {"<none>GameUI_Heroes_CharacterInfo_HP +25, ", "Attack +3", "</>"},
                              "'Mankind silver' '' 'Win against mankind' 3 9 3 'GameUI_Heroes_CharacterInfo_INT +7, GameUI_Heroes_CharacterInfo_WILL +8' no 3 18 9 'GameUI_Heroes_CharacterInfo_HP +25, Attack +3' no 0 0 0 '' no");
    const Lines complete = row("50", {}, "'All gold' '' 'Win them all' 0 0 0 '' no 0 0 0 '' no 30 126 60 '' no");
    const auto list_of = [&](std::vector<Lines> all) {
        Lines lines = {T + "clear"};
        for (auto& each : all) lines = with(lines, each);
        return lines.push_back(T + "arrange"), lines;
    };
    open_panels = {"EqualQuestDialog_List"}, title_command("OnShow");
    check(told == with({"EqualQuestDialog_List off"}, list_of({raid, complete, mankind})), "the titles, the nearest to the end first");
    title_command("OnHide"), title_command("QuestList.38"), check(told.empty(), "a button the NA does not answer either");

    // The order: {percent, battles}, and for each medal the ones that have it first
    const auto order = [&](const char* command) {
        std::string ids;
        title_command(command);
        for (auto& line : told) if (line.find(T + "updateAchieveInfo '") == 0) ids += line.substr(T.size() + 19, 2) + " ";
        return ids;
    };
    // Percent of all: 38 = 100, 42 = 50 (100, 0), 49 = 50 (50, 50, 50), 50 = 0. Battles: 39, 18, 50, 126.
    deliver(title_list, goals({{RAID[0], 1, 1, 1, 0}, {RAID[1], 1, 1, 1, 0}, {RAID[2], 1, 1, 1, 0}, {MANKIND[0], 4, 4, 4, 0}, {MANKIND[1], 0, 4, 4, 0}, {SEASON[0], 1, 2, 1, 1}, {SEASON[1], 1, 2, 1, 1},
                               {SEASON[2], 1, 2, 1, 1}, {ALL[2], 0, 5, 5, 0}}));
    check(order("SortType.0") == "38 49 42 50 ", "by how much is done; between equals the last group first");
    check(order("SortOrder.1") == "50 42 49 38 ", "the other way, the first group first");
    check(order("SortType.1") == "42 38 49 50 " && order("SortOrder.0") == "50 49 38 42 ", "by how many battles count");
    check(order("SortType.2") == "38 42 49 50 " && order("SortOrder.1") == "50 49 42 38 ", "by the gold medal");
    check(order("SortType.4") == "50 49 38 42 " && order("SortOrder.0") == "42 38 49 50 ", "by the bronze one: who has only it, and then who has a better one");
    check(order("SortType.3") == "38 42 49 50 ", "by the silver one, which no one has as the best");
    check(order("SortType.9") == "42 38 49 50 " && order("SortType.0") == "38 49 42 50 " && order("SortOrder.7") == "50 42 49 38 " && order("SortType.x") == "50 42 49 38 " && order("SortOrder.") == "38 49 42 50 ",
          "what is not in the list of the film");

    deliver(title_list, goals({{ALL[2], 0, 5, 5, 0}, {RAID[2], 0, 5, 5, 0}}));
    check(order("SortType.0") == "50 38 " && order("SortType.2") == "38 50 ", "equals by a medal: the first group first both ways");

    // The message, with the panels open
    open_panels = {"EqualQuestDialog_Achievement", "AchievementDialog"}, told.clear();
    deliver(title_list, goals({{ALL[2], 130, 126, 60, 0}}));
    const Lines alone = with(panel("1 0 0 1 0 0", {}), list_of({row("50", {}, "'All gold' '' 'Win them all' 0 0 0 '' no 0 0 0 '' no 126 126 60 '' no")}));
    check(told == alone, "open panels show the titles that come, and nothing stays of the ones before"), told.clear();
    const std::vector<unsigned char> sure = goals({{RAID[0], 1, 1, 1, 0}});
    for (size_t size = 0; size < sure.size(); ++size) deliver(title_list, std::vector<unsigned char>(sure.begin(), sure.begin() + size));
    deliver(title_list, body(title_guid, {0, 1})), deliver(title_list, body(title_guid, {1, 0xff})), deliver(title_list, sure, 5), deliver(title_list, body(title_guid, {1, 0xc4, 0x81}));
    check(told.empty(), "titles that are not whole are thrown away");
    send(medal_dialog, "EqualQuestDialog_Achievement", "OnShow"), title_command("OnShow"), check(told == list_of({row("50", {}, "'All gold' '' 'Win them all' 0 0 0 '' no 0 0 0 '' no 126 126 60 '' no")}), "and change nothing");
    {
        std::vector<Goal> many(255, Goal{RAID[1], 5, 5, 5, 0});
        told.clear(), deliver(title_list, goals(many)), check(!told.empty() && told[0] == A + "SetMedalAchievement 0 1 0 0 1 0", "the longest list");
        many.push_back(many[0]), told.clear(), deliver(title_list, goals(many)), check(told.empty(), "one more is refused");
        deliver(title_list, body(title_guid, {1, 1})), check(told == with(panel("0 0 0 0 0 0", {}), Lines{T + "clear", T + "arrange"}), "a character without titles");
    }
    titles.clear(), deliver(title_list, goals({{RAID[0], 1, 1, 1, 0}})), told.clear(), send(title_dialog, "AchievementDialog", "OnShow");
    check(told == list_of({row("38", {}, "'' '' '' 1 1 1 '' no 0 0 0 '' no 0 0 0 '' no")}), "a title the content does not have");
    deliver(title_list, body(title_guid, {1, 1}));

    // Its buttons, with the list open
    open_panels = {"EqualQuestDialog_List", "EqualQuestDialog_Achievement", "MyQuestDetailDialog"}, medal_command("ShowRankingDialog"), check(told.empty(), "there is no ranking before the server says so");
    medal_command("ShowAchievementDialog"), check(told == Lines{"EqualQuestDialog_List off", "AchievementDialog on"}, "the button of the titles");
    medal_command("OnShow"), check(told[0] == "MyQuestDetailDialog off", "the medals take the place of what a battle is");
    open_panels = {"MyQuestDetailDialog", "CreateShipDialog"}, told.clear(), send(list_dialog, "EqualQuestDialog_List", "ResetFilter");
    check(told.size() > 3 && Lines(told.begin(), told.begin() + 3) == Lines{"EqualQuestDialog_Achievement on", "CreateShipDialog off", "MyQuestDetailDialog off"}, "and come back with the list");
    open_panels.clear();

    // --- The buttons of a battle ---
    // The body the 1.69 had is what our function calls first: a stand-in takes its place.
    auto* entry = dll + 0x278400;
    check(*entry == 0xe9, "what the film of the 1.69 sends comes through us");
    unsigned char* call = entry + 5 + *reinterpret_cast<int*>(entry + 1);
    while (*call != 0xe8) ++call;
    unsigned char* const old_body = call + 5 + *reinterpret_cast<int*>(call + 1);
    const std::string old_bytes(reinterpret_cast<char*>(old_body), 5);
    check(!std::memcmp(old_body, "\x81\xec\x68\x04\x00", 5), "the function of the 1.69");
    answer(unsigned(old_body - dll) + 0x38000000, reinterpret_cast<void*>(create_command));
    on_show = film_shown;
    const Lines chosen = {"CreateShipDialog on", "CreateShipDialog < OnShow", "CreateShipDialog < SelectQuest.quest_bear_return_equal"};
    const auto choose = [&](const char* quest) { told.clear(), send(list_dialog, "EqualQuestDialog_List", (std::string("ShowCreateSingle.") + quest).c_str()); };
    quest_set = 4000, loading = true, choose("quest_bear_return_equal"), check(told == Lines{"CreateShipDialog on"}, "its film is still loading");
    send(create_panel, "CreateShipDialog", "OnShow"), check(told == chosen, "the battle is chosen when it comes");
    loading = false, open_panels.clear(), choose("quest_bear_return_equal"), check(told == chosen, "the panel opens with the battle chosen");
    choose("quest_mankind_ingkells_equal"), check(told == Lines{"CreateShipDialog < SelectQuest.quest_mankind_ingkells_equal"}, "another battle in the open panel");
    open_panels.clear(), loading = true, choose("quest_bear_return_equal"), send(create_panel, "CreateShipDialog", "OnHide"), told.clear(), send(create_panel, "CreateShipDialog", "OnShow");
    check(told == Lines{"CreateShipDialog < OnShow"}, "closed before it came: opened by another way it has no battle chosen"), loading = false, open_panels.clear();
    quest_set = 2000, told.clear(), send(list_dialog, "EqualQuestDialog_List", "ShowCreateSingle.quest_bear_return_equal"), check(told.empty(), "only in the quest set of the mode");
    quest_set = 4000, send(list_dialog, "EqualQuestDialog_List", "ShowCreateSingle.quest_of_the_dock"), check(told.empty(), "only the battles of the mode");

    told.clear(), send(list_dialog, "EqualQuestDialog_List", "ShowQuestDetail.quest_bear_return_equal"), send(list_dialog, "EqualQuestDialog_List", "ShowQuestDetail.quest_unknown_here");
    check(told == Lines{"MyQuestDetailDialog on", "detail quest_bear_return_equal 0"}, "what the battle is");
    open_panels.push_back("EqualQuestDialog_Achievement"), told.clear(), send(list_dialog, "EqualQuestDialog_List", "OnHide");
    check(told == Lines{"EqualQuestDialog_Achievement off", "MyQuestDetailDialog off"}, "it goes with the list, and the medals too");

    // --- cc_quest_ui in the quest set of the mode ---
    told.clear(), run(dll, "cc_quest_ui"), run(dll, "cc_quest_ui"), check(told == Lines{"EqualQuestDialog_List on", "EqualQuestDialog_List off"}, "the quest key opens and closes the list");
    told.clear(), blocked = true, run(dll, "cc_quest_ui"), blocked = false, hud.value = 0, run(dll, "cc_quest_ui"), hud.value = 1, quest_set = 1000, run(dll, "cc_quest_ui");
    check(told == Lines{"old quest ui", "old quest ui", "old quest ui"}, "otherwise it is the one of the 1.69");

    // --- The menu ---
    told.clear(), run(dll, "cc_sailingmenu_ui"), hud.value = 0, run(dll, "cc_sailingmenu_ui"), hud.value = 1;
    check(told == Lines{"BaseUI.toggleElement 'SailingMenuDialog'"}, "its command");
    const auto menu = [&](const char* command) { told.clear(), send(menu_dialog, "SailingMenuDialog", command); };
    const auto buttons = [&](const char* quest, const char* dock, const char* equal, const char* fish) {
        Lines all;
        const auto button = [&](const char* name, const char* state) { all.push_back(std::string("SailingMenuDialog.SetButtonState 'Menu_") + name + "' " + state); };
        button("Quest", quest), button("DS", dock), button("StruggleTower", "no"), button("EqualQuest", equal), button("SuicideSquad", "no"), button("FarmingDungeon", "no");
        button("MirageTower", "no"), button("WeeklyRaid", "no"), button("Fish", fish), button("Minigame", "no"), button("TrainingGround", "no"), button("ShadowRaid", "no");
        button("ChainingQuest", "no");
        all.push_back("SailingMenuDialog.SetBetaOperation 'Menu_TrainingGround' no"), all.push_back("SailingMenuDialog.SetBetaOperation 'Menu_MirageTower' no");
        return all.push_back("SailingMenuDialog.UpdateBonusRewardIcon no"), all;
    };
    menu("OnShow"), check(told == buttons("yes", "yes", "yes", "no"), "the buttons at level 50");
    level = 90, menu("OnShow"), check(told == buttons("yes", "yes", "yes", "yes"), "and at level 90");
    level = 1, menu("OnShow"), check(told == buttons("no", "no", "no", "no"), "who has just begun");
    add_record("quest_gnoll_watchman", 1, -1), menu("OnShow"), check(told == buttons("yes", "no", "no", "no"), "after the first battle"), level = 50;
    open_panels = {"EqualQuestDialog_List", "PvpRegisterDialog"}, menu("OnShow");
    check(told.size() == 18 && told[0] == "PvpRegisterDialog off" && told[1] == "EqualQuestDialog_List off", "the other panels close");
    const Lines refused = {"chat 3 #GameUI_Heroes_SailingMenuDailog_Open_Fail 0", "SailingMenuDialog off"};
    const auto refuses = [&](const char* what) { open_panels.push_back("SailingMenuDialog"), menu("OnShow"), check(told == refused, what); };
    game_state = 0x13, refuses("not in a battle"), game_state = 0x23, refuses("not in the last of the town states"), game_state = 0x11;
    over = true, refuses("not with something over the game"), over = false, cutscene.value = 1, refuses("not in a scene"), cutscene.value = 0;
    open_panels = {"NPCTalkDialog"}, refuses("not while talking"), open_panels.clear();
    game_state = 0xe, menu("OnShow"), check(told.size() == 16, "the other state of the town"), game_state = 0x11;

    menu("OnClick.OnQuest"), check(told == Lines{"map 1 1"}, "to the map");
    menu("OnClick.OnDS"), check(told == Lines{"map 1 1", "set 2000", "ships"}, "to the ships of the second season");
    menu("OnClick.OnFish"), check(told == Lines{"map 0 0", "set 1000", "ships"}, "to the ones that fish");
    menu("OnClick.OnShadowRaid"), check(told == Lines{"map 0 0", "set 11000", "ships"}, "to a quest set the content may bring");
    menu("OnClick.OnEqualQuest"), check(told == Lines{"set 4000", "EqualQuestDialog_List on"} && quest_set == 4000, "to Ein Lacher");
    menu("OnClick.OnChainingQuest"), check(told.empty(), "to nowhere"), menu("OnHide"), check(told.empty(), "closing it does nothing");
    std::memcpy(old_body, old_bytes.data(), 5), on_show = nullptr;
    menu("OnMenuOpenFailMessage.OnDS"), check(told == Lines{"message GameUI_Heroes_Msg_Box_Title_Notify GameUI_Heroes_SailingMenuDailog_Error_OnDS 1 1"}, "why a button is dark");
    open_panels.clear();

    rankings(dll, check, dialog_named, put);

    for (auto one = before.rbegin(); one != before.rend(); ++one) std::memcpy(dll + (one->first - 0x38000000), one->second.data(), 5);
    for (auto one = data_before.rbegin(); one != data_before.rend(); ++one) *reinterpret_cast<void**>(dll + (one->first - 0x38000000)) = one->second;
    return wrong;
}
