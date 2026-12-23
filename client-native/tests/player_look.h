// Ice and stone on the body of a player, by the command of the server. Part of classes.cpp.
#pragma once

static int player_look(unsigned char* dll) {
    int wrong = 0;
    auto check = [&](bool right, const char* what) { if (!right) ++wrong, std::printf("player look: %s\n", what); };
    auto look = [&](const char* player, const char* which) { arguments = {"cc_player_look", player, which}, run(dll, "cc_player_look"); };
    static unsigned char player[0x1000], list_of_entities[0x40 * 0x10];
    auto*& entities = *reinterpret_cast<unsigned char**>(dll + 0xc8f3f4);
    auto* before = entities;
    entities = list_of_entities, *reinterpret_cast<void**>(list_of_entities + 2 * 0x10 + 4) = player;
    struct List { void** items; int room, grows, count; };
    auto* list = reinterpret_cast<List*>(player + 0x7e4);
    auto* made = reinterpret_cast<void*(__cdecl*)(unsigned)>(dll + 0xfa0c0)(0x98);
    list->items = static_cast<void**>(reinterpret_cast<void*(__cdecl*)(unsigned)>(dll + 0xfa0c0)(8)), list->room = 2, list->count = 1;
    list->items[0] = made;
    look("2", "4"), check(list->count == 2 && list->items[0] == made && list->items[1], "ice over the clothes");
    void* ice = list->count == 2 ? *static_cast<void**>(list->items[1]) : nullptr;
    look("2", "3"), check(list->count == 2 && *static_cast<void**>(list->items[1]) != ice, "stone in its place");
    look("2", "0"), look("2", "0"), check(list->count == 1 && list->items[0] == made, "as before");
    look("2", "4"), list->count = 1, look("2", "0"), check(list->count == 1 && list->items[0] == made, "other clothes in the meantime");
    look("3", "4"), look("99", "4"), look("-1", "4"), check(list->count == 1, "nobody there");
    entities = before;
    return wrong;
}
