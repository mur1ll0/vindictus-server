// The player on the rope: network fields of DT_HeroesPlayer and movement (NA server 1806809f0, 1802a8570, 1806be4d0...).
#include "../include/entity169.h"
#include "../include/polymorph_player.h"
#include "../include/rope_player.h"
#include "../include/arcana.h"

namespace {
using server::field;

rope::Players players;
void* being_moved;

constexpr unsigned SEQUENCE = 0x460, CYCLE = 0x45c, IS_FALLING_HEIGHT = 0x1b59, SCALED = 0x3a31, SCALE = 0x3a34;
constexpr unsigned EDICT = 0x178, IN_PARENT = 0x208, PARENT_CHANGED = 0x20c, TRANSFORMATION = 0x3680, TRANSFORMED = 4;
constexpr int KEEPS_MOVEMENT = 2, WALKING = 2;

template <auto Member>
void __cdecl send(const void*, const void* player, const void*, void* out, int, int) {
    const rope::Movement* known = players.find(player);
    const auto value = (known ? *known : rope::Movement()).*Member;
    if constexpr (rope::same<decltype(value), const float>) *static_cast<float*>(out) = value;
    else *static_cast<int*>(out) = value;
}

template <auto Member, typename Value>
void change(void* player, Value value) {
    rope::Movement* known = rope::movement(player);
    if (!known || known->*Member == value) return;
    known->*Member = value;
    rope::mark_changed(player);
}
}  // namespace

SERVER(401877a0, void*, __fastcall, (void* edict, void*));                                  // List of changed fields of the last edict asked.
SERVER(408209f0, bool, __fastcall, (void* player, void*, unsigned flag));    // Common state of the player
SERVER(405966c0, void, __fastcall, (void* transformation, void*, bool may_end));
SERVER(40552570, void, __fastcall, (void* player, void*, bool on));          // The scale below is used
SERVER(405525a0, void, __fastcall, (void* player, void*, float scale));
SERVER(4010cb60, void, __fastcall, (void* entity, void*, int type, int collide));
SERVER(40028310, void*, __fastcall, (void* player, void*));                  // Entity it is attached to
SERVER(405380a0, void*, __fastcall, (void* player, void*));                  // State of the actions
SERVER(407e3240, const char*, __fastcall, (void* action, void*));            // Name of an action
SERVER(40994755, int, __cdecl, (const char* a, const char* b));              // Compares ignoring the case

namespace rope {

void mark_changed(void* player) {
    if (field<bool>(player, IN_PARENT)) {
        field<bool>(player, PARENT_CHANGED) = true;
    } else if (auto* edict = field<unsigned*>(player, EDICT)) {
        *edict |= 0x101;
        field<short>(server_401877a0(edict, nullptr), 2) = 0;
    }
}

Movement* movement(void* player) { return players.add(player); }
void set_continuing(void* player, bool on) { change<&Movement::continuing>(player, on); }
void set_sequence(void* player, int sequence) { change<&Movement::sequence>(player, sequence); }
void set_target_height(void* player, float height) { change<&Movement::target_height>(player, height); }
void set_speed_z(void* player, float speed) { change<&Movement::speed_z>(player, speed); }
void set_only_kick(void* player, bool on) {  // 1806be100
    const Movement* known = movement(player);
    if (!known || known->only_kick == on) return;
    change<&Movement::only_kick>(player, on);
    command(player, "cl_movementkeyclear");
    command(player, "cl_attack_keyclear");
}

static void let_transformation_end(void* player, bool may) {
    void* transformation = &field<unsigned char>(player, TRANSFORMATION);
    if (field<bool>(transformation, TRANSFORMED)) server_405966c0(transformation, nullptr, may);
}

void hold_transformation(void* player, bool on) {
    if (Movement* known = movement(player)) known->transformation_held = on;
    if (on) let_transformation_end(player, false);
}

void set_moving(void* player, bool on) {
    if (!on) {
        set_sequence(player, -1);
        set_continuing(player, false);
        if (Movement* known = players.find(player)) known->leftover = 0;
        let_transformation_end(player, true);
    }
    if (!server_408209f0(player, nullptr, KEEPS_MOVEMENT)) change<&Movement::moving>(player, on);
}

void settle(void* player) {
    const Movement* known = players.find(player);
    if (!known || !known->transformation_held) return;
    void* state = server_405380a0(player, nullptr);
    void* action = state ? field<void*>(state, 4) : nullptr;
    const char* name = action ? server_407e3240(action, nullptr) : nullptr;
    if (!name || (server_40994755(name, "BattleIdle") && server_40994755(name, "BattleRun") && server_40994755(name, "SprintRun"))) return;
    if (reset_weapon(player)) return;
    if (!server_40028310(player, nullptr)) server_4010cb60(player, nullptr, WALKING, 0);
    server_40552570(player, nullptr, false);
    server_405525a0(player, nullptr, -1.0f);
    set_moving(player, false);
    hold_transformation(player, false);
    set_speed_z(player, 0);
    set_target_height(player, 0);
}

}  // namespace rope

