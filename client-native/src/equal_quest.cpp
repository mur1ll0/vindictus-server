// Ein Lacher in the client (NA client.dll): its messages of the server (180fa35e0, 180fa4880, 180fa39d0), the panel with the battles of the
// day (1812b56e0, filled by 1812b7cb0) and cc_quest_ui, which opens it while the quest set of the mode is chosen.
//
// The medals and the titles are in equal_quest_achievement.cpp, the rankings in equal_quest_rank.cpp. Without the messages the tables stay
// empty and the list opens without battles; nothing else of the client changes.
#include "../include/engine169.h"
#include "../include/equal_quest.h"
#include "../include/equal_quest_data.h"
#include "../include/message169.h"
#include "../include/quests.h"
#include "../include/scaleform.h"

CLIENT(3823d620, int, __fastcall, (void* self, void*, const void* name));                  // How many of an item the character has
CLIENT(386f1b70, int, __fastcall, (void* self, void*));                                    // Class of a player
CLIENT(388e6ac0, const char*, __cdecl, (int id));                                          // Its name
CLIENT(385cc6a0, void*, __cdecl, (void));                                                  // HeroesGFxUpdateManager
CLIENT(387761a0, bool, __cdecl, (void));                                                   // cc_quest_ui does nothing while it is true
CLIENT(38593010, void, __cdecl, (void));                                                   // cc_quest_ui
CLIENT(38aab510, void, __cdecl, (void));                                                   // Registers it
CLIENT(38356be0, void*, __fastcall, (void* self, void*, const void* written));             // An item, from its name as the server writes it
CLIENT(38205df0, void, __fastcall, (void* self, void*));                                   // Ends it
CLIENT(385f71f0, void*, __cdecl, (int number));                                            // The number as text, kept by the client
CLIENT(38207fc0, void, __cdecl, (char* out, int size, const void* name, const void* values, bool tags, bool links));  // Text with values
CLIENT_DATA(38e67f7c, unsigned char);                                                      // Its ConCommand
CLIENT_DATA(38e67e78, void*);                                                              // Console variable: the panels of the game

