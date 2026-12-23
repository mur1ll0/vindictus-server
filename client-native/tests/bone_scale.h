// A bone that grows with the animation on the client: what is told to who draws it. Part of classes.cpp.
#pragma once

namespace bones {
static int number = 0x55;
static const int* __fastcall handle(void*, void*) { return &number; }
static int __fastcall find(void*, void*, const char* name) { return !std::strcmp(name, "hand") ? 3 : -1; }
static std::vector<std::string> told;
static void __fastcall resize(void*, void*, const char* bone, const float* size, bool only) {
    char text[96];
    std::snprintf(text, sizeof(text), "%s %.2f %.2f %.2f%s", bone, size[0], size[1], size[2], only ? " only" : "");
    told.push_back(text);
}
}  // namespace bones

static int bone_scale(unsigned char* dll) {
    using namespace bones;
    int wrong = 0;
    auto check = [&](bool right, const char* what) { if (!right) ++wrong, std::printf("bones: %s (%zu told, last %s)\n", what, told.size(), told.empty() ? "" : told.back().c_str()); };
    static void* methods[8];
    methods[2] = reinterpret_cast<void*>(handle);
    static unsigned char monster[0x4000], globals[64], header[0x200];
    *reinterpret_cast<void**>(monster) = methods;
    *reinterpret_cast<void**>(monster + 0xb70) = monster;
    *reinterpret_cast<void**>(dll + 0xc8f09c) = globals;
    answer(0x380231b0, reinterpret_cast<void*>(find)), answer(0x38762450, reinterpret_cast<void*>(resize));
    void* model[16] = {header};  // Without bones: the function of the 1.69 ends at once.
    auto event = [&](int id, const char* options) {
        reinterpret_cast<void(__fastcall*)(void*, void*, const void*, const void*, int, const char*)>(dll + 0x45580)(monster, nullptr, nullptr, nullptr, id, options);
    };
    auto build = [&](float now) {
        *reinterpret_cast<float*>(globals + 0x0c) = now;
        told.clear();
        reinterpret_cast<void(__fastcall*)(void*, void*, void*, void*, void*, void*, int, void*)>(dll + 0x44c00)(monster, nullptr, model, nullptr, nullptr, nullptr, 0, nullptr);
    };
    build(1.0f), check(told.empty(), "nothing running");
    event(0x135, "hand 3 3 5 2 1"), event(0x134, "ear 3 3 3 2 1");
    build(2.0f), check(told == std::vector<std::string>{"hand 2.00 2.00 3.00 only"}, "half way");
    build(3.5f), check(told == std::vector<std::string>{"hand 3.00 3.00 5.00 only"}, "whole size");
    build(4.0f), check(told.empty(), "told once");
    event(0x136, "hand 0"), build(4.0f), check(told == std::vector<std::string>{"hand 1.00 1.00 1.00 only"}, "back at once");
    build(4.1f), build(4.2f), check(told.empty(), "over");
    event(0x134, "hand 0.1 0.1 0.1 0.1 1"), number = 0x56, build(5.0f), check(told.empty(), "another entity in the same place");
    return wrong;
}
