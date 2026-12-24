// Ein Lacher in the client: src/equal_quest.cpp has the messages and the list, src/equal_quest_achievement.cpp the
// medals and the titles, src/equal_quest_rank.cpp the rankings, src/sailing_menu.cpp the menu that opens it.
#pragma once

namespace equal_quest {

constexpr int QUEST_SET = 4000;
constexpr const char *LIST_PANEL = "EqualQuestDialog_List", *ACHIEVEMENT_PANEL = "EqualQuestDialog_Achievement", *TITLES_PANEL = "AchievementDialog",
                      *RANK_PANEL = "EqualQuestDialog_LevelRank", *TOTAL_PANEL = "EqualQuestTotalRankDialog";

struct Fighter {  // The player's character
    int id = -1;  // Of its class
    const char* name = "";
    bool two_weapons = false, second = false;
    int place = -1;  // In the stars of a battle
};
Fighter fighter();

void open_list();                 // Chooses the quest set and shows the list, as the button of the menu does.
void refresh_list();              // Fills it again, when it is open.
void add_list(void* dialogs);     // Called once, when the client makes the map of its panels.
void add_achievement(void* dialogs);
void take_titles(void* handlers);  // Called when the client says which messages it takes.

bool has_ranking();                                    // The server has rankings
void show_ranking_button();                            // On or off, in the panel of the medals
void ask_moves();                                      // Asks for the battles where a position was lost, unless they are known
bool lost_position(const Fighter& who, int battle);
void open_ranking(const char* quest);                  // The one of a battle, beside its detail
void add_ranking(void* dialogs);
void take_ranking(void* network, void* handlers);

}  // namespace equal_quest

namespace sailing_menu {
void add_menu(void* dialogs);
void add_command();
}  // namespace sailing_menu