namespace {
using client::field;
using client::method;
using namespace scaleform;
using namespace equal_quest;
using message::Guid;
using message::Reader;

constexpr const char *CREATE_PANEL = "CreateShipDialog", *DETAIL_PANEL = "MyQuestDetailDialog";
constexpr int PLAYS_OF_THE_DAY = 10;  // EqualQuest_PlayCountLimit of the NA (EN-US); the 1.69 has no such setting
constexpr const char* TICKET = "ticket_equalquest";

// --- What the server said ---

struct Medal {
    int battle, medal;
    bool no_potion;
};
struct Day {
    int battle;
    bool unknown, today;
};
constexpr int MOST = 256;
Medal medals[MOST];
Day days[MOST];  // By number, as the map of the NA
int medal_count, day_count;

const Medal* medal_of(int battle) {
    for (int i = 0; i < medal_count; ++i)
        if (medals[i].battle == battle) return &medals[i];
    return nullptr;
}

void fill();

// A list of rows {EqualQuestID, medal, without potion}. The NA only adds to what it had, so the medals of a character would stay on the
// screen of the next one; our server always sends all of them, so here the list replaces the one before.
void __cdecl on_medals(void* packet, void*) {
    static Medal read[MOST];
    Reader reader;
    if (!open(reader, packet)) return;
    const unsigned rows = reader.count();
    int kept = 0;
    if (!reader.whole || rows > MOST) return;
    for (unsigned i = 1; i < rows; ++i) {
        if (!reader.byte()) continue;
        Medal& row = read[kept++];
        row.battle = reader.number(), row.medal = reader.number(), row.no_potion = reader.byte() != 0;
    }
    if (!reader.whole) return;
    for (int i = 0; i < kept; ++i) medals[i] = read[i];
    medal_count = kept;
    if (shown(LIST_PANEL)) fill();
}

// A dictionary EqualQuestID -> {unknown, one of the day}: it replaces the whole of the one before.
void __cdecl on_days(void* packet, void*) {
    static Day read[MOST];
    Reader reader;
    if (!open(reader, packet)) return;
    const unsigned rows = reader.count();
    int kept = 0;
    if (!reader.whole || rows > MOST) return;
    for (unsigned i = 1; i < rows; ++i) {
        Day row = {reader.number(), false, false};
        if (reader.byte()) row.unknown = reader.byte() != 0, row.today = reader.byte() != 0;
        int place = kept++;
        for (; place > 0 && read[place - 1].battle > row.battle; --place) read[place] = read[place - 1];
        read[place] = row;
    }
    if (!reader.whole) return;
    for (int i = 0; i < kept; ++i) days[i] = read[i];
    day_count = kept;
    if (shown(LIST_PANEL)) fill();
}

// What the talk with an NPC says of an item it gave (383c7260): the notice, the line in the chat, the sound and the picture of the item.
// It is a method, but of its object it only asks whether the talk goes on; it ends the three texts.
CLIENT(383c7260, bool, __fastcall, (void* self, void*, Text unused, Text item, Text count));

void say_given(const Text& item, const Text& count) {
    constexpr int TALKING = 0x4c;
    unsigned char talk[TALKING + 4] = {};
    talk[TALKING] = 1;
    client_383c7260(talk, nullptr, as_text(""), item, count);
}

// 180fae710, for one item: type 0 is a battle won and says the same as an item of an NPC; 1 to 3 are the first medals and 999 all the
// battles, each with its line in the chat. The NA also makes the name a link there, which no line of the 1.69 does.
void say_reward(int type, const char* name, int count) {
    constexpr int FIND_ITEM = 11;
    const Text item = as_text(name), amount = as_text(read(client_385f71f0(count)));
    if (!type) return say_given(item, amount);
    alignas(4) unsigned char made[0x70];  // 0x6c in the 1.69
    client_38356be0(made, nullptr, &item);
    const bool known = method<void*(__fastcall*)(void*, void*, const void*)>(data_38cd2f7c, FIND_ITEM)(data_38cd2f7c, nullptr, made);
    client_38205df0(made, nullptr);
    if (!known) return;
    const Text values[] = {item, amount};
    const struct {
        const Text* items;
        int room, growth, count;
        const Text* again;
    } list = {values, 2, -1, 2, values};
    const Line key = Line().add("GameUI_Heroes_EqualQuest_ItemReward_").add(read(client_385f71f0(type)));
    const Text wanted = as_text(key.text);
    char text[0x100];
    text[0] = 0;
    client_38207fc0(text, sizeof(text), &wanted, &list, true, false);
    void* manager = client_385cc6a0();
    method<void(__fastcall*)(void*, void*, int, const char*, const char*, int, int, int, int)>(manager, 49)(manager, nullptr, 3, "", text, 0, 0, 0, 0);
}

// {type, dictionary item -> how many}. Nothing is said unless the message is whole.
void __cdecl on_reward(void* packet, void*) {
    constexpr int MOST_ITEMS = 16;
    struct Given {
        char name[128];
        int count;
    };
    static Given read_items[MOST_ITEMS];
    Reader reader;
    if (!open(reader, packet)) return;
    const int type = reader.number();
    const unsigned rows = reader.count();
    if (!reader.whole || rows > MOST_ITEMS + 1) return;
    int kept = 0;
    for (unsigned i = 1; i < rows; ++i) {
        Given& row = read_items[kept++];
        if (!reader.text(row.name, sizeof(row.name))) return;
        row.count = reader.number();
    }
    if (!reader.whole) return;
    for (int i = 0; i < kept; ++i) say_reward(type, read_items[i].name, read_items[i].count);
}

constexpr Guid MEDALS = {0x6bbc5cd3, 0x776e, 0x3776, {0xa1, 0x9d, 0x86, 0xd7, 0x74, 0xdc, 0x0d, 0xfb}};
constexpr Guid DAYS = {0x078e7ee3, 0x914f, 0x3f88, {0x8c, 0xd6, 0x8a, 0x81, 0x86, 0xe7, 0x2c, 0xdf}};
constexpr Guid REWARD = {0x9dc0a58f, 0x17d8, 0x3585, {0xbd, 0x53, 0x4b, 0xbe, 0x0e, 0x2d, 0xb2, 0x9f}};

// --- The list ---

const Battle* battle_of(int id) {
    for (const Battle& battle : BATTLES)
        if (battle.id == id) return &battle;
    return nullptr;
}

bool is_battle(const char* quest) {
    for (const Battle& battle : BATTLES)
        if (same(battle.quest, quest)) return true;
    return false;
}

}  // namespace

