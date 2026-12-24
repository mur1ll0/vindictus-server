// player_height_checker: who falls goes back to a point of the list. Follows aessidhe.h.
#pragma once
namespace heights {
static unsigned char* point;
static void* thinks;
static float next, seconds;
static Vec put_at, facing;
static int sent;
static std::string looked_for;
static void* __fastcall by_name(void*, void*, void*, const char* name, void*, void*, void*, void*) { return looked_for += std::string(name) + ",", point; }
static void* __fastcall set_think(void*, void*, void* think, float, const char*) { return thinks = think; }
static void __fastcall set_next(void*, void*, float when, const char*) { next = when; }
static void* __cdecl player_at(int index) { return index == 2 ? the_player : nullptr; }
static void __fastcall send(void*, void*, Vec to, Vec angles) { ++sent, put_at = to, facing = angles; }
static void* __cdecl cast(void* what, int, const void*, const void* to, int) { return to == at<void*>(0x40cf64fc) ? what : nullptr; }
}  // namespace heights

static void height_checker() {
    using namespace heights;
    unsigned char* checker = create("player_height_checker");
    point = create("point_teleport");
    if (!checker || !point) return;
    check(!std::strcmp(method<const char*(*)()>(checker, 9)(), "CPlayerHeightChecker"), "name of the class");
    check(key(checker, "teleport_point_list", "teleport_fall;other") && key(checker, "min_height", "64") && key(checker, "max_height", "9999") &&
              key(checker, "delay", "0") && key(checker, "start_disabled", "0"), "keys of the checker");
    const struct { unsigned at; void* to; } answers[] = {
        {0x401523e0, reinterpret_cast<void*>(by_name)}, {0x40118100, reinterpret_cast<void*>(set_think)}, {0x401181b0, reinterpret_cast<void*>(set_next)},
        {0x402f9b80, reinterpret_cast<void*>(player_at)}, {0x40540170, reinterpret_cast<void*>(send)}, {0x40993f57, reinterpret_cast<void*>(cast)},
        {0x40102f30, reinterpret_cast<void*>(nothing)},
    };
    unsigned char kept[std::size(answers)][5];  // The tests that follow need the ones before
    for (size_t i = 0; i < std::size(answers); ++i) std::memcpy(kept[i], at<void*>(answers[i].at), 5), answer(answers[i].at, answers[i].to);
    placed = 1, places[0] = {the_player, {0, 0, 100}};
    float& height = places[0].at.z;
    place(point, 46, {});
    reinterpret_cast<Vec&>(point[0x3d8]) = {0, 0, 800}, reinterpret_cast<Vec&>(point[0x3e4]) = {0, 90, 0};
    float& now = *reinterpret_cast<float*>(globals + 0x0c);
    now = 50, *reinterpret_cast<float*>(globals + 0x1c) = 0.5f, *reinterpret_cast<int*>(globals + 0x14) = 4;
    const auto look = [&] { thinks ? reinterpret_cast<void(__fastcall*)(void*, void*)>(thinks)(checker, nullptr) : void(); };

    method<void(__fastcall*)(void*, void*)>(checker, 26)(checker, nullptr);
    check(looked_for == "teleport_fall,other," && thinks && next == 50, "it looks for its points and starts");
    look();
    check(!sent && next == 50.5f, "who is between the two heights stays");
    height = 10, look();
    check(sent == 1 && put_at.z == 800 && facing.y == 90, "who falls goes to the point");
    height = 10000, look();
    check(sent == 2, "and so does who is too high");

    key(checker, "delay", "3");
    look();
    check(sent == 2, "with a delay it waits");
    now = 53, look();
    check(sent == 2, "for the whole of it");
    now = 53.5f, look();
    check(sent == 3, "and then sends");
    height = 10, look(), height = 100, now = 60, look();
    check(sent == 3, "but not who came back meanwhile");

    // Inputs: lines of 52 bytes of the key table, with the name at +0x14 and the function at +0x1c.
    const auto say = [&](const char* input) {
        auto** map = method<unsigned char** (*)()>(checker, 13)();
        for (int i = 0; i < reinterpret_cast<int*>(map)[1]; ++i) {
            unsigned char* line = map[0] + 52 * i;
            if (!std::strcmp(*reinterpret_cast<const char**>(line + 0x14), input)) return (*reinterpret_cast<void(__fastcall**)(void*, void*, void*)>(line + 0x1c))(checker, nullptr, nullptr);
        }
        check(false, input);
    };
    void* const think = thinks;
    say("Disable");
    check(!thinks && next == -1, "it can be switched off");
    say("Enable");
    check(thinks == think && next == 60, "and on");
    for (size_t i = 0; i < std::size(answers); ++i) std::memcpy(at<void*>(answers[i].at), kept[i], 5);
}
