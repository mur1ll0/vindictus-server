// What client.dll 1.69 knows about the quests of the player, the quest set chosen at the dock and the state of the game. Layouts and
// slots read in the generated source and in the functions named beside them.
#pragma once
#include "client169.h"

CLIENT(38224cd0, void*, __cdecl, (void));   // The player's facade
CLIENT(382742c0, void*, __cdecl, (void));   // HeroesDockFacade
CLIENT(3826dfa0, void*, __cdecl, (void));   // GameStateManager of the engine
CLIENT_DATA(38cd2f7c, void*);               // The content: quests, items
CLIENT_DATA(38cd2f80, void*);               // What the server said of the character

namespace quests {
using client::field;
using client::method;

// Quest of the content (382d8910, 38279013).
constexpr int FIND = 41;
constexpr unsigned NAME = 0x10, SET = 0xa4, ROWS = 0x134, ROW_COUNT = 0x140, ROW_LEVEL = 0x30;
inline void* find(const char* id) {
    return id && data_38cd2f7c ? method<void*(__fastcall*)(void*, void*, const char*)>(data_38cd2f7c, FIND)(data_38cd2f7c, nullptr, id) : nullptr;
}
// Level that opens the first difficulty.
inline int first_level(void* quest) {
    void* rows = field<void*>(quest, ROWS);
    return rows && field<int>(quest, ROW_COUNT) > 0 ? field<int>(rows, ROW_LEVEL) : 1;
}

// The player's quests (382d8180): only those the server sent.
struct Records {
    void** items;
    int unused[2];
    int count;
};
constexpr unsigned PLAYED = 0xc, LIMIT = 0x10, ID = 0x14;
inline const Records* records() {
    if (!data_38cd2f80) return nullptr;
    const auto held = [](void* holder) { return method<void*(__fastcall*)(void*, void*)>(holder, 1)(holder, nullptr); };
    return static_cast<const Records*>(held(field<void*>(held(field<void*>(data_38cd2f80, 0x30)), 8)));
}
inline int level() {
    void* facade = client_38224cd0();
    void* character = method<void*(__fastcall*)(void*, void*)>(facade, 17)(facade, nullptr);
    return method<int(__fastcall*)(void*, void*)>(character, 68)(character, nullptr);
}

// The dock.
constexpr int GET_SET = 9, CHOOSE_SET = 11, OPEN_SHIPS = 15;
inline int chosen_set() {
    void* dock = client_382742c0();
    return method<int(__fastcall*)(void*, void*)>(dock, GET_SET)(dock, nullptr);
}
inline void choose_set(int set) {
    void* dock = client_382742c0();
    method<void(__fastcall*)(void*, void*, int)>(dock, CHOOSE_SET)(dock, nullptr, set);
}
inline void open_ships() {
    void* dock = client_382742c0();
    method<void(__fastcall*)(void*, void*)>(dock, OPEN_SHIPS)(dock, nullptr);
}

// State of the game, by the virtual table of the engine.dll 1.69 (4273f90c).
constexpr int STATE = 2, IN_TOWN = 8, SOMETHING_OVER = 13, IN_GAME = 14;
inline bool state_is(int slot) {
    void* manager = client_3826dfa0();
    return manager && method<bool(__fastcall*)(void*, void*)>(manager, slot)(manager, nullptr);
}
inline int state() {
    void* manager = client_3826dfa0();
    return manager ? method<int(__fastcall*)(void*, void*)>(manager, STATE)(manager, nullptr) : -1;
}

}  // namespace quests
