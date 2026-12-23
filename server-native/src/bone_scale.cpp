// The bones of AE_SCALE_BONE_* on the server, where the size of a bone and its reach decide who a blow touches
// (NA 1801cff60, 180442610 and 1801ba560).
#include "server169.h"
#include "../../client-native/include/bone_scale.h"

using namespace bone_scale;
using server::field;

SERVER(400d3ca0, int, __fastcall, (void* entity, void*, const char* bone));                       // LookupBone
SERVER(408f51b0, void, __cdecl, (const float* turn, const float* place, float* matrix));          // QuaternionMatrix
SERVER(408ef1a0, void, __cdecl, (const float* parent, const float* local, float* matrix));        // ConcatTransforms
SERVER(40384280, const int*, __fastcall, (void* model, void*, int bone));                         // Bone of the model
SERVER_DATA(40d6ee48, unsigned char*);                                                            // Global variables

namespace {
Running running;
constexpr unsigned TIME = 0x0c, COUNT = 0x9c, PARENT = 4, FLAGS = 0xa0;
constexpr int HANDLE = 2, MATRIX = 12;

int handle_of(void* entity) { return *server::method<const int*(__fastcall*)(void*, void*)>(entity, HANDLE)(entity, nullptr); }
float now() { return field<float>(data_40d6ee48, TIME); }
int parent_of(void* model, int bone) { return *reinterpret_cast<const int*>(reinterpret_cast<const char*>(server_40384280(model, nullptr, bone)) + PARENT); }

void stretch(float* matrix, const float (&size)[3]) {
    for (int row = 0; row < 3; ++row)
        for (int column = 0; column < 3; ++column) matrix[row * 4 + column] *= size[column];
}
}  // namespace

namespace bone_scale {
void event(void* self, int event, const anim_event::Words& words) {
    running.take(self, handle_of(self), server_400d3ca0(self, nullptr, words.text(0)), event, words, now());
}
}  // namespace bone_scale

// Builds the bones: all of them, or `only` and the ones it hangs from. Those that hang from a stretched one are placed again.
ORIGINAL(400d4200, void, __fastcall, (void* self, void*, void* model, const float* angles, const float* origin, const float* places, const float* turns, int only,
                                      float* bones, unsigned mask, const float* size));
REPLACE(400d4200, void, __fastcall, (void* self, void*, void* model, const float* angles, const float* origin, const float* places, const float* turns, int only,
                                     float* bones, unsigned mask, const float* size)) {
    original_400d4200(self, nullptr, model, angles, origin, places, turns, only, bones, mask, size);
    if (!running.count()) return;
    const Scale* scaled[Running::MOST_BONES] = {};
    int handle = 0;
    bool any = false;
    for (int i = running.count() - 1; i >= 0; --i) {
        const Scale& s = running[i];
        if (s.owner != self) continue;
        if (!handle) handle = handle_of(self);
        if (s.handle != handle || (s.idle() && s.over(now()))) {
            running.drop(i);
            for (const Scale*& moved : scaled)
                if (moved == &running[running.count()]) moved = &running[i];
            continue;
        }
        scaled[s.bone] = &s, any = true;
    }
    if (!any) return;
    const int all = field<int>(field<void*>(model, 0), COUNT), count = all < Running::MOST_BONES ? all : Running::MOST_BONES;
    bool wanted[Running::MOST_BONES] = {}, moved[Running::MOST_BONES] = {};
    if (only >= 0 && only < count) {
        for (int bone = only; bone >= 0; bone = parent_of(model, bone)) wanted[bone] = true;
    } else {
        for (int bone = 0; bone < count; ++bone) wanted[bone] = true;
    }
    for (int bone = 0; bone < count; ++bone) {  // A bone always comes after the one it hangs from.
        const int parent = parent_of(model, bone);
        const bool pulled = parent >= 0 && parent < count && moved[parent];
        if (!wanted[bone] || (!pulled && !scaled[bone])) continue;
        const int flags = *reinterpret_cast<const int*>(reinterpret_cast<const char*>(server_40384280(model, nullptr, bone)) + FLAGS);
        if (!(static_cast<unsigned>(flags) & mask)) continue;
        float* matrix = bones + bone * MATRIX;
        moved[bone] = true;
        if (pulled) {
            float local[MATRIX];
            server_408f51b0(turns + bone * 4, places + bone * 3, local);
            server_408ef1a0(bones + parent * MATRIX, local, matrix);
        }
        if (!scaled[bone]) continue;
        float change[3];
        scaled[bone]->at(now(), change);
        if (parent >= 0 && parent < count && scaled[parent] && scaled[parent]->only) {
            float above[3];
            scaled[parent]->at(now(), above);
            for (int i = 0; i < 3; ++i) change[i] /= above[i];
        }
        stretch(matrix, change);
    }
}

// Middle and half size of the box of a blow
constexpr unsigned ATTACKER = 0x18, WHO = 0x20, BONE = 0x9c, STRETCH = 0xc4;
ORIGINAL(4089d2d0, void, __fastcall, (void* blow, void*, float* middle, float* half));
REPLACE(4089d2d0, void, __fastcall, (void* blow, void*, float* middle, float* half)) {
    float reach = 1.0f;
    if (running.count() && field<void*>(blow, ATTACKER)) {
        if (void* who = field<void*>(field<void*>(blow, ATTACKER), WHO))
            if (const Scale* s = running.find(who, handle_of(who), field<int>(blow, BONE))) reach = s->reach;
    }
    float* sizes = &field<float>(blow, STRETCH);
    const float kept[3] = {sizes[0], sizes[1], sizes[2]};
    for (int i = 0; i < 3; ++i) sizes[i] = kept[i] * reach;
    original_4089d2d0(blow, nullptr, middle, half);
    for (int i = 0; i < 3; ++i) sizes[i] = kept[i];
}
