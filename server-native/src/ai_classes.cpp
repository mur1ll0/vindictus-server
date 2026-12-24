// The classes of the AI (what a monster answers in its virtual 58): the 1.69 knows 108 (0 to 0x6b) and the NA 178. Our monsters
// of the NA answer the number they have there (Morbus 0x6c, the worm 0x6f, Death Freeze 0x75, Aes Sidhe 0x77 and 0x78, Arcana
// 0x79, Rupacitus 0x7e), so the table of how each class sees the others has the size of the NA one (1804567c0, 1806001d0):
// with the one of the 1.69 the worm read past its end as soon as it looked for an enemy.
#include "../include/server169.h"

namespace {
constexpr int CLASSES = 0xb2, OF_THE_1_69 = 0x6c;
constexpr int HATES = 1, LIKES = 3, IGNORES = 4;
constexpr int PLAYERS = 3, MONSTERS = 1;
struct Relationship { unsigned entity; int kind, disposition, priority; };
}  // namespace

SERVER(401d3930, void*, __cdecl, (unsigned bytes));
SERVER(401d39b0, void, __cdecl, (void* memory));
SERVER(4068fa90, int, __cdecl, (int kind));                                // The side of a class of the 1.69
SERVER(400eb070, void, __cdecl, (int kind, int other, int disposition, int priority));
SERVER_DATA(40d21114, Relationship**);

namespace {
// 1806011a0: besides the ones the 1.69 has, 0x7a and 0x82 are on the side of the players.
bool with_the_players(int kind) { return kind == 1 || kind == 2 || kind == 5 || kind == 6 || kind == 4; }
bool beside_the_players(int kind) { return kind == 3 || kind == 0x46 || kind == 0x7a || kind == 0x82; }
int side(int kind) {
    if (kind < OF_THE_1_69) return server_4068fa90(kind);
    return beside_the_players(kind) ? PLAYERS : MONSTERS;
}
int sees(int kind, int other) {  // 4068fb10
    if (kind == other) return LIKES;
    switch (side(kind)) {
        case MONSTERS: return with_the_players(other) ? HATES : IGNORES;
        case PLAYERS: return with_the_players(other) || beside_the_players(other) ? LIKES : other == 0 || other == 8 ? IGNORES : HATES;
        default: return IGNORES;
    }
}
}  // namespace

REPLACE(400ee030, void, __cdecl, (void)) {
    if (data_40d21114) return;
    data_40d21114 = static_cast<Relationship**>(server_401d3930(CLASSES * sizeof(Relationship*)));
    for (int i = 0; i < CLASSES; ++i) {
        auto* row = static_cast<Relationship*>(server_401d3930(CLASSES * sizeof(Relationship)));
        if (row)
            for (int j = 0; j < CLASSES; ++j) row[j].entity = 0xffffffff;
        data_40d21114[i] = row;
    }
}

// CCleanupDefaultRelationShips: the table goes with the map.
REPLACE(400ef960, void, __fastcall, (void*, void*)) {
    if (!data_40d21114) return;
    for (int i = 0; i < CLASSES; ++i) server_401d39b0(data_40d21114[i]);
    server_401d39b0(data_40d21114);
    data_40d21114 = nullptr;
}

// CHeroesGameRules: how each class sees each other one.
REPLACE(4068fb10, void, __fastcall, (void*, void*)) {
    replace_400ee030();
    for (int kind = 0; kind < CLASSES; ++kind)
        for (int other = 0; other < CLASSES; ++other) server_400eb070(kind, other, sees(kind, other), 0);
}
