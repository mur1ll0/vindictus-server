// Events of the animation that every monster of the NA answers to (CHeroes_AI_BaseActor 1805783f0) and the 1.69 does not know,
// first used by the monsters of S3 EP8.
#include "../include/npc169.h"
#include "../../client-native/include/anim_events.h"

namespace {
using namespace npc;

SERVER(40719aa0, bool, __cdecl, (void* one, void* other));  // Enemies
SERVER_DATA(40d1ba8c, void*);                                // The monsters: {list, ?, ?, how many}
SERVER_DATA(40d1ba98, int);

int on_add_accum, on_attach_cam, on_detach_cam, on_attach_fov;
constexpr Number EVENTS[] = {
    {"AE_ADD_ACCUM_STATUS_EFFECT", &on_add_accum}, {"AE_NPC_ATTACH_CAM", &on_attach_cam}, {"AE_NPC_DETACH_CAM", &on_detach_cam},
    {"AE_NPC_SET_ATTACH_FOV", &on_attach_fov},
};

// One level more of a status effect, up to a most (18046ee40). Only a player answers which level it has: for a monster the NA
// asks the one of CBaseEntity (virtual 246, 180474db0), always -1, and so adds the level 0, that no row of status_effect.txt has.
void accumulate(void* target, const char* name, void* by, int most) {
    constexpr int ADD = 224, FIND = 226, ANY = -1;
    int level = 1;
    if (ask<int>(target, FIND, name, ANY) >= 0) {
        if (rope::is_player(target)) {
            while (level <= most && ask<int>(target, FIND, name, level) < 0) ++level;
            ++level;
        } else {
            level = 0;
        }
    }
    ask<int>(target, ADD, name, level < most ? level : most, by, 0, 0);
}

void add_accum(void* self, const anim_event::Words& words) {  // 18059b750: effect, how far, level, most, who
    enum Who { ENEMIES = 1, FRIENDS = 2 };
    if (words.count() < 4) return;
    const int who = words.count() == 5 ? words.integer(4) : ENEMIES;
    const Vector from = rope::origin(self);
    const auto reach = [&](void* target) {
        if (!target || is_dead(target)) return;
        if (who == ENEMIES && !server_40719aa0(self, target)) return;
        if (who == FRIENDS && server_40719aa0(self, target)) return;
        if (rope::length(rope::origin(target) - from) < words.number(1)) accumulate(target, words.text(0), self, words.integer(3));
    };
    for (int i = 1; i <= most_players(); ++i) reach(player_at(i));
    for (int i = 0; i < data_40d1ba98; ++i) reach(static_cast<void**>(data_40d1ba8c)[i]);
}
}  // namespace

ORIGINAL(403c6b40, void, __cdecl, (void));  // Names of the schedules, tasks and events of every monster, at each map
REPLACE(403c6b40, void, __cdecl, (void)) {
    original_403c6b40();
    for (const Number& e : EVENTS) server_40071a30(e.name, *e.id = server_401683e0(e.name));
}

ORIGINAL(403d7a90, void, __fastcall, (void* self, void*, const anim_event::Event* event));
REPLACE(403d7a90, void, __fastcall, (void* self, void*, const anim_event::Event* event)) {
    constexpr int INDEX = 20;
    constexpr unsigned EDICT = 0x178;
    const int id = event->id;
    bool ours = false;
    for (const Number& known : EVENTS) ours = ours || (*known.id && *known.id == id);
    if (!ours) return original_403d7a90(self, nullptr, event);
    const anim_event::Words words(event->options);
    if (id == on_add_accum) {
        add_accum(self, words);
    } else if (id == on_attach_cam) {
        if (words.count() < 2) return;
        tell_all("cc_camera_to_entity_attachment_on %d %s %s %d;", ask<int>(data_40d6ee50, INDEX, field<void*>(self, EDICT)), words.text(0), words.text(1), words.integer(2));
    } else if (id == on_detach_cam) {
        tell_all("cc_camera_to_entity_attachment_off %d;", words.integer(0));
    } else if (words.count()) {
        tell_all("cc_camera_to_entity_attachment_fov %f;", static_cast<double>(words.number(0)));
    }
}
