// eventqueue_clear of the NA server (180602490): forgets the outputs of the map still waiting for their time.
#include "../include/server169.h"

SERVER(408bf490, void, __fastcall, (void* pool, void*, void* event));
SERVER(408bc430, void*, __fastcall, (void* self, void*, const char* name, void* run, const char* help, int flags, void* complete));
SERVER_DATA(40cadc90, unsigned char);  // The queue
SERVER_DATA(40d24cb0, unsigned char);  // Memory of its events

namespace {
struct Command { unsigned char raw[0x40]; } command;

void __cdecl clear() {
    constexpr unsigned NEXT = 0x30;  // Of the queue and of each event
    void* event = server::field<void*>(&data_40cadc90, NEXT);
    server::field<void*>(&data_40cadc90, NEXT) = nullptr;
    while (event) {
        void* next = server::field<void*>(event, NEXT);
        server_408bf490(&data_40d24cb0, nullptr, event);
        event = next;
    }
}
}  // namespace

// Entry of the global constructors that registers dumpeventqueue.
SERVER(409eed00, void, __cdecl, (void));
SLOT(40a378e8, void, __cdecl, (void)) {
    server_409eed00();
    server_408bc430(&command, nullptr, "eventqueue_clear", reinterpret_cast<void*>(clear), "", 0, nullptr);
}
