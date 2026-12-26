// calls <stdshader_dx9.dll> <class> <rounds>: draws materials of a shader class on a pretend engine and prints every
// call the shader makes. Built for x64 it runs the DLL of the NA client, built for x86 the 1.69 with our C++; the two
// outputs must be equal. A call to a slot without a mock ends the program, so nothing passes unseen.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <utility>

#ifdef _WIN64
constexpr bool NA = true;
#define FASTCALL
#define SELF void* self
template <typename R = void, typename... A>
R call(void* object, int slot, A... a) { return reinterpret_cast<R (*)(void*, A...)>((*static_cast<void***>(object))[slot])(object, a...); }
#else
constexpr bool NA = false;
#define FASTCALL __fastcall
#define SELF void* self, void*
template <typename R = void, typename... A>
R call(void* object, int slot, A... a) { return reinterpret_cast<R(__fastcall*)(void*, void*, A...)>((*static_cast<void***>(object))[slot])(object, nullptr, a...); }
#endif

static void say(const char* text, ...) {
    va_list list;
    va_start(list, text);
    std::vprintf(text, list);
    va_end(list);
}

static const char* const Tables[] = {"variable", "texture", "shadow", "dynamic", "hardware", "system", "init"};
template <int Table, int Slot>
static void trap() {
    std::printf("no mock: %s slot %d\n", Tables[Table], Slot);
    std::fflush(stdout);
    ExitProcess(9);
}
template <int Table, int... I>
static void fill(void** table, std::integer_sequence<int, I...>) { ((table[I] = reinterpret_cast<void*>(trap<Table, I>)), ...); }
static void* tables[7][120];

struct Variable {
    void** table = tables[0];
    int index, type, integer;
    float value[4], matrix[16];
    bool defined;
};
struct Object { void** table; };
static Object texture{tables[1]}, shadow{tables[2]}, dynamic{tables[3]}, hardware{tables[4]}, shader_system{tables[5]}, init{tables[6]};
static unsigned char config[0x200];
static struct { bool cubes, bump, model30, fog_static, fog, translucent; int level, hdr, bones, lights, fog_mode; } world;

static Variable& var(void* self) { return *static_cast<Variable*>(self); }
static float FASTCALL var_number(SELF) { return var(self).value[0]; }
static void FASTCALL var_set(SELF, int v) { say("var %d = %x\n", var(self).index, v), var(self).integer = v, var(self).defined = true; }
static int FASTCALL var_integer(SELF) { return var(self).integer; }
static void FASTCALL var_vector(SELF, float* out, int n) { for (int i = 0; i < n; ++i) out[i] = var(self).value[i]; }
static void FASTCALL var_linear(SELF, float* out, int n) { for (int i = 0; i < n; ++i) out[i] = var(self).value[i] / 2; }
static void* FASTCALL var_texture(SELF) { return &texture; }
static int FASTCALL var_type(SELF) { return var(self).type; }
static bool FASTCALL var_defined(SELF) { return var(self).defined; }
static float* FASTCALL var_matrix(SELF) { return var(self).matrix; }
static void FASTCALL var_text(SELF, const char* text) { say("var %d = '%s'\n", var(self).index, text); }
static bool FASTCALL tex_translucent(SELF) { return world.translucent; }

template <int N> static void FASTCALL one(SELF, int a) { say("shadow %d %d\n", N, a & (N == 45 ? ~0 : 255)); }
template <int N> static void FASTCALL two(SELF, int a, int b) { say("shadow %d %d %d\n", N, a, N == 29 || N == 32 || N == 19 ? b & 255 : b); }
static void FASTCALL sh_alpha(SELF, int f, float v) { say("alpha test %d %.4f\n", f, v); }
static void FASTCALL sh_default(SELF) { say("shadow 0\n"); }
static void FASTCALL sh_format(SELF, unsigned f, int t, int* d, int w, int u) { say("format %x %d %d %d %d\n", f, t, d != nullptr, w, u); }
static void FASTCALL sh_vertex(SELF, const char* n, int i) { say("vertex %s %d\n", n, i); }
static void FASTCALL sh_pixel(SELF, const char* n, int i) { say("pixel %s %d\n", n, i); }
static bool FASTCALL sh_fog(SELF) { return world.fog_static; }

