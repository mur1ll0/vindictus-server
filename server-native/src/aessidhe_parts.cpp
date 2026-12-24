// The laser beams and the storm of the Aes Sidhe and of what she calls (NA 1802f3f80 to 1802f5c20 and 180802000 to 180803790).
#include "../include/aessidhe.h"

namespace {
using namespace npc;
using namespace aessidhe;
using server::field;

SERVER(401d3890, void*, __cdecl, (unsigned bytes));
SERVER(401d3910, void, __cdecl, (void* memory));
SERVER(402b2730, void*, __fastcall, (void* beam, void*, void* owner, const char* action));  // Constructor
SERVER(402b2840, void, __fastcall, (void* beam, void*));                                     // Destructor
SERVER(402b2030, void, __fastcall, (void* beam, void*, const char* model));
SERVER(402b2050, void, __fastcall, (void* beam, void*, const char* effect));
SERVER(402b2060, void, __fastcall, (void* beam, void*, const char* attachment));
SERVER(402b2690, void, __fastcall, (void* beam, void*, int));                                // Fires
SERVER(402b26e0, void, __fastcall, (void* beam, void*));                                     // Stops
SERVER(402b3210, void, __fastcall, (void* beam, void*));                                     // Thinks
SERVER(408bcec0, void, __fastcall, (void* text, void*, const char* to));
SERVER(400d44a0, int, __fastcall, (void* entity, void*, const char* attachment));
SERVER(400cfce0, bool, __fastcall, (void* entity, void*, int attachment, Vector* position, Vector* angles));
SERVER(400d3ca0, int, __fastcall, (void* entity, void*, const char* bone));
SERVER(400d3cc0, void, __fastcall, (void* entity, void*, int bone, Vector* position, Vector* angles));
SERVER(405380a0, void*, __fastcall, (void* player, void*));                                  // State of the actions
SERVER(407e3330, void*, __fastcall, (void* state, void*));                                   // Action now
SERVER(407e3240, const char*, __fastcall, (void* action, void*));                            // Its name
SERVER(407ef540, bool, __fastcall, (void* state, void*, const char* action, int, bool));
SERVER(405511d0, void, __fastcall, (void* player, void*, bool on));                          // The player does not answer to the keys
SERVER(407214a0, void, __fastcall, (void* player, void*, const Vector* angles));             // Turns the eyes of the player
SERVER(408efad0, void, __cdecl, (const Vector* direction, Vector* angles));
SERVER(40116850, void, __fastcall, (void* entity, void*, const Vector* speed));
SERVER(40994755, int, __cdecl, (const char* a, const char* b));

constexpr unsigned BEAM_SIZE = 0x9c, BEAM_ENTITY = 0x54, BEAM_ON = 0x5c;
constexpr int UNTOUCHABLE = 387;
constexpr const char* DUST = "effects/player/sprint_run_sanddust.efx";
constexpr float DUST_EVERY = 0.5f;

bool is_on(const Beam* beam) { return beam && field<char>(const_cast<Beam*>(beam), BEAM_ON) != 0; }

void set_width(Beam* beam, float radius) {
    if (void* entity = rope::from_handle(field<unsigned>(beam, BEAM_ENTITY))) set_hull(entity, radius);
}

void let_go(void* player) {
    server_405511d0(player, nullptr, false);
    rope::command(player, "cl_predict 1");
}
void act(void* player, const char* action) {
    void* state = server_405380a0(player, nullptr);
    void* now_in = state ? server_407e3330(state, nullptr) : nullptr;
    const char* name = now_in ? server_407e3240(now_in, nullptr) : nullptr;
    if (name && server_40994755(name, action)) server_407ef540(state, nullptr, action, 0, false);
}
bool is_acting(void* player, const char* action) {
    void* state = server_405380a0(player, nullptr);
    void* now_in = state ? server_407e3330(state, nullptr) : nullptr;
    const char* name = now_in ? server_407e3240(now_in, nullptr) : nullptr;
    return name && !server_40994755(name, action);
}
void face(void* player, const Vector& to) {
    Vector angles;
    const Vector way = rope::unit(rope::flat(to - rope::origin(player)));
    server_408efad0(&way, &angles);
    server_407214a0(player, nullptr, &angles);
}
int place_of(const Storm* storm, unsigned player) {
    for (int i = 0; i < storm->count; ++i)
        if (storm->pulled[i] == player) return i;
    return -1;
}
}  // namespace

