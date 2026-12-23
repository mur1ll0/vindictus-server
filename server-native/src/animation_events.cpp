// The events of the NA that reach any animated entity of the server, and the teleport that marks a player first.
#include "../../client-native/include/bone_scale.h"
#include "../include/linkrope.h"

using server::field;
using server::method;
using rope::Vector;

SERVER(404bb190, double, __cdecl, (void* npc, void* list, bool everybody));  // The players and how far each one is; the sum
SERVER(404ba810, void, __fastcall, (void* teleporter, void*, Vector* place, Vector near_to, void* entity, float behind));
SERVER_DATA(40d176d0, Vector);           // No place
SERVER_DATA(40f85c68, Vector);           // Zero
SERVER_DATA(40d6ee68, void*);            // Random numbers
SERVER_DATA(40d6ee50, void*);            // Engine

namespace {
constexpr int RANDOM = 1, CLIENT_COMMAND_ALL = 41, PLACE = 18, ADD_STATUS_EFFECT = 224, TELEPORT = 130, MOST_PLAYERS = 64, MARKS = 32, TRIES = 10;

struct Far { void* player; float distance; };
struct List { Far* items; int room, grows, count; Far* shown; };

struct Mark { const void* teleporter; unsigned player; } marks[MARKS];  // The 1.69 teleporter has no place for it
int next_mark;

float random(float most) { return static_cast<float>(method<double(__fastcall*)(void*, void*, float, float)>(data_40d6ee68, RANDOM)(data_40d6ee68, nullptr, 0.0f, most)); }

// Any player, or none: the farther, the likelier. Those nearer than `least` or farther than `most` are out (0 is no limit).
void* choose(void* npc, bool everybody, float least, float most) {
    Far players[MOST_PLAYERS];
    List list = {players, MOST_PLAYERS, 0, 0, players};
    float all = static_cast<float>(server_404bb190(npc, &list, everybody));
    const Vector from = *method<const Vector*(__fastcall*)(void*, void*)>(npc, PLACE)(npc, nullptr);
    int left = 0;
    for (int i = 0; i < list.count; ++i) {
        const float away = rope::length(rope::flat(*method<const Vector*(__fastcall*)(void*, void*)>(players[i].player, PLACE)(players[i].player, nullptr) - from));
        if ((least > 0.0f && away < least) || (most > 0.0f && most < away)) all -= players[i].distance;
        else players[left].player = players[i].player, players[left++].distance = players[i].distance;
    }
    for (int i = 0; i < TRIES; ++i) {
        const float wanted = random(all);
        float sum = 0.0f;
        for (int p = 0; p < left; ++p)
            if ((sum += players[p].distance) >= wanted) return players[p].player;
    }
    return nullptr;
}

Mark& mark_of(const void* teleporter) {
    for (Mark& m : marks)
        if (m.teleporter == teleporter) return m;
    Mark& m = marks[next_mark];
    next_mark = (next_mark + 1) % MARKS;
    m.teleporter = teleporter;
    return m;
}
}  // namespace

// The teleport of a monster (its first field). The events of the 1.69 go to a place it chose before; these, behind a player
// who was warned by a status effect.
ORIGINAL(404bbcb0, bool, __fastcall, (void* teleporter, void*, const anim_event::Event* event));
REPLACE(404bbcb0, bool, __fastcall, (void* teleporter, void*, const anim_event::Event* event)) {
    void* npc = field<void*>(teleporter, 0);
    if (!npc || (event->id != anim_event::MARK_PLAYER && event->id != anim_event::TELEPORT_TO_MARKED)) return original_404bbcb0(teleporter, nullptr, event);
    const anim_event::Words words(event->options);
    Mark& mark = mark_of(teleporter);
    if (event->id == anim_event::MARK_PLAYER) {
        // 1 for everybody, the least and the most distance, the status effect
        mark.player = 0xffffffff;
        if (words.count() < 4) return true;
        void* player = choose(npc, words.integer(0) == 1, words.number(1), words.number(2));
        if (!player) return true;
        mark.player = rope::handle_of(player);
        method<int(__fastcall*)(void*, void*, const char*, int, void*, int, int)>(player, ADD_STATUS_EFFECT)(player, nullptr, words.text(3), 1, npc, 0, 0);
        return true;
    }
    void* player = rope::from_handle(mark.player);
    if (!player) return true;
    Vector place;
    server_404ba810(teleporter, nullptr, &place, *method<const Vector*(__fastcall*)(void*, void*)>(player, PLACE)(player, nullptr), player, words.number(0));
    if (place.x == data_40d176d0.x && place.y == data_40d176d0.y && place.z == data_40d176d0.z) return true;
    method<void(__fastcall*)(void*, void*, const Vector*, const Vector*, const Vector*)>(npc, TELEPORT)(npc, nullptr, &place, &data_40f85c68, &data_40f85c68);
    return true;
}

ORIGINAL(400e72d0, void, __fastcall, (void* self, void*, const anim_event::Event* event));  // CBaseAnimating::HandleAnimEvent
REPLACE(400e72d0, void, __fastcall, (void* self, void*, const anim_event::Event* event)) {
    if (!event || event->id < anim_event::SCALE_BONE_ONCE || event->id > anim_event::IGNORE_STUCK_VELOCITY) {
        original_400e72d0(self, nullptr, event);
        return;
    }
    const anim_event::Words words(event->options);
    if (event->id == anim_event::IGNORE_STUCK_VELOCITY) {
        // While it is on, a player held against a monster is not pushed away. It is a variable of the clients.
        if (words.count()) method<void(__cdecl*)(void*, const char*, ...)>(data_40d6ee50, CLIENT_COMMAND_ALL)(data_40d6ee50, "force_ignore_stuck_solve_velocity %d", words.integer(0));
    } else if (event->id <= anim_event::SCALE_BONE_RESET) {
        bone_scale::event(self, event->id, words);
    }
}