static void FASTCALL dy_lightmap(SELF, int s, int p) { say("lightmap %d %d\n", s, p); }
static void FASTCALL dy_cube(SELF, int s) { say("normalize %d\n", s); }
static int FASTCALL dy_fogmode(SELF) { return world.fog_mode; }
static void FASTCALL dy_fogcolor(SELF, unsigned char* c) { c[0] = 10, c[1] = 120, c[2] = 250; }
static void numbers(const char* what, int r, const float* v, int n) {
    say("%s c%d", what, r);
    for (int i = 0; i < 4 * n; ++i) say(" %.4f", v[i] + 0.0f);
    say("\n");
}
static void FASTCALL dy_vconst(SELF, int r, const float* v, int n, bool) { numbers("vertex", r, v, n); }
static void FASTCALL dy_pconst(SELF, int r, const float* v, int n, bool) { numbers("pixel", r, v, n); }
static void FASTCALL dy_camera(SELF, float* out) { out[0] = 1.5f, out[1] = -2, out[2] = 3; }
static int FASTCALL dy_lights(SELF) { return world.lights; }
static void FASTCALL dy_vindex(SELF, int i) { say("vertex index %d\n", i); }
static void FASTCALL dy_pindex(SELF, int i) { say("pixel index %d\n", i); }
static void FASTCALL dy_fogconst(SELF, int r, bool h) { say("fog c%d %d\n", r, h); }
static void FASTCALL dy_ambient(SELF, int r) { say("ambient c%d\n", r); }
static void FASTCALL dy_light(SELF, int r) { say("light c%d\n", r); }
static int FASTCALL dy_bones(SELF) { return world.bones; }
static bool FASTCALL dy_height(SELF) { return world.fog; }
static float FASTCALL dy_scale(SELF) { return 0.75f; }
static void FASTCALL dy_range(SELF) { say("height range\n"); }
static void FASTCALL dy_color(SELF) { say("height color\n"); }

static bool FASTCALL hw_cubes(SELF) { return world.cubes; }
static bool FASTCALL hw_bump(SELF) { return world.bump; }
static bool FASTCALL hw_30(SELF) { return world.model30; }
static int FASTCALL hw_level(SELF) { return world.level; }
static int FASTCALL hw_hdr(SELF) { return world.hdr; }
static int FASTCALL hw_blend(SELF) { return 4; }

static void FASTCALL sy_bind(SELF, int s, void* t, int f) { say("bind s%d %d frame %d\n", s, t == &texture, f); }
template <int N> static void FASTCALL sy_draw(SELF) { say("draw %d\n", N); }

static int number_of(void* v) { return v ? var(v).index : -1; }
static void FASTCALL in_load(SELF, void* v, const char* g) { say("load %d %s\n", number_of(v), g); }
static void FASTCALL in_bump(SELF, void* v, const char* g) { say("load bump %d %s\n", number_of(v), g); }
static void FASTCALL in_cube(SELF, void** all, void* v) { say("load cube %d %d\n", all != nullptr, number_of(v)); }

static void* factory(const char* name, int*) {
    if (!std::strcmp(name, "MaterialSystemHardwareConfig012")) return &hardware;
    if (!std::strcmp(name, "VMaterialSystemConfig002")) return config;
    if (!std::strcmp(name, "ShaderSystem002")) return &shader_system;
    return nullptr;
}

template <typename F>
static void mock(int table, int slot, F f) { tables[table][slot] = reinterpret_cast<void*>(f); }

static LONG WINAPI report(EXCEPTION_POINTERS* e) {
    std::printf("exception %08lx at %p, DLL at %p\n", e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress, static_cast<void*>(GetModuleHandleA("stdshader_dx9.dll")));
    std::fflush(stdout);
    return EXCEPTION_EXECUTE_HANDLER;
}

