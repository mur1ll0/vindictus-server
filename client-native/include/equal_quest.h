// Ein Lacher in the client: src/equal_quest.cpp has the messages and the list, src/equal_quest_achievement.cpp the
// medals and the titles, src/sailing_menu.cpp the menu that opens it.
#pragma once

namespace equal_quest {

constexpr int QUEST_SET = 4000;
constexpr const char *LIST_PANEL = "EqualQuestDialog_List", *ACHIEVEMENT_PANEL = "EqualQuestDialog_Achievement", *TITLES_PANEL = "AchievementDialog";
void open_list();                 // Chooses the quest set and shows the list, as the button of the menu does.
void add_list(void* dialogs);     // Called once, when the client makes the map of its panels.
void add_achievement(void* dialogs);
void take_titles(void* handlers);  // Called when the client says which messages it takes.

}  // namespace equal_quest

namespace sailing_menu {
void add_menu(void* dialogs);
void add_command();
}  // namespace sailing_menu
