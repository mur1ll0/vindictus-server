// What the commands of client.dll 1.69 use of the engine: their words, the local player and the server.
#pragma once
#include "client169.h"

CLIENT(38063690, void*, __cdecl, (void));       // The local player
CLIENT(38a28d40, double, __cdecl, (const char* text));  // atof
CLIENT_DATA(38cd2f0c, void*);                   // Engine
CLIENT(3891fb40, void*, __fastcall, (void* self, void*, const char* name, void* run, const char* help, int flags, void* complete));

namespace engine {

constexpr int SERVER_COMMAND = 6, ARGUMENT_COUNT = 31, ARGUMENT = 32;

inline int argument_count() { return client::method<int(__fastcall*)(void*, void*)>(data_38cd2f0c, ARGUMENT_COUNT)(data_38cd2f0c, nullptr); }
inline const char* word(int place) { return client::method<const char*(__fastcall*)(void*, void*, int)>(data_38cd2f0c, ARGUMENT)(data_38cd2f0c, nullptr, place); }
inline float decimal(int place) { return static_cast<float>(client_38a28d40(word(place))); }
inline int number(int place) { return client::whole(decimal(place)); }
inline void ask_server(const char* text) { client::method<void(__fastcall*)(void*, void*, const char*, int)>(data_38cd2f0c, SERVER_COMMAND)(data_38cd2f0c, nullptr, text, 1); }

struct Command {
    const char* name;
    void(__cdecl* run)();
};
template <int Count>
struct Commands {
    unsigned char memory[Count][0x24];
    void add(const Command (&list)[Count]) {
        for (int i = 0; i < Count; ++i) client_3891fb40(memory[i], nullptr, list[i].name, reinterpret_cast<void*>(list[i].run), "", 0, nullptr);
    }
};

}  // namespace engine
