// What a new map entity of server.dll 1.69 needs: a virtual table made from the one of its base, a key/input/output
// table, a factory and, when the client must know the class, a network class. Layouts read in the generated source.
#pragma once
#include "server169.h"

namespace entity {

struct FieldType { enum : int { Void = 0, Float = 1, String = 2, Integer = 5, Boolean = 6, Custom = 11 }; };
struct FieldFlag { enum : short { Save = 2, Key = 4, Input = 8, Output = 16 }; };

struct InputData {  // Argument of an input: {activator, caller, value, value type at +0x18}.
    void* activator;
    void* caller;
    float number;
    unsigned char rest[12];
    int type;
};
using Input = void(__fastcall*)(void* self, void* unused, InputData* data);

struct Output {
    unsigned char value[20];
    void* actions;
};
static_assert(sizeof(Output) == 24);

struct Field {  // One line of the table: 52 bytes.
    int type;
    const char* name;
    int offset[2];
    short count;
    short flags;
    const char* key;
    void* operations;
    Input input;
    void* embedded;
    int bytes;
    void* overridden;
    int overridden_count;
    float tolerance;
};
static_assert(sizeof(Field) == 52);

struct DataMap {
    Field* fields;
    int count;
    const char* name;
    DataMap* base;
    int state[3];
};
static_assert(sizeof(DataMap) == 28);

constexpr Field key(int type, const char* name, int offset, const char* text) {
    return {type, name, {offset, 0}, 1, FieldFlag::Save | FieldFlag::Key, text, nullptr, nullptr, nullptr, type == FieldType::Boolean ? 1 : 4, nullptr, 0, 0.0f};
}
constexpr Field input(const char* name, const char* text, Input function) {
    return {FieldType::Void, name, {0, 0}, 1, FieldFlag::Input, text, nullptr, function, nullptr, 0, nullptr, 0, 0.0f};
}
inline Field output(const char* name, int offset, const char* text, void* operations) {
    return {FieldType::Custom, name, {offset, 0}, 1, FieldFlag::Save | FieldFlag::Key | FieldFlag::Output, text, operations, nullptr, nullptr, 0, nullptr, 0, 0.0f};
}

// Our copy of the virtual table of the base, run-time type information included: the object answers as its base does.
template <int Slots>
struct Table {
    void* entries[Slots + 1];
    void copy(void* const* base) {
        for (int i = 0; i <= Slots; ++i) entries[i] = base[i - 1];
    }
    template <typename Function>
    void set(int slot, Function function) { entries[slot + 1] = reinterpret_cast<void*>(function); }
    void* pointer() { return entries + 1; }
    void* pointer_at(int slot) const { return entries[slot + 1]; }
};

struct Factory {  // IEntityFactory: create(class name) answers the networkable part; destroy; size.
    void* const* table;
};

struct ServerClass {
    const char* name;
    void* send_table;
    ServerClass* next;
    int id;
    int baseline;
};
static_assert(sizeof(ServerClass) == 20);

struct SendTable {
    void* props;
    int count;
    const char* name;
    void* precalculated;
    bool initialized, encoded;
};
static_assert(sizeof(SendTable) == 20);

constexpr unsigned NETWORKABLE = 0x16c;  // Part of CBaseEntity that a factory answers.
constexpr int DESTRUCTOR = 0, CLASS_NAME = 9, SERVER_CLASS = 10, NETWORK_NAME = 11, DATA_MAP = 13, SPAWN = 26, POST_CONSTRUCTOR = 29;

SERVER(400ffe30, void*, __cdecl, (int bytes));       // Memory of an entity, already zeroed by the engine.
SERVER(402ff040, void*, __cdecl, (void));            // Dictionary of factories.
SERVER(40271a10, void, __fastcall, (void* self, void*, void* networkable));  // Destruction shared by all factories.
SERVER(4012f380, void, __fastcall, (Output* self, void*));                   // Frees the connections of an output.
SERVER(40131a70, void, __fastcall, (Output* self, void*, void* activator, void* caller, float delay));
SERVER_DATA(40cada14, void*);                        // How an output is saved and read from a key.

// A networked field is about to change: the clients get it in the next update. The function of the DLL takes the edict.
SERVER(4001ab40, void, __fastcall, (void* edict, void*, unsigned offset));
inline void changed(void* self, unsigned offset) {
    constexpr unsigned EDICT = 0x178, IN_PARENT = 0x208, PARENT_CHANGED = 0x20c;
    if (server::field<bool>(self, IN_PARENT)) server::field<bool>(self, PARENT_CHANGED) = true;
    else if (void* edict = server::field<void*>(self, EDICT)) server_4001ab40(edict, nullptr, offset);
}
template <typename T>
void send(void* self, unsigned offset, T value) {
    if (server::field<T>(self, offset) == value) return;
    changed(self, offset);
    server::field<T>(self, offset) = value;
}

inline void add_factory(Factory* factory, const char* name) {
    void* dictionary = server_402ff040();
    server::method<void(__fastcall*)(void*, void*, Factory*, const char*)>(dictionary, 0)(dictionary, nullptr, factory, name);
}

// Takes over a name that server.dll already creates with another class (patch_npc_entities.py lends one to the names of the
// NA), or adds it. The entry of the global constructors that calls this comes after the one of that class.
SERVER(402fdf10, unsigned short, __fastcall, (void* names, void*, const char* const* name));
inline void take_factory(Factory* factory, const char* name) {
    constexpr unsigned NAMES = 4, ENTRIES = 8, ENTRY = 0x10, VALUE = 0x0c;
    constexpr unsigned short NONE = 0xffff;
    void* dictionary = server_402ff040();
    const unsigned short at = server_402fdf10(static_cast<unsigned char*>(dictionary) + NAMES, nullptr, &name);
    if (at == NONE) add_factory(factory, name);
    else server::field<Factory*>(server::field<void*>(dictionary, ENTRIES), at * ENTRY + VALUE) = factory;
}

// The last steps of every factory: name the object and hand over its networkable part.
inline void* finish(void* object, const char* name) {
    server::method<void(__fastcall*)(void*, void*, const char*)>(object, POST_CONSTRUCTOR)(object, nullptr, name);
    return static_cast<unsigned char*>(object) + NETWORKABLE;
}

}  // namespace entity
