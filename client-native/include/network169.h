// What a new network class of client.dll 1.69 needs. Layouts read in the generated source; the server side is
// server-native/include/entity169.h.
#pragma once
#include "client169.h"

namespace network {

struct RecvTable {
    void* props;
    int count;
    void* decoder;
    const char* name;
    bool initialized, in_list;
};
static_assert(sizeof(RecvTable) == 20);

struct ClientClass {
    void* (__cdecl* create)(int entity, int serial);  // Answers the networkable part of the new object.
    void* (__cdecl* create_event)();
    const char* name;  // Name of the class in the server.
    RecvTable* table;
    ClientClass* next;
    int id;
};
static_assert(sizeof(ClientClass) == 24);

// Our copy of a virtual table of the base, run-time type information included.
template <int Slots>
struct Table {
    void* entries[Slots + 1];
    void copy(void* const* base) {
        for (int i = 0; i <= Slots; ++i) entries[i] = base[i - 1];
    }
    template <typename Function>
    void set(int slot, Function function) { entries[slot + 1] = reinterpret_cast<void*>(function); }
    void* pointer() { return entries + 1; }
};

constexpr unsigned NETWORKABLE = 8;    // Part of C_BaseEntity the engine talks to; its own virtual table is there.
constexpr int GET_CLIENT_CLASS = 2;    // In the table at +8.
constexpr int CLASS_NAME = 16, INITIALIZE = 0x94 / 4;

CLIENT(380528b0, void*, __cdecl, (int bytes));  // Memory of an entity, already zeroed.
CLIENT(380bc8f0, void, __cdecl, (void* prop, const char* name, int offset, int flags, RecvTable* table, void* proxy));
CLIENT(380bca60, void, __cdecl, (void));        // Proxy of "baseclass"
CLIENT(380bc7d0, void, __fastcall, (RecvTable* self, void*, void* props, int count, const char* name));
CLIENT_DATA(38cd3710, ClientClass*);            // List of the network classes.

inline void add_class(ClientClass* added) {
    added->next = data_38cd3710;
    data_38cd3710 = added;
}

}  // namespace network