Fighter equal_quest::fighter() {
    constexpr unsigned WEAPON = 0x4b68;  // m_weaponType: 1 first, 2 second
    constexpr int TWO = sizeof(CLASSES_WITH_TWO) / sizeof(CLASSES_WITH_TWO[0]), ONE = sizeof(CLASSES_WITH_ONE) / sizeof(CLASSES_WITH_ONE[0]);
    Fighter found;
    void* player = client_38063690();
    if (!player) return found;
    found.id = client_386f1b70(player, nullptr);
    if (const char* name = client_388e6ac0(found.id)) found.name = name;
    found.second = field<int>(player, WEAPON) == 2;
    for (int i = 0; i < TWO; ++i)
        if (same(found.name, CLASSES_WITH_TWO[i])) found.two_weapons = true, found.place = i * 2 + found.second;
    for (int i = 0; i < ONE; ++i)
        if (same(found.name, CLASSES_WITH_ONE[i])) found.place = TWO * 2 + i;
    return found;
}

namespace {
void show_name() {  // 1812b8890: the class, and the weapon when it has two
    const Fighter who = fighter();
    char of_class[256], of_weapon[256];
    Line line;
    line.add(localized(Line().add("#GameUI_").add(who.name).text, of_class, sizeof(of_class)));
    if (who.two_weapons) {
        const Line key = Line().add(who.second ? "#GameUI_Heroes_Weapon_2nd_" : "#GameUI_Heroes_Weapon_1st_").add(who.name);
        const char* weapon = localized(key.text, of_weapon, sizeof(of_weapon));
        if (weapon != key.text) line.add(" (").add(weapon).add(")");
    }
    call("EqualQuestDialog_List.SetDisplayName", words(line.text));
}

bool has_ticket() {
    void* facade = client_38224cd0();
    void* items = method<void*(__fastcall*)(void*, void*)>(facade, 6)(facade, nullptr);
    const Text name = as_text(TICKET);
    return client_3823d620(items, nullptr, &name) > 0;
}

void* record_of(const quests::Records* records, const char* quest) {
    for (int i = 0; records && i < records->count; ++i)
        if (same(read(static_cast<unsigned char*>(records->items[i]) + quests::ID), quest)) return records->items[i];
    return nullptr;
}

void fill() {  // 1812b7cb0
    call("EqualQuestDialog_List.ClearEqualQuestList");
    if (day_count && client_38063690()) {
        const quests::Records* records = quests::records();
        const Fighter who = fighter();
        const int place = who.place;
        const bool ticket = has_ticket();
        for (int i = 0; i < day_count; ++i) {
            const Battle* battle = battle_of(days[i].battle);
            void* quest = battle ? quests::find(battle->quest) : nullptr;
            void* record = quest ? record_of(records, battle->quest) : nullptr;
            if (!record) continue;
            const int played = field<int>(record, quests::PLAYED), limit = field<int>(record, quests::LIMIT);
            const Medal* medal = medal_of(battle->id);
            char name[256];
            const Value row[] = {
                number(quests::first_level(quest)),
                words(battle->quest),
                words(localized(read(static_cast<unsigned char*>(quest) + quests::NAME), name, sizeof(name))),
                boolean(days[i].today && (ticket || played < PLAYS_OF_THE_DAY)),
                number(medal ? medal->medal : 0),
                boolean(medal && medal->no_potion),
                boolean(played < limit || played == -1 || limit == -1),
                boolean(lost_position(who, battle->id)),
                number(place < 0 ? 0 : battle->stars[place] - '0'),
            };
            call("EqualQuestDialog_List.AddEqualQuestList", row, sizeof(row) / sizeof(row[0]));
        }
    }
    call("EqualQuestDialog_List.RefreshScrollPane");
}

// --- One battle: the 1.69 has no SailingMapDialog_Single, so its own panel to make a ship opens with the battle chosen ---

void* create_dialog;
char chosen[256];     // Battle that waits for the panel
bool showing, ready;  // We are showing it; its OnShow has come

void choose_battle() {
    const Line command = Line().add("SelectQuest.").add(chosen);
    chosen[0] = 0;
    method<Receive>(create_dialog, 1)(create_dialog, nullptr, nullptr, CREATE_PANEL, command.text);
}
void create_ship(const char* quest) {
    if (quests::chosen_set() != QUEST_SET || !is_battle(quest)) return;
    const Line copy = Line().add(quest);
    for (int i = 0; i <= copy.used; ++i) field<volatile char>(chosen, i) = copy.text[i];
    ready = create_dialog && shown(CREATE_PANEL);
    if (!ready) showing = true, show(CREATE_PANEL, true), showing = false;
    if (ready) choose_battle();  // Otherwise its film is still loading: when it comes
}

void show_detail(const char* quest) {
    if (!quests::find(quest)) return;
    if (!shown(DETAIL_PANEL)) show(DETAIL_PANEL, true);
    void* manager = client_385cc6a0();
    // The QuestList of the 1.69 sends difficulty 0; the 999 of the NA is of its own panel.
    method<void(__fastcall*)(void*, void*, const char*, int)>(manager, 31)(manager, nullptr, quest, 0);
}

bool closing;  // The list is hiding what stands beside it

void __fastcall on_list(void*, void*, void*, const char*, const char* command) {
    if (same(command, "OnShow")) {
        constexpr const char* OTHERS[] = {"QuestDistrictSelection", "ShipListDialog", CREATE_PANEL, "QuestList", DETAIL_PANEL, TITLES_PANEL};
        for (const char* other : OTHERS) show(other, false);
        show(ACHIEVEMENT_PANEL, true);
        call("EqualQuestDialog_List.InitShipLaunchState", boolean(quests::state_is(quests::IN_GAME)));
        show_name();
        ask_moves();
        fill();
    } else if (same(command, "OnHide")) {
        closing = true;
        show(RANK_PANEL, false), show(ACHIEVEMENT_PANEL, false), show(CREATE_PANEL, false), show(DETAIL_PANEL, false);
        closing = false;
    } else if (same(command, "ResetFilter")) {
        show(ACHIEVEMENT_PANEL, true), show(RANK_PANEL, false), show(CREATE_PANEL, false), show(DETAIL_PANEL, false);
        ask_moves();
        fill();
    } else if (const char* quest = after(command, "ShowCreateSingle.")) {
        create_ship(quest);
    } else if (const char* detail = after(command, "ShowQuestDetail.")) {
        show_detail(detail);
        open_ranking(detail);
    }
}

Dialog list_dialog;

void __cdecl quest_ui() {
    if (!field<int>(data_38e67e78, 0x2c) || client_387761a0() || quests::chosen_set() != QUEST_SET) return client_38593010();
    show(LIST_PANEL, !shown(LIST_PANEL));
}
// --- What this client.dll understands ---

// Not of the NA: a client.dll without the handler of a message throws when it comes, so the server sends those of the mode only after this
// one. 1: the days, the medals and the reward. 2: the titles too. 3: the rankings too.
constexpr Guid UNDERSTOOD = {0x5b0c6a1e, 0x3d7f, 0x4c52, {0x9a, 0x64, 0xe1, 0xf0, 0xb7, 0xc2, 0xd8, 0x93}};
constexpr int LEVEL = 3;
void* connection;  // Known when every handler is there

// Without a connection nothing goes: the next one brings the client here again, by its login.
void announce() { message::send(connection, UNDERSTOOD, message::Body().number(LEVEL)); }
}  // namespace