SERVER(401442a0, void, __cdecl, (void* prop, const char* name, int offset, int size, int bits, int flags, void* proxy));
SERVER(40143f90, void, __cdecl, (void* prop, const char* name, int offset, int size, int bits, int flags, float low, float high, void* proxy));
SERVER(40143ed0, void, __fastcall, (void* table, void*, void* props, int count, const char* name));
SERVER_DATA(40e1d25c, unsigned char);  // The properties of DT_HeroesPlayer
SERVER_DATA(40e1bb84, unsigned char);  // Its table
SERVER_DATA(40cf9e04, const char*);    // Its name
constexpr int PROPS = 0x89, PROP_BYTES = 0x4c, ADDED = 7;
static unsigned char props[PROPS + ADDED][PROP_BYTES];

static void __cdecl send_sheet(const void*, const void* player, const void*, void* out, int, int) { *static_cast<int*>(out) = polymorph::sheet_number(player); }

ORIGINAL(40536780, int, __cdecl, (void));
REPLACE(40536780, int, __cdecl, (void)) {
    const int answer = original_40536780();
    server::copy(props, &data_40e1d25c, PROPS * PROP_BYTES);
    auto* added = props + PROPS;
    constexpr int UNSIGNED = 1;
    constexpr float NO_LIMIT = -121121.125f;
    server_401442a0(added[0], "m_isRopeMoving", 0, 1, 1, UNSIGNED, reinterpret_cast<void*>(send<&rope::Movement::moving>));
    server_401442a0(added[1], "m_ropeMoveSeqIndex", 0, 4, 32, 0, reinterpret_cast<void*>(send<&rope::Movement::sequence>));
    server_401442a0(added[2], "m_isRopeMoveContinueState", 0, 1, 1, UNSIGNED, reinterpret_cast<void*>(send<&rope::Movement::continuing>));
    server_40143f90(added[3], "m_ropeMovingZVelcity", 0, 4, 32, 0, 0.0f, NO_LIMIT, reinterpret_cast<void*>(send<&rope::Movement::speed_z>));
    server_40143f90(added[4], "m_ropeTargetHeight", 0, 4, 32, 0, 0.0f, NO_LIMIT, reinterpret_cast<void*>(send<&rope::Movement::target_height>));
    server_401442a0(added[5], "m_polymorphSheet", 0, 4, 32, 0, reinterpret_cast<void*>(send_sheet));
    server_401442a0(added[6], "m_isOnlyKickMovement", 0, 1, 1, UNSIGNED, reinterpret_cast<void*>(send<&rope::Movement::only_kick>));  // 18068d950
    server_40143ed0(&data_40e1bb84, nullptr, props, PROPS + ADDED, data_40cf9e04);
    return answer;
}

// A player object takes the place in memory of an older one: it starts without what the other had.
ORIGINAL(4055c5d0, void*, __fastcall, (void* self, void*));
REPLACE(4055c5d0, void*, __fastcall, (void* self, void*)) {
    players.forget(self);
    polymorph::forget(self);
    return original_4055c5d0(self, nullptr);
}

// Movement of a command.
ORIGINAL(407470f0, void, __fastcall, (void* self, void*, void* player, void* command, void* helper, void* move));
REPLACE(407470f0, void, __fastcall, (void* self, void*, void* player, void* command, void* helper, void* move)) {
    being_moved = player;
    original_407470f0(self, nullptr, player, command, helper, move);
    being_moved = nullptr;
}

// Velocity the animation of the player asks for.
ORIGINAL(40765ed0, void, __cdecl, (float* velocity, void* player));
REPLACE(40765ed0, void, __cdecl, (float* velocity, void* player)) {
    original_40765ed0(velocity, player);
    if (!player || player != being_moved || !field<bool>(player, SCALED) || !(field<float>(player, SCALE) > 0)) return;
    rope::Movement* on = players.find(player);
    if (on && on->moving) rope::carry(*on, velocity, field<float>(player, SCALE), field<int>(player, SEQUENCE), field<float>(player, CYCLE), field<bool>(player, IS_FALLING_HEIGHT));
}
