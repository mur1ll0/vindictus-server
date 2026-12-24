// Width of a laser beam: C_RazeEntity::m_hullSize, which the NA receives with DT_RazeEntity (180b72d40, 180b730e0) and the 1.69
// does not have: it traces every beam 20 units wide. The object grows by that field; the server side is
// server-native/src/raze_hull.cpp.
#include "../include/network169.h"

namespace {
using client::field;
using client::method;
struct Vector { float x, y, z; };
constexpr unsigned OLD_SIZE = 0xd88, HULL_SIZE = OLD_SIZE, SIZE = OLD_SIZE + sizeof(float);
constexpr int PROPS = 5, PROP_BYTES = 0x3c, INITIALIZE = 37;
constexpr float USUAL = 20.0f;
unsigned char props[PROPS + 1][PROP_BYTES];
void* traced;  // Beam being traced
}  // namespace

CLIENT(388fd2d0, void*, __fastcall, (void* self, void*));  // Constructor
CLIENT(380bcb00, void, __cdecl, (void* prop, const char* name, int offset, int size, int flags, void* proxy));
CLIENT(380bc990, void, __cdecl, (void));                   // Receives a float
CLIENT_DATA(38fc972c, unsigned char);                      // The properties of DT_RazeEntity
CLIENT_DATA(38fc9a00, network::RecvTable);

REPLACE(388fd3f0, void*, __cdecl, (int entity, int serial)) {
    void* self = network::client_380528b0(SIZE);
    if (!self) return nullptr;
    client_388fd2d0(self, nullptr);
    field<float>(self, HULL_SIZE) = USUAL;
    method<bool(__fastcall*)(void*, void*, int, int)>(self, INITIALIZE)(self, nullptr, entity, serial);
    return static_cast<unsigned char*>(self) + network::NETWORKABLE;
}

ORIGINAL(388fa3e0, int, __cdecl, (void));
REPLACE(388fa3e0, int, __cdecl, (void)) {
    const int answer = original_388fa3e0();
    client::copy(props, &data_38fc972c, PROPS * PROP_BYTES);
    client_380bcb00(props[PROPS], "m_hullSize", HULL_SIZE, sizeof(float), 0, reinterpret_cast<void*>(client_380bc990));
    client_380bc7d0(&data_38fc9a00, nullptr, props, PROPS + 1, "DT_RazeEntity");
    return answer;
}

ORIGINAL(388fc8c0, bool, __fastcall, (void* self, void*));  // 180b75e30: traces the beam
REPLACE(388fc8c0, bool, __fastcall, (void* self, void*)) {
    traced = self;
    const bool answer = original_388fc8c0(self, nullptr);
    traced = nullptr;
    return answer;
}

ORIGINAL(38012be0, void, __cdecl, (const Vector* from, const Vector* to, const Vector* least, const Vector* most, unsigned mask, void* filter, void* trace));
REPLACE(38012be0, void, __cdecl, (const Vector* from, const Vector* to, const Vector* least, const Vector* most, unsigned mask, void* filter, void* trace)) {
    const float width = traced ? field<float>(traced, HULL_SIZE) : 0;
    const Vector low = {-width, -width, -width}, high = {width, width, width};
    if (traced) least = &low, most = &high;
    original_38012be0(from, to, least, most, mask, filter, trace);
}
