// The bones of AE_SCALE_BONE_* on the client: the 1.69 can draw a bone in another size (what AE_FIGURE_BONE_MATRIX_ADD
// uses) but only at once; here the size follows the time before the bones are built.
#include "../include/bone_scale.h"

using namespace bone_scale;

CLIENT(380231b0, int, __fastcall, (void* entity, void*, const char* bone));                          // LookupBone
CLIENT(38762450, void, __fastcall, (void* sizes, void*, const char* bone, const float* size, bool only));
CLIENT_DATA(38c8f09c, unsigned char*);  // Global variables

namespace {
Running running;
constexpr unsigned SIZES = 0xb70, TIME = 0x0c;
constexpr int HANDLE = 2;

int handle_of(void* entity) { return *client::method<const int*(__fastcall*)(void*, void*)>(entity, HANDLE)(entity, nullptr); }
float now() { return client::field<float>(data_38c8f09c, TIME); }
}  // namespace

void bone_scale::event(void* entity, int id, const anim_event::Words& words) {
    running.take(entity, handle_of(entity), client_380231b0(entity, nullptr, words.text(0)), id, words, now());
}

// Builds the bones (C_BaseAnimating virtual 193)
ORIGINAL(38044c00, void, __fastcall, (void* self, void*, void* model, void* places, void* turns, void* root, int mask, void* done));
REPLACE(38044c00, void, __fastcall, (void* self, void*, void* model, void* places, void* turns, void* root, int mask, void* done)) {
    if (running.count()) {
        void* sizes = client::field<void*>(self, SIZES);
        int handle = 0;
        for (int i = running.count() - 1; i >= 0; --i) {
            Scale& s = running[i];
            if (s.owner != self) continue;
            if (!handle) handle = handle_of(self);
            if (s.handle != handle || (s.settled && s.idle())) {  // Another entity now lives there, or nothing is left to do.
                running.drop(i);
                continue;
            }
            if (s.settled || !sizes) continue;
            float size[3];
            s.at(now(), size);
            s.settled = s.over(now());
            client_38762450(sizes, nullptr, s.name, size, s.only);
        }
    }
    original_38044c00(self, nullptr, model, places, turns, root, mask, done);
}
