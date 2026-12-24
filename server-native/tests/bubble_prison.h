// The bubble Rupacitus shuts a player in: the effect takes both up, only a javelin breaks it and the player comes out where there
// is room. Follows rupacitus.h.
#pragma once
#include <iterator>
#include <string>

// Answers for functions of the DLL while a test runs; the ones that follow get the real ones back.
struct StandIn { unsigned at; void* to; };
template <size_t Count>
struct StandIns {
    const StandIn (&answers)[Count];
    unsigned char kept[Count][5];
    explicit StandIns(const StandIn (&all)[Count]) : answers(all) {
        for (size_t i = 0; i < Count; ++i) std::memcpy(kept[i], at<void*>(all[i].at), 5), answer(all[i].at, all[i].to);
    }
    ~StandIns() {
        for (size_t i = Count; i--;) std::memcpy(at<void*>(answers[i].at), kept[i], 5);
    }
};
using MakeEffect = void*(__cdecl*)();
static MakeEffect effect_of(const char* wanted) {
    auto* nodes = *at<unsigned char**>(0x40e1a834);
    for (int i = 0; nodes && i < *at<int*>(0x40e1a838); ++i) {
        const char* name = *reinterpret_cast<const char**>(nodes + i * 0x1c + 8);
        if (name && !std::strcmp(name, wanted)) return *reinterpret_cast<MakeEffect*>(nodes + i * 0x1c + 0x18);
    }
    check(false, wanted);
    return nullptr;
}

namespace prison {
static std::string happened;
static unsigned char* bubble;
static bool can_rise = true;
static const char* pose = "";
static float left = 10, hurt_by_amount, part;
static bool no_room;
static Vec put_at, risen, turned, *gone;
static int* counter;
static int during;
static Vec low, high;
struct Collideable { void** methods; };

static double __fastcall number(void*, void*, const char* name, float other) { return !std::strcmp(name, "velocity") ? 135.0f : !std::strcmp(name, "limit_height") ? 1250.0f : other; }
static void* __fastcall target(void*, void*, int) { return the_player; }
static void __fastcall finished(void*, void*) { happened += "over;"; }
static double __fastcall all_seconds(void*, void*) { return 20; }
static double __fastcall seconds_left(void*, void*) { return left; }
static bool __cdecl rises(void* player) { return player && can_rise; }
static void* __cdecl make(const char* name, int) { return happened += std::string(name) + ";", bubble; }
static int __cdecl dispatch(void*) { return happened += "spawned;", 0; }
static void __fastcall put(void* entity, void*, const Vec* where) { if (entity == bubble) put_at = *where; }
static void __fastcall follow(void* who, void*, void* what, int merge) { happened += who == the_player && what == bubble && merge == 1 ? "inside;" : "elsewhere;"; }
static void __fastcall leave(void*, void*) { happened += "out;"; }
static void __cdecl apart(void* one, void* other) { happened += one == bubble && other == the_player ? "apart;" : "?;"; }
static Vec* __fastcall last_place(void*, void*, Vec* out) { return *out = {1, 2, 30}, out; }
static void __fastcall keys(void*, void*, bool off) { happened += off ? "keys off;" : "keys on;"; }
static void __fastcall flags(unsigned char* collision, void*, int value) { *reinterpret_cast<unsigned short*>(collision + 0x30) = static_cast<unsigned short>(value); }
static int __fastcall number_of_player(void*, void*) { return 4; }
static void __cdecl notice(int player, const char* what) { happened += std::string(what) + " " + std::to_string(player) + ";"; }
static void __cdecl trace_box(void* who, const Vec* from, const Vec* to, unsigned, float* trace) {
    check(who == the_player, "the box of the player is the one that has to fit");
    trace[0] = from->z, trace[3] = to->x, trace[4] = to->y, trace[5] = to->z - 1, trace[11] = part;
    reinterpret_cast<bool*>(trace)[0x37] = no_room;
}
static void* edict_told;
static void __fastcall field_told(void* edict, void*, unsigned) { edict_told = edict; }
static bool __fastcall no(void*, void*) { return false; }
static const char* __fastcall playing(void*, void*, int) { return pose; }
static void* __fastcall state(void*, void*) { return the_player; }
static bool __fastcall act(void*, void*, const char* name, void* words, bool now) {
    auto* line = words ? at<const char**(__fastcall*)(void*, void*, const char*, bool)>(0x408b53c0)(words, nullptr, "custom_play_sequence", false) : nullptr;
    happened += std::string(name) + (line ? std::string(" ") + line[1] : "") + (now ? " now;" : ";");
    return true;
}
static void __fastcall silence(void*, void*, const char* sound) { happened += std::string("silent ") + sound + ";"; }
static const char* __fastcall text(void*, void*) { return "loop"; }
static void __fastcall model(void*, void*, const char* name) { happened += std::string(name) + ";"; }
static void __fastcall ready(void*, void*) { happened += "ready;"; }
static int __fastcall hurt(void*, void*, unsigned char* damage) { return hurt_by_amount = *reinterpret_cast<float*>(damage + 0x30), 1; }
static void __fastcall base_break(void* self, void*, void*, void*) {
    happened += "broken;", during = *counter;
    method<void(__fastcall*)(void*, void*, void*, void*, void*)>(self, 316)(self, nullptr, nullptr, nullptr, nullptr);
}
static void __fastcall teleport(void*, void*, const Vec* where, const Vec* angles, const Vec* speed) { static Vec to; to = *where, gone = angles || speed ? nullptr : &to; }
static void __fastcall set_velocity(void*, void*, const Vec* speed, const Vec* turning) { risen = *speed, turned = *turning; }
static const Vec* __fastcall lowest(void*, void*) { return &low; }
static const Vec* __fastcall highest(void*, void*) { return &high; }
static void* collision_methods[32];
static Collideable box = {collision_methods};
static void* __fastcall collideable(void*, void*) { return &box; }
}  // namespace prison

