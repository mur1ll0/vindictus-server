// func_move_shuttle (CFuncMoveShuttle of the NA server, 1804e0620 to 1804e2230) for 1.69: a func_movelinear that goes to
// the open end on the input Shuttle and comes back by itself after KeepTime seconds.
#include "entity169.h"

namespace {
using namespace entity;

struct Shuttle {
    unsigned char base[0x4b4];  // CFuncMoveLinear
    float keep_time;
};

SERVER(40183ff0, void*, __fastcall, (void* self, void*));                 // CFuncMoveLinear: constructor
SERVER(40184380, void, __fastcall, (void* self, void*));                  // Arrived: stops the sound and fires the output of the end
SERVER(40184800, void, __fastcall, (void* self, void*, InputData* data)); // Goes to the open end, unless it is there
SERVER(40184870, void, __fastcall, (void* self, void*, InputData* data)); // Goes to the closed end, unless it is there
SERVER(40118100, void*, __fastcall, (void* self, void*, void* think, float time, const char* context));
SERVER_DATA(40a93324, void*);                                             // Virtual table of CFuncMoveLinear
SERVER_DATA(40cc355c, DataMap);                                           // Its key table
SERVER_DATA(40d6ee48, unsigned char*);                                    // Global variables of the engine; time at +0x0c

constexpr const char* CLASS = "CFuncMoveShuttle";
constexpr const char* CONTEXT = "delay_move_shuttle";
constexpr int MOVE_DONE = 51;

Table<244> table;
Field fields[] = {
    key(FieldType::Float, "m_flKeepTime", __builtin_offsetof(Shuttle, keep_time), "KeepTime"),
    input("InputShuttle", "Shuttle", server_40184800),
};
DataMap data_map = {fields, sizeof(fields) / sizeof(fields[0]), CLASS, &data_40cc355c, {}};

const char* __cdecl class_name() { return CLASS; }
DataMap* __cdecl data_description() { return &data_map; }

void __fastcall come_back(void* self, void*) { server_40184870(self, nullptr, nullptr); }

void __fastcall arrived(Shuttle* self, void*) {
    server_40184380(self, nullptr);
    server_40118100(self, nullptr, reinterpret_cast<void*>(come_back), server::field<float>(data_40d6ee48, 0x0c) + self->keep_time, CONTEXT);
}

void* __fastcall create(Factory*, void*, const char* name) {
    auto* self = static_cast<Shuttle*>(server_400ffe30(sizeof(Shuttle)));
    if (!self) return nullptr;
    server_40183ff0(self, nullptr);
    *reinterpret_cast<void**>(self) = table.pointer();
    self->keep_time = 0.0f;
    return finish(self, name);
}
int __fastcall size(Factory*, void*) { return sizeof(Shuttle); }

void* const factory_table[] = {reinterpret_cast<void*>(create), reinterpret_cast<void*>(server_40271a10), reinterpret_cast<void*>(size)};
Factory factory = {factory_table};
}  // namespace

// Entry of the global constructors that adds the factory of func_movelinear.
SERVER(409f1580, void, __cdecl, (void));
SLOT(40a37eac, void, __cdecl, (void)) {
    server_409f1580();
    table.copy(&data_40a93324);
    table.set(CLASS_NAME, class_name);
    table.set(DATA_MAP, data_description);
    table.set(MOVE_DONE, arrived);
    add_factory(&factory, "func_move_shuttle");
}
