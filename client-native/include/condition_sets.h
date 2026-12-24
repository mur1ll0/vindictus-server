// Conditions an animation raises (As_Cond_*) past the 128 a set of the 1.69 holds, for client.dll and server.dll.
//
// The 1.69 registers 121 names (0 to 0x78) and keeps them in four words. The Delia and the Miri took the seven numbers that were
// left (121 to 127, scripts/client/patch_class_routing.py), so the set is full: a name the NA adds after them gets a number from
// 128 on, and its bit is kept here, beside the set it belongs to (by the address of the set). Every function of the 1.69 that
// raises, lowers or tests a condition by its number asks here for those (condition_sets.cpp of each DLL) and goes on as it was
// for the others, the bound the chain wrote in it included.
#pragma once

namespace conditions {

constexpr int IN_THE_SET = 128, BEYOND = 64;

// Numbers the two DLLs and the action tables share. rope_conditions.h and arcana.h name them.
constexpr int FIRST = IN_THE_SET;
constexpr int SUBWEAPON_USE_CONTINUE = FIRST, SUBWEAPON_USE_CANCEL = FIRST + 1, ROPE_FIRE = FIRST + 2, ONLY_KICK = FIRST + 3,
              DO_NOT_ADJUST_MOVE_ANGLE_TO_CAM = FIRST + 4;

inline bool beyond(int condition) { return condition >= IN_THE_SET && condition < IN_THE_SET + BEYOND; }

// A set only has a place here while one of its conditions past 128 is up.
class Sets {
    static constexpr int ROOM = 128;
    const void* owner[ROOM] = {};
    unsigned bits[ROOM][BEYOND / 32] = {};

    int place(const void* set) const {
        for (int i = 0; i < ROOM; ++i)
            if (owner[i] == set) return i;
        return -1;
    }

public:
    bool has(const void* set, int condition) const {
        const int at = set ? place(set) : -1;
        condition -= IN_THE_SET;
        return at >= 0 && (bits[at][condition >> 5] >> (condition & 31) & 1);
    }
    void raise(const void* set, int condition) {
        if (!set) return;
        int at = place(set);
        if (at < 0 && (at = place(nullptr)) < 0) return;
        if (!owner[at]) {
            owner[at] = set;
            for (unsigned& word : bits[at]) word = 0;
        }
        condition -= IN_THE_SET;
        bits[at][condition >> 5] |= 1u << (condition & 31);
    }
    void lower(const void* set, int condition) {
        const int at = set ? place(set) : -1;
        if (at < 0) return;
        condition -= IN_THE_SET;
        bits[at][condition >> 5] &= ~(1u << (condition & 31));
        for (unsigned word : bits[at])
            if (word) return;
        owner[at] = nullptr;
    }
    void forget(const void* set) {
        const int at = set ? place(set) : -1;
        if (at >= 0) owner[at] = nullptr;
    }
};

}  // namespace conditions
