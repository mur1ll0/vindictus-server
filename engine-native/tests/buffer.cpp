// Test source, never part of a release: CUtlBuffer::CheckGet rewritten in C++, and a method that calls the body it
// replaces. test_client_source.py runs both against the original DLL.
#include "engine169.h"

struct Buffer {
    void* memory;
    int allocated;
    int growth, get, put;
    unsigned char error, flags, reserved[2];
    int tab, maximum, offset;
    bool(__fastcall* overflow)(Buffer*, void*, int size);
};
static_assert(sizeof(Buffer) == 0x28);

// May `size` bytes be read? Asks the overflow callback when they are outside the memory, and remembers a refusal.
REPLACE(42440cb0, bool, __fastcall, (Buffer* self, void*, int size)) {
    constexpr unsigned char GET_OVERFLOW = 2;
    if (self->error & GET_OVERFLOW) {
        return false;
    }
    const bool outside = self->get < self->offset || self->get - self->offset + size > self->allocated;
    if (self->get + size > self->maximum || (outside && !self->overflow(self, nullptr, size))) {
        self->error |= GET_OVERFLOW;
        return false;
    }
    return true;
}

// Takes an element out of a linked list and refuses a negative one; ours answers to -2 on top.
ORIGINAL(421b9710, void, __fastcall, (int* list, void*, int element));
ENGINE(42245110, void, __fastcall, (void* item, void*, int mask));  // One bool per class of the mask, at +0x198.
ENGINE_DATA(427203d0, const int);                                    // "Fail", the start of a message.
REPLACE(421b9710, void, __fastcall, (int* list, void*, int element)) {
    if (element == -2) {
        engine_42245110(list, nullptr, data_427203d0);
    } else {
        original_421b9710(list, nullptr, element);
    }
}
