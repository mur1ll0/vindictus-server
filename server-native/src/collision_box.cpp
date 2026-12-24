// The box of a monster by its variation: collision_bbox_min and collision_bbox_max of npc_variations.txt in the NA (1805b9410,
// 1805b9340 and 180570a80), instead of the one of its hull. Rupacitus is the one that has it: 340 by 500, 190 high. The third key,
// collision_bbox_offset (1805b94e0), only makes bbox_offset count there; in the 1.69 bbox_offset counts by itself (40135870).
#include "../include/npc169.h"
#include "../../client-native/include/anim_events.h"

SERVER(403e4b90, void, __fastcall, (void* keys, void*, const char* key, void* handler));  // Adds a key
SERVER(402f84e0, void, __cdecl, (void* entity, const rope::Vector* low, const rope::Vector* high));   // UTIL_SetSize

namespace {
using namespace npc;

constexpr int LOW = 1, HIGH = 2, BOXES = 32;
constexpr unsigned KEYS_NPC = 0x1c, COLLISION = 0x104;

// The monster of the 1.69 has no place for it.
struct Box { unsigned npc; bool has_low, has_high; Vector low, high; } boxes[BOXES];
int next_box;
void* preparing;

Box* box_of(void* self) {
    for (Box& b : boxes)
        if ((b.has_low || b.has_high) && b.npc == rope::handle_of(self)) return &b;
    return nullptr;
}
void keep(void* self, const char* text, bool Box::*has, Vector Box::*what) {
    const anim_event::Words words(text);
    const Vector value = {words.number(0), words.number(1), words.number(2)};
    const bool any = value.x != 0.0f || value.y != 0.0f || value.z != 0.0f;
    Box* box = box_of(self);
    if (!box) {
        if (!any) return;
        box = &boxes[next_box];
        next_box = (next_box + 1) % BOXES;
        *box = {}, box->npc = rope::handle_of(self);
    }
    box->*what = value;
    if (any) box->*has = true;
}
void __fastcall on_low(void* keys, void*, const char* text) { keep(field<void*>(keys, KEYS_NPC), text, &Box::has_low, &Box::low); }
void __fastcall on_high(void* keys, void*, const char* text) { keep(field<void*>(keys, KEYS_NPC), text, &Box::has_high, &Box::high); }
}  // namespace

ORIGINAL(403e4ed0, void*, __fastcall, (void* keys, void*));  // The keys of a variation
REPLACE(403e4ed0, void*, __fastcall, (void* keys, void*)) {
    void* made = original_403e4ed0(keys, nullptr);
    server_403e4b90(keys, nullptr, "collision_bbox_min", reinterpret_cast<void*>(on_low));
    server_403e4b90(keys, nullptr, "collision_bbox_max", reinterpret_cast<void*>(on_high));
    return made;
}

ORIGINAL(4002a790, void, __fastcall, (void* self, void*, bool force));  // Takes the size of the hull
REPLACE(4002a790, void, __fastcall, (void* self, void*, bool force)) {
    original_4002a790(self, nullptr, force);
    if (!preparing || preparing != self) return;
    preparing = nullptr;
    const Box* box = box_of(self);
    if (!box) return;
    void* collision = static_cast<unsigned char*>(self) + COLLISION;
    if (box->has_high) server_402f84e0(self, ask<const Vector*>(collision, LOW), &box->high);
    if (box->has_low) server_402f84e0(self, &box->low, ask<const Vector*>(collision, HIGH));
}

// Virtual 820 of CHeroes_AI_BaseActor: prepares the monster. The size is the second thing it does.
ORIGINAL(403db3a0, void, __fastcall, (void* self, void*));
REPLACE(403db3a0, void, __fastcall, (void* self, void*)) {
    preparing = self;
    original_403db3a0(self, nullptr);
    preparing = nullptr;
}
