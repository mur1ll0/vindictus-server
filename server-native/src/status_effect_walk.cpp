// A status effect may take its own group away while the game is telling it something: arcana_infighter does, when its strong
// attack lands (NA 180816b50, our arcana_effects.cpp). The NA walks the effects of a group between two pointers it read before
// (180ade6f0), so nothing of the group is read after that. The 1.69 reads the count and the list of the group again at every
// step (404f8050): the memory was already given back, and the game closed there as the blow of the Arcana landed. These are
// the three walks of that shape; each stops when its group goes away.
#include "../include/server169.h"

namespace {
constexpr unsigned EFFECTS = 0x58, COUNT = 0x64;
constexpr int DEEPEST = 8;
struct Walk { const void* group; bool gone; } walks[DEEPEST];
int depth;

template <int Slot>
void walk(void* group, void* first, void* second) {
    Walk alone = {group, false};
    Walk& here = depth < DEEPEST ? walks[depth] : alone;
    here = alone;
    ++depth;
    for (int i = 0; !here.gone && i < server::field<int>(group, COUNT); ++i) {
        void* effect = server::field<void**>(group, EFFECTS)[i];
        if (effect) server::method<void(__fastcall*)(void*, void*, void*, void*)>(effect, Slot)(effect, nullptr, first, second);
    }
    --depth;
}
}  // namespace

REPLACE(404f8050, void, __fastcall, (void* group, void*, void* damage, void* target)) { walk<4>(group, damage, target); }  // Its blow landed
REPLACE(404f80d0, void, __fastcall, (void* group, void*, void* first, void* second)) { walk<5>(group, first, second); }
REPLACE(404f8090, void, __fastcall, (void* group, void*, void* first, void* second)) { walk<6>(group, first, second); }

// The end of a group.
ORIGINAL(404f9700, void, __fastcall, (void* group, void*));
REPLACE(404f9700, void, __fastcall, (void* group, void*)) {
    for (int i = 0; i < depth && i < DEEPEST; ++i)
        if (walks[i].group == group) walks[i].gone = true;
    original_404f9700(group, nullptr);
}
