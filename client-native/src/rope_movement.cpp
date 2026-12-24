// The local player on the rope: network fields of DT_HeroesPlayer, predicted movement and camera (NA client 180aae..., 180ac4210).
#include "../include/network169.h"
#include "../include/polymorph_player.h"
#include "../include/rope_movement.h"

namespace {
using client::field;
using network::RecvTable;

rope::Players players;
void* being_moved;

constexpr unsigned SEQUENCE = 0x760, CYCLE = 0x768, IS_FALLING_HEIGHT = 0x185e, SCALED = 0x4add, SCALE = 0x4ae0, LAST_CAMERA_Z = 0x1860;

struct Received { void* prop; union { int whole; float real; }; };
template <auto Member>
void __cdecl receive(const Received* data, void* player, void*) {
    using Value = decltype(rope::Movement{}.*Member);
    Value value;
    if constexpr (rope::same<Value, float>) value = data->real;
    else value = static_cast<Value>(data->whole);
    if (rope::Movement* known = value == rope::Movement{}.*Member ? players.find(player) : players.add(player)) known->*Member = value;
}
}  // namespace

namespace rope {
Movement* movement(void* player) { return players.find(player); }
Movement* add_movement(void* player) { return players.add(player); }
}  // namespace rope

CLIENT(380bcb00, void, __cdecl, (void* prop, const char* name, int offset, int size, int flags, void* proxy));  // float
CLIENT(380bcb50, void, __cdecl, (void* prop, const char* name, int offset, int size, int flags, void* proxy));  // whole number
CLIENT_DATA(38e80afc, unsigned char);  // The properties of DT_HeroesPlayer
CLIENT_DATA(38e7ec5c, RecvTable);
constexpr int PROPS = 0x87, PROP_BYTES = 0x3c, ADDED = 7;
static unsigned char props[PROPS + ADDED][PROP_BYTES];

ORIGINAL(386ffd90, int, __cdecl, (void));
REPLACE(386ffd90, int, __cdecl, (void)) {
    const int answer = original_386ffd90();
    client::copy(props, &data_38e80afc, PROPS * PROP_BYTES);
    auto* added = props + PROPS;
    client_380bcb50(added[0], "m_isRopeMoving", 0, 1, 0, reinterpret_cast<void*>(receive<&rope::Movement::moving>));
    client_380bcb50(added[1], "m_ropeMoveSeqIndex", 0, 4, 0, reinterpret_cast<void*>(receive<&rope::Movement::sequence>));
    client_380bcb50(added[2], "m_isRopeMoveContinueState", 0, 1, 0, reinterpret_cast<void*>(receive<&rope::Movement::continuing>));
    client_380bcb00(added[3], "m_ropeMovingZVelcity", 0, 4, 0, reinterpret_cast<void*>(receive<&rope::Movement::speed_z>));
    client_380bcb00(added[4], "m_ropeTargetHeight", 0, 4, 0, reinterpret_cast<void*>(receive<&rope::Movement::target_height>));
    client_380bcb50(added[5], "m_polymorphSheet", 0, 4, 0, reinterpret_cast<void*>(receive<&rope::Movement::sheet>));
    client_380bcb50(added[6], "m_isOnlyKickMovement", 0, 1, 0, reinterpret_cast<void*>(receive<&rope::Movement::only_kick>));  // 180ab9870
    client_380bc7d0(&data_38e7ec5c, nullptr, props, PROPS + ADDED, "DT_HeroesPlayer");
    return answer;
}

// A player object takes the place in memory of an older one: it starts without what the other had.
ORIGINAL(38704200, void*, __fastcall, (void* self, void*));
REPLACE(38704200, void*, __fastcall, (void* self, void*)) {
    players.forget(self);
    polymorph::forget(self);
    return original_38704200(self, nullptr);
}

// Predicted movement of a command.
ORIGINAL(38793020, void, __fastcall, (void* self, void*, void* player, void* command, void* helper, void* move));
REPLACE(38793020, void, __fastcall, (void* self, void*, void* player, void* command, void* helper, void* move)) {
    being_moved = player;
    original_38793020(self, nullptr, player, command, helper, move);
    being_moved = nullptr;
}

// Velocity the animation of the player asks for.
ORIGINAL(387aa200, void, __cdecl, (float* velocity, void* player));
REPLACE(387aa200, void, __cdecl, (float* velocity, void* player)) {
    original_387aa200(velocity, player);
    if (!player || player != being_moved || !field<bool>(player, SCALED) || !(field<float>(player, SCALE) > 0)) return;
    rope::Movement* on = players.find(player);
    if (on && on->moving) rope::carry(*on, velocity, field<float>(player, SCALE), field<int>(player, SEQUENCE), field<float>(player, CYCLE), field<bool>(player, IS_FALLING_HEIGHT));
}

// Position the camera follows: the height is smoothed for steps, but on the rope it is the one of the player.
ORIGINAL(386f6740, float*, __fastcall, (void* self, void*, float* position));
REPLACE(386f6740, float*, __fastcall, (void* self, void*, float* position)) {
    const rope::Movement* on = players.find(self);
    if (on && on->moving) field<float>(self, LAST_CAMERA_Z) = 1.0e6f;
    return original_386f6740(self, nullptr, position);
}
