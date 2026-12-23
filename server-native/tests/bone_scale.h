// A bone that grows with the animation on the server: its matrix, the bones that hang from it and the box of a blow. Part of
// entities.cpp.
#pragma once

namespace bones {
static int number = 0x77;
static const int* __fastcall handle(void*, void*) { return &number; }
static int __fastcall find(void*, void*, const char* name) { return !std::strcmp(name, "hand") ? 1 : !std::strcmp(name, "finger") ? 2 : -1; }
static float matrices[4][12];
static void __fastcall transform(void*, void*, int bone, float* out) { std::memcpy(out, matrices[bone], sizeof(matrices[0])); }
static bool __fastcall no(void*, void*) { return false; }
}  // namespace bones

static void bone_scale() {
    using namespace bones;
    constexpr int STRIDE = 0xd8, FIRST = 0x100;
    static unsigned char header[FIRST + 4 * STRIDE];
    *reinterpret_cast<int*>(header + 0x9c) = 4, *reinterpret_cast<int*>(header + 0xa0) = FIRST;
    for (int i = 0; i < 4; ++i) {  // body > hand > finger, and a tail on the body
        *reinterpret_cast<int*>(header + FIRST + i * STRIDE + 4) = i == 3 ? 0 : i - 1;
        *reinterpret_cast<int*>(header + FIRST + i * STRIDE + 0xa0) = 0x100;
    }
    void* model[16] = {header};
    model[9] = reinterpret_cast<void*>(4);
    static void* methods[300];
    methods[2] = reinterpret_cast<void*>(handle), methods[99] = reinterpret_cast<void*>(no), methods[259] = reinterpret_cast<void*>(transform);
    static unsigned char monster[0x700];
    *reinterpret_cast<void**>(monster) = methods;
    static float one = 1.0f;
    static unsigned char plain;
    for (unsigned at : {0x39cu, 0x3a4u, 0x3acu}) *reinterpret_cast<void**>(monster + at) = &one, *reinterpret_cast<void**>(monster + at + 4) = &plain;
    answer(0x400d3ca0, reinterpret_cast<void*>(find));

    const float nowhere[3] = {}, size[3] = {1, 1, 1}, places[12] = {0, 0, 0, 10, 0, 0, 5, 0, 0, 1, 0, 0}, turns[16] = {0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1};
    auto build = [&](float now, int only) {
        *reinterpret_cast<float*>(globals + 0x0c) = now;
        at<void(__fastcall*)(void*, void*, void*, const float*, const float*, const float*, const float*, int, float*, unsigned, const float*)>(0x400d4200)(
            monster, nullptr, model, nowhere, nowhere, places, turns, only, matrices[0], 0x100, size);
    };
    struct { int id; const char* options; } grow = {0x134, "hand 4 4 4 1.0 10"}, alone = {0x135, "finger 2 2 2 0 1"}, wrong_bone = {0x134, "ear 9 9 9 0 1"},
                                            few = {0x134, "hand 9 9 9 0"}, reset = {0x136, "hand 1"}, other = {0x136, "finger 0"};
    auto event = [&](void* one_event) { at<void(__fastcall*)(void*, void*, void*)>(0x400e72d0)(monster, nullptr, one_event); };
    build(20.0f, -1);
    check(near_to(matrices[1][0], 1) && near_to(matrices[2][3], 15) && near_to(matrices[3][3], 1), "bones as the animation leaves them");
    event(&grow), event(&wrong_bone), event(&few);
    build(20.5f, -1);
    check(near_to(matrices[1][0], 2.5f) && near_to(matrices[1][3], 10) && near_to(matrices[2][0], 2.5f) && near_to(matrices[2][3], 22.5f), "half way, with what hangs from it");
    build(23.0f, 2);
    check(near_to(matrices[1][5], 4) && near_to(matrices[2][3], 30) && near_to(matrices[3][3], 1), "whole size, along one chain");
    event(&alone), build(23.0f, -1);
    check(near_to(matrices[2][0], 8), "sizes add up");

    static unsigned char attacker[0x30], blow[0x100];
    *reinterpret_cast<void**>(attacker + 0x20) = monster, *reinterpret_cast<void**>(blow + 0x18) = attacker;
    *reinterpret_cast<int*>(blow + 0x9c) = 1;
    for (int i = 0; i < 3; ++i) reinterpret_cast<float*>(blow + 0xa0)[i] = -1, reinterpret_cast<float*>(blow + 0xac)[i] = 1, reinterpret_cast<float*>(blow + 0xc4)[i] = 1;
    float middle[3], half[3];
    auto box = [&] { at<void(__fastcall*)(void*, void*, float*, float*)>(0x4089d2d0)(blow, nullptr, middle, half); };
    box();
    check(near_to(half[0], 40) && near_to(middle[0], 10) && reinterpret_cast<float*>(blow + 0xc4)[0] == 1.0f, "reach of the blow: 4 times the bone, 10 times the box");
    *reinterpret_cast<int*>(blow + 0x9c) = 3, box();
    check(near_to(half[0], 1), "reach of another bone");
    event(&reset), event(&other), build(23.5f, -1);
    check(near_to(matrices[1][0], 2.5f), "back, half way");
    build(25.0f, -1), *reinterpret_cast<int*>(blow + 0x9c) = 1, box();
    check(near_to(matrices[1][0], 1) && near_to(matrices[2][0], 1) && near_to(half[0], 1), "as it was");
    event(&grow), number = 0x78, build(30.0f, -1);
    check(near_to(matrices[1][0], 1), "another entity in the same place");
}
