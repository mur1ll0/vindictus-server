// Numbers and tables of the rope hook (weapon_linkrope) that client.dll and server.dll must agree on.
#pragma once
#include "client169.h"
#include "condition_sets.h"

namespace rope {

// Conditions the action tables test (COND_*). The 1.69 ends at 0x47 and keeps 96 bits.
constexpr int COND_ACTIVATED = 0x48, COND_DIRECT_ACTIVATED = 0x49, COND_COUNT = 0x4a;
constexpr int COND_HOOKSHOT_FAMILY = 0x1c, COND_NO_SUBWEAPON = 0x23;
// Conditions an animation raises (As_Cond_*). The set of the 1.69 is full, so these are past it (condition_sets.h).
constexpr int AS_CONTINUE = conditions::SUBWEAPON_USE_CONTINUE, AS_CANCEL = conditions::SUBWEAPON_USE_CANCEL, AS_FIRE = conditions::ROPE_FIRE;

struct ByName { const char* name; int id; };
struct ById { int id; const char* name; };

constexpr ByName CONDITIONS[] = {
    {"COND_LINKROPE_ACTIVATED", COND_ACTIVATED},
    {"COND_LINKROPE_DIRECT_ACTIVATED", COND_DIRECT_ACTIVATED},
};
constexpr ByName ANIMATION_CONDITIONS[] = {
    {"As_Cond_Subweapon_Use_Continue", AS_CONTINUE},
    {"As_Cond_Subweapon_Use_Cancel", AS_CANCEL},
    {"As_Cond_Rope_Fire", AS_FIRE},
};

struct Mask {
    unsigned word[3];
    bool has(int bit) const { return word[bit >> 5] >> (bit & 31) & 1; }
    void set(int bit, bool value) {
        if (value) word[bit >> 5] |= 1u << (bit & 31);
        else word[bit >> 5] &= ~(1u << (bit & 31));
    }
};
static_assert(sizeof(Mask) == 12);

struct Masks {  // CUtlVector: for each condition, the ones it turns off when it takes over.
    Mask* data;
    int allocated, grow_by, count;
    Mask* elements;
};
static_assert(sizeof(Masks) == 20);

// In the NA tables the two conditions of the rope behave as the ones of the other secondary weapons in every group.
// The 1.69 forgets the group of 0x39 (no rule), so it registers one less than it has room for and the last stays empty.
inline void extend(Masks* masks, void(__fastcall* grow)(Masks*, void*, int)) {
    if (masks->count != COND_ACTIVATED - 1) return;
    if (masks->allocated < COND_COUNT) grow(masks, nullptr, COND_COUNT - masks->allocated);
    masks->elements = masks->data;
    for (int i = 0; i < COND_ACTIVATED; ++i) {
        const bool secondary = i >= COND_HOOKSHOT_FAMILY && i <= COND_NO_SUBWEAPON;
        const bool off = secondary || masks->data[i].has(COND_HOOKSHOT_FAMILY);
        masks->data[i].set(COND_ACTIVATED, off);
        masks->data[i].set(COND_DIRECT_ACTIVATED, off);
    }
    for (int i = COND_ACTIVATED; i < COND_COUNT; ++i) {
        masks->data[i] = masks->data[COND_HOOKSHOT_FAMILY];
        masks->data[i].set(COND_HOOKSHOT_FAMILY, true);
        masks->data[i].set(i, false);
    }
    masks->count = COND_COUNT;
}

}  // namespace rope
