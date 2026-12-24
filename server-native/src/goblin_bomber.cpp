// The goblin of the NA that lays bombs and sets them off (CNPC_Goblin 1808ce340 and 1808ce1e0, variations wild_bomber and
// wild_bomber_low): it keeps the bombs it lays, the ones of the type generic_linked_bomb of projectile.txt.
#include "../include/npc169.h"
#include "../../client-native/include/anim_events.h"

SERVER(40994755, int, __cdecl, (const char* one, const char* other));  // Compares, whatever the case
SERVER(403e0680, void, __fastcall, (void* self, void*, void* damage));  // CHeroes_AI_BaseActor: killed
SERVER(408bccb0, const char*, __fastcall, (void* text, void*));
SERVER_DATA(40cf35c0, int);                                             // The last event of CNPC_Goblin

namespace {
using namespace npc;

constexpr int CREATE_PROJECTILE = 0x7b, LINKED_BOOM = 329, GOBLINS = 32, MOST_BOMBS = 32;
constexpr unsigned VARIATION = 0x1764, PROJECTILE = 0xb5c, ROW = 0x6e4, TYPE = 0x24;
int on_check, on_trigger;
constexpr Number EVENTS[] = {{"AE_GOBLIN_BOMB_CHECK", &on_check}, {"AE_GOBLIN_BOMB_TRIGGER", &on_trigger}};

// The goblin of the 1.69 has no place for them.
struct Laid { unsigned goblin; unsigned bombs[MOST_BOMBS]; int count; } laid[GOBLINS];
int next_goblin;

bool is_bomber(void* self) {
    const char* variation = &field<char>(self, VARIATION);
    return !server_40994755(variation, "wild_bomber") || !server_40994755(variation, "wild_bomber_low");
}
Laid* bombs_of(void* self) {
    for (Laid& l : laid)
        if (l.count && l.goblin == rope::handle_of(self)) return &l;
    return nullptr;
}
void keep(void* self, unsigned bomb) {
    Laid* mine = bombs_of(self);
    if (!mine) {
        mine = &laid[next_goblin];
        next_goblin = (next_goblin + 1) % GOBLINS;
        mine->goblin = rope::handle_of(self), mine->count = 0;
    }
    for (int i = 0; i < mine->count; ++i)  // The place of one that is no more
        if (!rope::from_handle(mine->bombs[i])) return void(mine->bombs[i] = bomb);
    if (mine->count < MOST_BOMBS) mine->bombs[mine->count++] = bomb;
}
bool has_bomb(void* self) {
    const Laid* mine = bombs_of(self);
    for (int i = 0; mine && i < mine->count; ++i)
        if (rope::from_handle(mine->bombs[i])) return true;
    return false;
}
void set_off(void* self) {
    Laid* mine = bombs_of(self);
    if (!mine) return;
    const Laid all = *mine;
    mine->count = 0;
    for (int i = 0; i < all.count; ++i)
        if (void* bomb = rope::from_handle(all.bombs[i])) ask(bomb, LINKED_BOOM);
}
}  // namespace

// The names of CNPC_Goblin, for each map.
ORIGINAL(40457110, void, __cdecl, (void));
REPLACE(40457110, void, __cdecl, (void)) {
    original_40457110();
    for (const Number& e : EVENTS) server_40071a30(e.name, *e.id = data_40cf35c0 = server_401683e0(e.name));
}

// Virtual 264 of CNPC_Goblin, which has the one of the base.
SLOT(40b45934, void, __fastcall, (void* self, void*, const anim_event::Event* event)) {
    if (!event) return;
    if (is_bomber(self)) {
        if (event->id == CREATE_PROJECTILE) {
            server_403d7a90(self, nullptr, event);
            const unsigned made = field<unsigned>(self, PROJECTILE);
            void* bomb = rope::from_handle(made);
            void* row = bomb ? field<void*>(bomb, ROW) : nullptr;
            if (row && !server_40994755(server_408bccb0(static_cast<unsigned char*>(row) + TYPE, nullptr), "generic_linked_bomb")) keep(self, made);
            return;
        }
        if (event->id == on_trigger) return set_off(self);
        if (event->id == on_check) {
            if (has_bomb(self)) return;
            ask(self, TASK_FAILED, "no bomb");  // And the action ends
        }
    }
    server_403d7a90(self, nullptr, event);
}

// Virtual 75: its death sets them off.
SLOT(40b45640, void, __fastcall, (void* self, void*, void* damage)) {
    if (is_bomber(self)) set_off(self);
    server_403e0680(self, nullptr, damage);
}
