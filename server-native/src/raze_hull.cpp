// Width of a laser beam: CRazeEntity::m_hullSize, which the NA sends with DT_RazeEntity (180a860c0, 180a862a0, 180a86da0) and
// the 1.69 does not have. The object grows by that field; client-native/src/raze_hull.cpp has the other side.
#include "../include/aessidhe.h"

namespace {
using server::field;
using server::method;
constexpr unsigned OLD_SIZE = 0x76c, HULL_SIZE = OLD_SIZE, SIZE = OLD_SIZE + sizeof(float), NETWORKABLE = 0x16c;
constexpr int PROPS = 5, PROP_BYTES = 0x4c, INITIALIZE = 29;
constexpr float USUAL = 20.0f;
unsigned char props[PROPS + 1][PROP_BYTES];
}  // namespace

SERVER(40285db0, void*, __fastcall, (void* self, void*));                     // Constructor
SERVER(4001ab40, void, __fastcall, (void* entity, void*, unsigned offset));   // A network field changed
SERVER(40143f90, void, __cdecl, (void* prop, const char* name, int offset, int size, int bits, int flags, float low, float high, void* proxy));
SERVER(40143ed0, void, __fastcall, (void* table, void*, void* props, int count, const char* name));
SERVER(40143af0, void, __cdecl, (void));                                      // Sends a float
SERVER_DATA(40d850dc, unsigned char);  // The properties of DT_RazeEntity
SERVER_DATA(40d85300, unsigned char);  // Its table
SERVER_DATA(40cd80f0, const char*);    // Its name

static void* create(const char* name) {
    void* self = entity::server_400ffe30(SIZE);
    if (!self) return nullptr;
    server_40285db0(self, nullptr);
    field<float>(self, HULL_SIZE) = USUAL;
    method<void(__fastcall*)(void*, void*, const char*)>(self, INITIALIZE)(self, nullptr, name);
    return self;
}

REPLACE(40286180, void*, __cdecl, (void*, const char* name)) { return create(name); }
REPLACE(40286240, void*, __fastcall, (void*, void*, const char* name)) {  // Of the factory
    void* self = create(name);
    return self ? static_cast<unsigned char*>(self) + NETWORKABLE : nullptr;
}
REPLACE(40285910, unsigned, __fastcall, (void*, void*)) { return SIZE; }

ORIGINAL(402859e0, int, __cdecl, (void));
REPLACE(402859e0, int, __cdecl, (void)) {
    constexpr float NO_LIMIT = -121121.125f;
    const int answer = original_402859e0();
    server::copy(props, &data_40d850dc, PROPS * PROP_BYTES);
    server_40143f90(props[PROPS], "m_hullSize", HULL_SIZE, sizeof(float), 32, 0, 0.0f, NO_LIMIT, reinterpret_cast<void*>(server_40143af0));
    server_40143ed0(&data_40d85300, nullptr, props, PROPS + 1, data_40cd80f0);
    return answer;
}

void aessidhe::set_hull(void* beam, float size) {  // 180a86da0
    constexpr unsigned NETWORK = 0x178;
    if (field<float>(beam, HULL_SIZE) == size) return;
    if (field<void*>(beam, NETWORK)) server_4001ab40(beam, nullptr, HULL_SIZE);
    field<float>(beam, HULL_SIZE) = size;
}
