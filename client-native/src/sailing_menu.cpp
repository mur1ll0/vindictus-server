// SailingMenuDialog of the NA client: the menu with every way out of the town. cc_sailingmenu_ui (1809f54e0) opens it, 1809f4a60 lights
// the buttons and 1809f3bc0 does what each one says. The quest sets the 1.69 has not leave their buttons dark, as in the NA for who
// has none of their quests.
#include "../include/engine169.h"
#include "../include/equal_quest.h"
#include "../include/quests.h"
#include "../include/scaleform.h"

CLIENT(38274350, void, __cdecl, (int map));  // What recommend_ship does after keeping the map
CLIENT(385cc6a0, void*, __cdecl, (void));    // HeroesGFxUpdateManager
CLIENT_DATA(38c9bb58, int);                  // The map recommend_ship keeps
CLIENT_DATA(38e67e78, void*);                // Console variable: the panels of the game
CLIENT_DATA(38fcb4ec, void*);                // Console variables

namespace {
using client::field;
using client::method;
using namespace scaleform;

constexpr const char* PANEL = "SailingMenuDialog";

struct Button {
    const char *name, *command;
    int sets[3];  // Quest sets behind it; the first one is the one it opens
    int map;      // Map where the set is, as recommend_ship numbers them
};
constexpr Button BUTTONS[] = {
    {"Menu_DS", "OnDS", {2000}, 1},
    {"Menu_StruggleTower", "OnStruggleTower", {5000}, 0},
    {"Menu_EqualQuest", "OnEqualQuest", {equal_quest::QUEST_SET}, 0},
    {"Menu_SuicideSquad", "OnSuicideSquad", {9000, 9001, 9002}, 0},
    {"Menu_FarmingDungeon", "OnFarmingDungeon", {10000}, 0},
    {"Menu_MirageTower", "OnMirageTower", {5010}, 0},
    {"Menu_WeeklyRaid", "OnWeeklyRaid", {9900}, 0},
    {"Menu_Fish", "OnFish", {1000}, 0},
    {"Menu_Minigame", "OnMinigame", {6000}, 0},
    {"Menu_TrainingGround", "OnTrainingGround", {5020}, 0},
    {"Menu_ShadowRaid", "OnShadowRaid", {11000}, 0},
};

bool on(const char* variable) {
    void* found = method<void*(__fastcall*)(void*, void*, const char*)>(data_38fcb4ec, 8)(data_38fcb4ec, nullptr, variable);
    return found && field<int>(field<void*>(found, 0x18), 0x2c);
}

// 1809f3810. The NA refuses one by one the states that are not the town; the 1.69 numbers them otherwise and has the town as a method.
bool allowed() {
    constexpr int LAST_TOWN_STATE = 0x23;  // The NA refuses its own (0x29)
    return !shown("NPCTalkDialog") && quests::state_is(quests::IN_TOWN) && quests::state() != LAST_TOWN_STATE &&
           !quests::state_is(quests::SOMETHING_OVER) && !on("cutscene_begined");
}

// HeroesQuestFacade 11 of the NA: the player has a quest of one of the sets, for the level they are at.
bool has_quest(const int (&sets)[3], int level) {
    const quests::Records* records = quests::records();
    for (int i = 0; records && i < records->count; ++i) {
        void* quest = quests::find(read(static_cast<unsigned char*>(records->items[i]) + quests::ID));
        if (!quest || quests::first_level(quest) > level) continue;
        const int set = field<int>(quest, quests::SET);
        for (int wanted : sets)
            if (wanted && wanted == set) return true;
    }
    return false;
}
// HeroesQuestFacade 10: level 2, or the first battle already fought.
bool past_the_start(int level) {
    if (level > 1) return true;
    const quests::Records* records = quests::records();
    for (int i = 0; records && i < records->count; ++i)
        if (same(read(static_cast<unsigned char*>(records->items[i]) + quests::ID), "quest_gnoll_watchman")) return field<int>(records->items[i], quests::PLAYED) > 0;
    return false;
}

void set(const char* function, const char* name, bool wanted) {
    const Value values[] = {words(name), boolean(wanted)};
    call(function, values, 2);
}

void open() {
    if (!allowed()) {
        void* manager = client_385cc6a0();  // A line of the system in the chat
        method<void(__fastcall*)(void*, void*, int, const char*, const char*, int, int, int, int)>(manager, 49)(
            manager, nullptr, 3, "", "#GameUI_Heroes_SailingMenuDailog_Open_Fail", 0, 0, 0, 0);
        return show(PANEL, false);
    }
    constexpr const char* OTHERS[] = {"QuestDistrictSelection", "PvpRegisterDialog", equal_quest::LIST_PANEL};
    for (const char* other : OTHERS) show(other, false);
    constexpr const char* STATE = "SailingMenuDialog.SetButtonState";
    const int level = quests::level();
    set(STATE, "Menu_Quest", past_the_start(level));
    for (const Button& button : BUTTONS) set(STATE, button.name, has_quest(button.sets, level));
    set(STATE, "Menu_ChainingQuest", false);  // A system the 1.69 has not
    constexpr const char* BETA = "SailingMenuDialog.SetBetaOperation";
    set(BETA, "Menu_TrainingGround", false), set(BETA, "Menu_MirageTower", false);
    call("SailingMenuDialog.UpdateBonusRewardIcon", boolean(false));
}

void open_map(int map) { data_38c9bb58 = map, client_38274350(map); }

void click(const char* command) {
    if (same(command, "OnQuest")) return open_map(1);
    if (same(command, "OnEqualQuest")) return equal_quest::open_list();
    for (const Button& button : BUTTONS)
        if (same(command, button.command)) {
            open_map(button.map);  // Then what SelectQuestSet does (3827b710): the choice of a place in that map
            quests::choose_set(button.sets[0]);
            return quests::open_ships();
        }
}

void __fastcall on_menu(void*, void*, void*, const char*, const char* command) {
    if (same(command, "OnShow")) open();
    else if (const char* what = after(command, "OnClick.")) click(what);
    else if (const char* dark = after(command, "OnMenuOpenFailMessage."))
        message("GameUI_Heroes_Msg_Box_Title_Notify", Line().add("GameUI_Heroes_SailingMenuDailog_Error_").add(dark).text);
}

Dialog menu_dialog;

void __cdecl sailing_menu_ui() {
    if (field<int>(data_38e67e78, 0x2c)) call("BaseUI.toggleElement", words(PANEL));
}
unsigned char command_memory[0x24];
}  // namespace

void sailing_menu::add_menu(void* dialogs) { menu_dialog.add(dialogs, PANEL, on_menu); }
void sailing_menu::add_command() {
    constexpr int AS_QUEST_UI = 0x20000;  // Flag of cc_quest_ui, which the same films call
    client_3891fb40(command_memory, nullptr, "cc_sailingmenu_ui", reinterpret_cast<void*>(sailing_menu_ui), "", AS_QUEST_UI, nullptr);
}