static void bubble_prison() {
    using namespace prison;
    const MakeEffect make_effect = effect_of("bubble_prison");
    const StandIn answers[] = {
        {0x404f6ac0, reinterpret_cast<void*>(prison::number)}, {0x404f5930, reinterpret_cast<void*>(prison::target)}, {0x404f6db0, reinterpret_cast<void*>(prison::finished)},
        {0x404f7310, reinterpret_cast<void*>(prison::all_seconds)}, {0x404f7420, reinterpret_cast<void*>(prison::seconds_left)}, {0x4050b3a0, reinterpret_cast<void*>(prison::rises)},
        {0x406a5920, reinterpret_cast<void*>(prison::make)}, {0x402fac60, reinterpret_cast<void*>(prison::dispatch)}, {0x4010ceb0, reinterpret_cast<void*>(prison::put)},
        {0x40117b80, reinterpret_cast<void*>(prison::follow)}, {0x4010e620, reinterpret_cast<void*>(prison::leave)}, {0x4024c3c0, reinterpret_cast<void*>(prison::apart)},
        {0x40532be0, reinterpret_cast<void*>(prison::last_place)}, {0x405511d0, reinterpret_cast<void*>(prison::keys)}, {0x4010a270, reinterpret_cast<void*>(velocity)},
        {0x4010cb60, reinterpret_cast<void*>(change_move)}, {0x40135f40, reinterpret_cast<void*>(prison::flags)}, {0x40115b40, reinterpret_cast<void*>(nothing)},
        {0x40537ed0, reinterpret_cast<void*>(prison::number_of_player)}, {0x4035faa0, reinterpret_cast<void*>(prison::notice)}, {0x40027f40, reinterpret_cast<void*>(trace_line)},
        {0x40300850, reinterpret_cast<void*>(prison::trace_box)}, {0x4081e2d0, reinterpret_cast<void*>(prison::no)}, {0x400d35f0, reinterpret_cast<void*>(prison::playing)},
        {0x405380a0, reinterpret_cast<void*>(prison::state)}, {0x407ef540, reinterpret_cast<void*>(prison::act)}, {0x40756c30, reinterpret_cast<void*>(prison::silence)},
        {0x408bccb0, reinterpret_cast<void*>(prison::text)}, {0x401178b0, reinterpret_cast<void*>(nothing_4)}, {0x40281d50, reinterpret_cast<void*>(nothing)},
        {0x402823a0, reinterpret_cast<void*>(nothing)}, {0x40114ff0, reinterpret_cast<void*>(nothing_c)}, {0x40115000, reinterpret_cast<void*>(nothing_c)},
        {0x40114940, reinterpret_cast<void*>(nothing_c)}, {0x4001ab40, reinterpret_cast<void*>(field_told)}, {0x4027cad0, reinterpret_cast<void*>(prison::hurt)}, {0x40283950, reinterpret_cast<void*>(prison::base_break)},
    };
    StandIns kept(answers);
    bubble = create("prop_bubble");
    if (!make_effect || !bubble) return;
    auto* player = static_cast<unsigned char*>(the_player);
    const auto field = [](void* of, unsigned where) -> int& { return *reinterpret_cast<int*>(static_cast<unsigned char*>(of) + where); };

    // --- The bubble ---
    check(!std::strcmp(method<const char*(*)()>(bubble, 9)(), "CPropBubble") && method<bool(*)()>(bubble, 311)() && method<unsigned(*)()>(bubble, 192)() == 0x202420b, "the bubble");
    *reinterpret_cast<unsigned short*>(bubble + 0x134) = 6;
    method<void(__fastcall*)(void*, void*)>(bubble, 26)(bubble, nullptr);
    check(bubble[0x9d] == 2 && *reinterpret_cast<unsigned short*>(bubble + 0x134) == 2 && bubble[0x1d] == 4 && field(bubble, 0x84) == 1 && (field(bubble, 0xb4) & 0x800000), "it can be hit and seen through");
    alignas(8) unsigned char damage[0x140];
    at<void*(__fastcall*)(void*, void*)>(0x402cabd0)(damage, nullptr);
    const auto strike = [&](const char* name) {
        at<void*(__fastcall*)(void*, void*, const char*)>(0x408bcfe0)(damage + 0x60, nullptr, name);
        *reinterpret_cast<float*>(damage + 0x30) = 500;
        method<int(__fastcall*)(void*, void*, void*)>(bubble, 67)(bubble, nullptr, damage);
        return hurt_by_amount;
    };
    check(strike("sword") == 0 && strike("javelin2") == 0 && strike("javelin") == 2, "only a javelin hurts it, always enough");

    // --- The effect ---
    placed = 0;
    place(player, 1, {10, 20, 100}), place(bubble, 40, {10, 20, 150});
    ours(player, 130, reinterpret_cast<void*>(prison::teleport)), ours(bubble, 18, reinterpret_cast<void*>(position_of)), ours(bubble, 28, reinterpret_cast<void*>(prison::model));
    ours(bubble, 3, reinterpret_cast<void*>(prison::collideable)), ours(bubble, 35, reinterpret_cast<void*>(prison::ready));
    collision_methods[1] = reinterpret_cast<void*>(prison::lowest), collision_methods[2] = reinterpret_cast<void*>(prison::highest);
    low = {-20, -20, 0}, high = {20, 20, 80};
    *reinterpret_cast<void**>(player + 0x104) = collision_methods;
    static void* physics_methods[64];
    static void* physics[] = {physics_methods};
    physics_methods[41] = reinterpret_cast<void*>(prison::set_velocity);
    *reinterpret_cast<void**>(bubble + 0x21c) = physics;
    static unsigned char held_back[0x20];  // A prediction system
    *at<void**>(0x40e26a8c) = held_back, counter = reinterpret_cast<int*>(held_back + 0x10);
    player[0x1b59] = 0, player[0xb8d] = 1, player[0x9c] = 0, field(player, 0x35a8) = 1, field(player, 0xe98) = 0;
    *reinterpret_cast<unsigned short*>(player + 0x134) = 0;
    static unsigned char edict[64];
    *reinterpret_cast<void**>(player + 0x178) = edict;
    has_floor = true, floor_height = 90;

    auto* effect = static_cast<unsigned char*>(make_effect());
    static unsigned char row[0x80];
    static unsigned char kind[0x200];
    *reinterpret_cast<void**>(effect + 4) = row, *reinterpret_cast<void**>(row + 0x48) = kind;
    const auto play = [&](int slot) { return happened.clear(), method<void(__fastcall*)(void*, void*)>(effect, slot)(effect, nullptr), happened; };
    can_rise = false;
    check(play(1) == "over;" && field(player, 0x35a8) == 1 && player[0xb8d] == 1, "who cannot be taken up is left alone");
    check(play(3).empty(), "and nothing has to be undone");
    can_rise = true;
    check(play(1) == "prop_bubble;models/monster/rupacitus/bubble/rupacitus_bubble.mdl;spawned;ready;inside;apart;keys off;rupacitus_bubble_prison 4;", "shut in");
    check(near_to(put_at.x, 10) && near_to(put_at.z, 30 + 40), "the bubble is around the last good place");
    check(field(player, 0x35a8) == 2 && !player[0xb8d] && player[0x134] == 4 && near_to(thrown.z, 0), "nothing makes the player fall");
    check(edict_told == edict, "the clients are told");
    player[0x1b59] = 1, play(1);
    check(near_to(put_at.z, 140), "in the air it is around the body");
    --field(player, 0x35a8);

    field(player, 0x460) = 12, pose = "stand", left = 20;
    check(play(2) == "CustomPlaySequence reverse_gravity_falling now;" && near_to(risen.z, 35), "it starts slowly");
    pose = "reverse_gravity_falling", left = 10;
    check(play(2).empty() && near_to(risen.z, 85), "and gets faster");
    left = 0, play(2);
    check(near_to(risen.z, 135) && near_to(turned.x * turned.x + turned.y * turned.y + turned.z * turned.z, 2500), "until its own speed, turning");
    risen.z = 0, field(player, 0xe98) = 0x5d4;
    check(play(2).empty() && near_to(risen.z, 0), "not in the middle of a reaction");
    field(player, 0xe98) = 0;
    const auto at_height = [&](float z) { for (auto& one : places) if (one.entity == bubble) one.at.z = z; return play(2); };
    check(at_height(299).empty() && at_height(301) == "over;", "200 above where the player was, at most");
    player[0x9c] = 1;
    check(at_height(150) == "over;", "over when the player dies");
    player[0x9c] = 0;

    part = 1, gone = nullptr;
    check(play(3) == "broken;out;keys on;BattleIdle;silent loop;" && during == 1 && !*counter && !gone, "out, with what breaks shown to everybody");
    check(field(player, 0x35a8) == 1 && player[0xb8d] == 1 && !player[0x134] && move_type == 2, "as before");
    part = 0.5f, play(3);
    check(gone && near_to(gone->z, 229), "to where there is room");
    no_room = true, play(3);
    check(gone && near_to(gone->z, 30), "or to the last good place");
    *reinterpret_cast<unsigned*>(damage + 0x2c) = *reinterpret_cast<unsigned*>(player + 0x358);
    happened.clear(), method<void(__fastcall*)(void*, void*, void*, void*)>(bubble, 312)(bubble, nullptr, bubble, damage);
    check(happened == "broken;out;rupacitus_bubble_pop 4;", "the mission knows who broke it");
    *at<void**>(0x40e26a8c) = nullptr, *reinterpret_cast<void**>(player + 0x178) = nullptr;
    method<void*(__fastcall*)(void*, void*, int)>(effect, 0)(effect, nullptr, 1);
}