void aessidhe::make(Beams* beams, void* owner, int count, float radius) {
    beams->count = 0;
    beams->radius = radius;
    beams->firing = false;
    for (int i = 0; i < count; ++i) {
        void* beam = server_401d3890(BEAM_SIZE);
        if (beam) beams->list[beams->count++] = static_cast<Beam*>(server_402b2730(beam, nullptr, owner, ""));
    }
}

void aessidhe::fire(Beams* beams, const anim_event::Words& words) {
    if (words.count() < 4) return;
    const int which = words.count() > 4 ? words.integer(4) : 0;
    if (which < 0 || which >= beams->count || is_on(beams->list[which])) return;
    Beam* beam = beams->list[which];
    server_408bcec0(beam, nullptr, words.text(0));
    server_402b2030(beam, nullptr, words.text(1));
    server_402b2060(beam, nullptr, words.text(2));
    server_402b2050(beam, nullptr, words.text(3));
    server_402b2690(beam, nullptr, 0);
    set_width(beam, words.count() > 5 ? words.number(5) : beams->radius);
    beams->firing = true;
}

void aessidhe::stop(Beams* beams) {
    if (!beams->firing) return;
    for (int i = 0; i < beams->count; ++i)
        if (is_on(beams->list[i])) server_402b26e0(beams->list[i], nullptr);
    beams->firing = false;
}

void aessidhe::trace(Beams* beams) {
    if (!beams->firing) return;
    for (int i = 0; i < beams->count; ++i)
        if (is_on(beams->list[i])) server_402b3210(beams->list[i], nullptr);
}

void aessidhe::free(Beams* beams) {
    for (int i = 0; i < beams->count; ++i) {
        server_402b2840(beams->list[i], nullptr);
        server_401d3910(beams->list[i]);
    }
    beams->count = 0;
    beams->firing = false;
}

void aessidhe::clear(Storm* storm) { *storm = {}; }

void aessidhe::start(Storm* storm, void* owner, const anim_event::Words& words) {
    if (words.count() != 5) return;
    unsigned at = 0;
    for (const char* text = words.text(0); text[at] && at + 1 < sizeof(storm->action); ++at) storm->action[at] = text[at];
    storm->action[at] = 0;
    storm->center = rope::origin(owner);
    Vector angles;
    const int attachment = server_400d44a0(owner, nullptr, words.text(1));
    if (attachment > 0) {
        server_400cfce0(owner, nullptr, attachment, &storm->center, &angles);
    } else {
        const int bone = server_400d3ca0(owner, nullptr, words.text(1));
        if (bone != -1) server_400d3cc0(owner, nullptr, bone, &storm->center, &angles);
    }
    storm->radius = words.number(2);
    storm->speed = words.number(3);
    storm->on = true;
    if (words.integer(4) == 1) return;  // Goes on until the event that ends it
    pull(storm);
    stop(storm);
}

void aessidhe::pull(Storm* storm) {
    if (!storm->on) return;
    for (int i = 1; i <= most_players(); ++i) {
        void* player = player_at(i);
        if (!player) continue;
        const unsigned handle = rope::handle_of(player);
        const Vector way = rope::flat(rope::origin(player) - storm->center);
        const int inside = place_of(storm, handle);
        if (rope::length(way) >= storm->radius) {
            if (inside == -1) continue;
            let_go(player);
            storm->pulled[inside] = storm->pulled[--storm->count];
            if (is_acting(player, storm->action)) act(player, "BattleIdle");
            continue;
        }
        if (is_dead(player) || ask<bool>(player, UNTOUCHABLE, 2)) continue;
        if (inside == -1) {
            if (storm->count < PULLED) storm->pulled[storm->count++] = handle;
            server_405511d0(player, nullptr, true);
            rope::command(player, "cl_predict 0");
        }
        if (storm->next_dust < now()) {
            storm->next_dust = now() + DUST_EVERY;
            server_400d26d0(player, 1, DUST, "", "");
        }
        act(player, storm->action);
        face(player, storm->center);
        const Vector push = rope::unit(way) * storm->speed;  // A negative speed pulls
        server_40116850(player, nullptr, &push);
    }
}

void aessidhe::stop(Storm* storm) {
    if (!storm->on) return;
    storm->on = false;
    for (int i = 1; i <= most_players(); ++i) {
        void* player = player_at(i);
        if (!player) continue;
        if (is_acting(player, storm->action)) act(player, "BattleIdle");
        let_go(player);
    }
    storm->count = 0;
}