int main(int argc, char** argv) {
    SetUnhandledExceptionFilter(report);
    if (argc != 4) return 2;
    using Slots = std::make_integer_sequence<int, 120>;
    fill<0>(tables[0], Slots()), fill<1>(tables[1], Slots()), fill<2>(tables[2], Slots()), fill<3>(tables[3], Slots());
    fill<4>(tables[4], Slots()), fill<5>(tables[5], Slots()), fill<6>(tables[6], Slots());
    mock(0, 3, var_number), mock(0, 4, var_set), mock(0, 5, var_integer), mock(0, 14, var_linear), mock(0, 16, var_vector), mock(0, 18, var_texture);
    mock(0, 23, var_type), mock(0, 24, var_defined), mock(0, 27, var_matrix), mock(0, 30, var_text), mock(1, 6, tex_translucent);
    mock(2, 0, sh_default), mock(2, 1, one<1>), mock(2, 2, one<2>), mock(2, 3, one<3>), mock(2, 4, one<4>), mock(2, 14, one<14>), mock(2, 15, one<15>);
    mock(2, 16, two<16>), mock(2, 17, one<17>), mock(2, 18, sh_alpha), mock(2, 19, two<19>), mock(2, 20, one<20>), mock(2, 23, sh_format), mock(2, 24, sh_vertex);
    mock(2, 25, sh_pixel), mock(2, 28, one<28>), mock(2, 29, two<29>), mock(2, 30, one<30>), mock(2, 32, two<32>), mock(2, 45, one<45>), mock(2, 46, one<46>), mock(2, 51, sh_fog);
    // The interface the shader draws with gained and lost methods between the two clients.
    mock(3, 10, dy_lightmap), mock(3, 12, dy_cube), mock(3, 13, dy_fogmode), mock(3, 14, dy_fogcolor), mock(3, 39, dy_vconst), mock(3, 40, dy_pconst);
    mock(3, 42, dy_camera), mock(3, 44, dy_lights), mock(3, 49, dy_vindex), mock(3, 50, dy_pindex), mock(3, 54, dy_fogconst);
    mock(3, NA ? 57 : 56, dy_ambient), mock(3, NA ? 58 : 57, dy_light), mock(3, NA ? 59 : 58, dy_bones);
    mock(3, NA ? 94 : 96, dy_height), mock(3, NA ? 97 : 99, dy_scale), mock(3, NA ? 99 : 101, dy_range), mock(3, NA ? 100 : 102, dy_color);
    mock(4, 15, hw_cubes), mock(4, 23, hw_blend), mock(4, 29, hw_level), mock(4, 48, hw_hdr), mock(4, 50, hw_bump), mock(4, 51, hw_30);
    mock(5, NA ? 1 : 0, sy_bind), mock(5, NA ? 2 : 1, sy_draw<0>), mock(5, NA ? 3 : 2, sy_draw<1>);
    mock(6, 0, in_load), mock(6, 1, in_bump), mock(6, 2, in_cube);

    const HMODULE dll = LoadLibraryExA(argv[1], nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!dll) return std::printf("load failed: %lu\n", GetLastError()), 3;
    void* library = reinterpret_cast<void* (*)(const char*, int*)>(GetProcAddress(dll, "CreateInterface"))("ShaderDLL003", nullptr);
    if (!library || !(call<int>(library, 0, factory) & 255)) return 4;
    void* found = nullptr;
    int same = 0;
    for (int i = 0; i < call<int>(library, 2); ++i) {
        void* shader = call<void*>(library, 3, i);
        if (!std::strcmp(call<const char*>(shader, 0), argv[2])) found = shader, ++same;
    }
    if (same != 1) return std::printf("%d classes %s\n", same, argv[2]), 5;

    const int count = call<int>(found, 2);
    say("class %s: %d variables, flags %d\n", argv[2], count, call<int>(found, 15));
    for (int i = 0; i < count; ++i)
        say("%d %s|%s|%d|%s|%d\n", i, call<const char*>(found, 6, i), call<const char*>(found, 7, i), call<int>(found, 8, i), call<const char*>(found, 9, i), call<int>(found, 14, i));
    std::mt19937 random(95);
    const auto below = [&](int n) { return static_cast<int>(random() % n); };
    static Variable values[64];
    Variable* list[64];
    for (int round = 0; round < std::atoi(argv[3]); ++round) {
        const auto rarely = [&] { return below(8) == 0; };
        world = {!rarely(), !rarely(), !rarely(), below(2) != 0, below(2) != 0, below(2) != 0, 60 + 10 * below(5), below(2), below(17), below(22), below(3)};
        if (round % 4) world.level = 95;
        std::memset(config, 0, sizeof config);
        config[0x25] = rarely(), config[0x3a] = rarely(), config[0x32] = rarely(), config[0x3c] = config[0x3d] = !rarely();
        for (int i = 0; i < count; ++i) {
            Variable& v = values[i];
            v = {};
            v.table = tables[0], v.index = i, list[i] = &v;
            const int kind = call<int>(found, 8, i);
            v.defined = below(4) != 0;
            v.type = kind == 0 ? (below(4) ? 3 : 1) : kind == 2 || (kind >= 3 && kind <= 6) ? 2 : kind == 7 ? 0 : 1;
            v.integer = below(2);
            for (float& x : v.value) x = below(1024) / 1024.0f;
            for (float& x : v.matrix) x = below(1024) / 256.0f;
        }
        for (int i : {0, 2}) {  // Flags: each bit now and then.
            values[i].integer = 0;
            for (int bit = 0; bit < 29; ++bit) values[i].integer |= (below(5) == 0) << bit;
        }
        // The material system passes the values, and in the 1.69 the callee takes them off the stack: a call without them left
        // this program as wrong as the shader was, and both agreed.
        const char* second = call<const char*>(found, 1, reinterpret_cast<void**>(list));
        say("== %d fallback %s\n", round, second ? second : "none");
        void** all = reinterpret_cast<void**>(list);
        call(found, 3, all, "material");
        call(found, 4, all, static_cast<void*>(&init), "material", "group");
        for (int i = 0; i < count; ++i)
            if (!std::strcmp(call<const char*>(found, 6, i), "$COLOR_BIND_TYPE")) values[i].integer = below(4);
        const int modulation = below(8);
        say("-- state\n");
        call(found, 5, all, modulation, static_cast<void*>(&shadow), static_cast<void*>(nullptr));
        say("-- draw\n");
        call(found, 5, all, modulation, static_cast<void*>(nullptr), static_cast<void*>(&dynamic));
    }
    std::fflush(stdout);
    ExitProcess(0);
}
