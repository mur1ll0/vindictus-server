// Damage of a monster to every enemy around a place, with one of its attacks.
#pragma once
#include "npc169.h"

namespace blast {

using rope::Vector;

SERVER(402cad40, void*, __fastcall, (void* damage, void*, void* by, void* from, const Vector* force, const Vector* at, float amount, int type));
SERVER(402c98b0, void, __fastcall, (void* damage, void*, const char* attack));
SERVER(4003d580, void, __fastcall, (void* damage, void*));                                    // Destructor
SERVER(400f61a0, void*, __fastcall, (void* rules, void*));                                    // Of the damage around a place
SERVER(400f6270, void, __fastcall, (void* rules, void*));
SERVER(40767820, void*, __cdecl, (int* counts, void* damage, const Vector* center, float radius, void* from, void* rules, void* spared, unsigned mask));
SERVER_DATA(40f85c68, Vector);                                                                // Zero

constexpr int DAMAGE_SIZE = 0x140;

struct Kind {
    bool weaker_far;  // Loses force with the distance; if not, it reaches all alike
    int type;
    unsigned solid;
};
constexpr Kind EVEN = {false, 0, 0x80002080};

inline void around(void* self, const Vector* center, float radius, const char* attack, const Kind& kind = EVEN) {
    constexpr unsigned REACHES_ALL = 0x81;
    alignas(8) unsigned char damage[DAMAGE_SIZE], rules[0x40];
    server_400f61a0(rules, nullptr);
    const bool WHO[] = {false, false, true, true, kind.weaker_far, kind.weaker_far, false, false, false, false, true, !kind.weaker_far};  // Enemies only
    for (unsigned i = 0; i < sizeof(WHO); ++i) server::field<bool>(rules, i) = WHO[i];
    server::field<bool>(rules, 0x29) = true;
    server_402cad40(damage, nullptr, self, self, &data_40f85c68, center, 1.0f, kind.type);
    server_402c98b0(damage, nullptr, attack);
    server::field<bool>(damage, REACHES_ALL) = !kind.weaker_far;
    int counts[5];
    server_40767820(counts, damage, center, radius, self, rules, self, kind.solid);
    server_4003d580(damage, nullptr);
    server_400f6270(rules, nullptr);
}

}  // namespace blast
