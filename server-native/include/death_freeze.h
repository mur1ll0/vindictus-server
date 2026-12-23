// CNPC_DeathFreeze of the NA server: death_freeze.cpp.
#pragma once
#include "npc169.h"

namespace death_freeze {

struct Pieces {     // The 1.69 has it too (404b93f0): what a model breaks into, written in its break_model
    void* owner;
    bool keeps_body;
    bool fades;
    unsigned char rest[2];
};
static_assert(sizeof(Pieces) == 8);

struct DeathFreeze {
    unsigned char base[npc::BASE_SIZE];
    Pieces pieces;
    unsigned shoulder;  // The weapon it carries there
    bool broken;
};

}  // namespace death_freeze