void equal_quest::open_list() {
    quests::choose_set(QUEST_SET);
    show(LIST_PANEL, true);
}
void equal_quest::refresh_list() {
    if (shown(LIST_PANEL)) show_name(), fill();
}
void equal_quest::add_list(void* dialogs) { list_dialog.add(dialogs, LIST_PANEL, on_list); }

// HeroesGFxCreateShipDialog: what its film sends.
ORIGINAL(38278400, void, __fastcall, (void* self, void*, void* movie, const char* panel, const char* command));
REPLACE(38278400, void, __fastcall, (void* self, void*, void* movie, const char* panel, const char* command)) {
    const bool opened = same(command, "OnShow");
    original_38278400(self, nullptr, movie, panel, command);
    if (same(command, "OnHide")) chosen[0] = 0;
    if (!opened) return;
    create_dialog = self, ready = true;
    if (!showing && chosen[0]) choose_battle();
}

// HeroesGFxMyQuestDetailDialog, which did nothing with what its film sends. The list hides the medals to show a battle: they come back when
// the detail closes (cc_equalqueset_try_close of the NA, 1812b8c60).
REPLACE(382ccc00, void, __fastcall, (void*, void*, void*, const char*, const char* command)) {
    if (!same(command, "OnHide") || closing || !shown(LIST_PANEL)) return;
    show(RANK_PANEL, false);
    if (!shown(CREATE_PANEL)) show(ACHIEVEMENT_PANEL, true);
}

