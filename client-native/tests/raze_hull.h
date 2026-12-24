// Width of the laser beams on the client: the box the trace of a beam asks the engine for. Part of classes.cpp.
#pragma once

namespace razes {
static float asked;  // Half the width of the last trace
static void __fastcall trace_ray(void*, void*, const float* ray, unsigned, void*, float* trace) { asked = ray[9], std::memset(trace, 0, 0x54), trace[11] = 1.0f; }
static void* __fastcall filter(void* self, void*, void*, void*) { return self; }
static int __fastcall no_attachment(void*, void*, const char*) { return -1; }
static bool __fastcall no_hit(void*, void*) { return false; }
static void* made_methods[64];
static int entity_made;
static bool __fastcall initialize(void*, void*, int entity, int) { return entity_made = entity, true; }
static void* __fastcall construct(void** self, void*) { return *self = made_methods, self; }
}  // namespace razes

static int raze_hull(unsigned char* dll) {
    using namespace razes;
    int wrong = 0;
    auto check = [&](bool right, const char* what) { if (!right) ++wrong, std::printf("razes: %s (%.1f)\n", what, asked); };
    static void* methods[8];
    methods[4] = reinterpret_cast<void*>(trace_ray);
    static void* engine[] = {methods};
    static unsigned char beam[0x1000], owner[0x1000], entities[0x100], variable[0x40];
    void** const engine_trace = reinterpret_cast<void**>(dll + 0xcd2f58);
    void** const show = reinterpret_cast<void**>(dll + 0xd4bea0);
    void** const list = reinterpret_cast<void**>(dll + 0xc8f3f4);
    void* const before[] = {*engine_trace, *show, *list};
    *engine_trace = engine, *show = variable, *list = entities;
    *reinterpret_cast<void**>(entities + 0x14) = owner, *reinterpret_cast<unsigned*>(entities + 0x18) = 7;
    *reinterpret_cast<unsigned*>(beam + 0xd84) = 1 | 7 << 14;
    answer(0x387a36e0, reinterpret_cast<void*>(filter)), answer(0x380231b0, reinterpret_cast<void*>(no_attachment)), answer(0x380d5bf0, reinterpret_cast<void*>(no_hit));
    auto trace = [&](float width) {
        *reinterpret_cast<float*>(beam + 0xd88) = width, asked = -1;
        return reinterpret_cast<bool(__fastcall*)(void*, void*)>(dll + 0x8fc8c0)(beam, nullptr);
    };
    check(trace(20) && asked == 20, "a beam of the 1.69 is as it was");
    check(trace(80.5f) && asked == 80.5f, "a beam says how wide it is");
    const float from[3] = {}, to[3] = {100, 0, 0}, least[3] = {-5, -5, -5}, most[3] = {5, 5, 5};
    float result[64] = {};
    reinterpret_cast<void(__cdecl*)(const float*, const float*, const float*, const float*, unsigned, void*, void*)>(dll + 0x12be0)(from, to, least, most, 1, nullptr, result);
    check(asked == 5, "the other traces keep their box");
    // What the server sends lands in the field the trace reads.
    struct Received { const void* prop; float value; int more[4]; } data = {nullptr, 65.5f, {}};
    const auto* table = reinterpret_cast<const Table*>(dll + 0xfc9a00);
    const unsigned char* width = nullptr;
    for (int i = 0; i < table->count; ++i)
        if (const auto* prop = table->props + i * 0x3c; !std::strcmp(*reinterpret_cast<const char* const*>(prop), "m_hullSize")) width = prop;
    check(table->count == 6 && width && *reinterpret_cast<const int*>(width + 0x2c) == 0xd88, "network table of the beams");
    if (width) (*reinterpret_cast<void(__cdecl* const*)(const void*, void*, void*)>(width + 0x20))(&data, beam, beam + 0xd88);
    check(reinterpret_cast<bool(__fastcall*)(void*, void*)>(dll + 0x8fc8c0)(beam, nullptr) && asked == 65.5f, "the width of the network is the width of the trace");
    made_methods[37] = reinterpret_cast<void*>(initialize);
    answer(0x388fd2d0, reinterpret_cast<void*>(construct));
    auto* made = static_cast<unsigned char*>(reinterpret_cast<void*(__cdecl*)(int, int)>(dll + 0x8fd3f0)(77, 1));
    check(made && entity_made == 77 && *reinterpret_cast<float*>(made - 8 + 0xd88) == 20, "a new beam is 20 wide until the server says more");
    *engine_trace = before[0], *show = before[1], *list = before[2];
    return wrong;
}