// HeroesGFxCommandHandler: its constructor makes the map of the panels.
ORIGINAL(3858b630, void*, __fastcall, (void* self, void*, int complete));
REPLACE(3858b630, void*, __fastcall, (void* self, void*, int complete)) {
    void* made = original_3858b630(self, nullptr, complete);
    void* dialogs = static_cast<unsigned char*>(self) + 4;
    equal_quest::add_list(dialogs);
    equal_quest::add_achievement(dialogs);
    equal_quest::add_ranking(dialogs);
    sailing_menu::add_menu(dialogs);
    return made;
}

// HeroesCharacterFacade: its constructor is where the client says which messages it takes, before the character is chosen. The engine
// throws on a GUID without handler, so ours are said here and not when the panel first opens.
ORIGINAL(383aaae0, void*, __fastcall, (void* self, void*, void* network));
REPLACE(383aaae0, void*, __fastcall, (void* self, void*, void* network)) {
    void* made = original_383aaae0(self, nullptr, network);
    void* handlers = *static_cast<void**>(method<void*(__fastcall*)(void*, void*)>(network, 19)(network, nullptr));
    client_3895de5d(handlers, nullptr, &MEDALS, reinterpret_cast<void*>(on_medals));
    client_3895de5d(handlers, nullptr, &DAYS, reinterpret_cast<void*>(on_days));
    client_3895de5d(handlers, nullptr, &REWARD, reinterpret_cast<void*>(on_reward));
    equal_quest::take_titles(handlers);
    equal_quest::take_ranking(network, handlers);
    connection = network;
    return made;
}

// What the client does when the server lets the character in (EnterGameSent_OK, raised by the handler of the LoginOkMessage, 3851e470):
// from the selection of characters, and after one was made. The answer came by the connection, the selection is over, and the first
// thing both do is to ask for the player's facade, whose constructor is where the handlers are taken.
ORIGINAL(38522140, int, __cdecl, (void));
REPLACE(38522140, int, __cdecl, (void)) {
    const int state = original_38522140();
    announce();
    return state;
}
ORIGINAL(38522040, int, __cdecl, (void));
REPLACE(38522040, int, __cdecl, (void)) {
    const int state = original_38522040();
    announce();
    return state;
}

// Entry of the global constructors that registers cc_quest_ui.
SLOT(38add560, void, __cdecl, (void)) {
    client_38aab510();
    field<void*>(&data_38e67f7c, 0x18) = reinterpret_cast<void*>(quest_ui);
    sailing_menu::add_command();
}
