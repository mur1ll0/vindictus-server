// entities <patched server.dll> <folders with its dependencies, separated by ;>: loads the DLL for real (its global constructors run),
// looks the new network classes and factories up and creates one entity of each with a stand-in for the engine.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static unsigned char* dll;
template <typename T> static T at(unsigned address) { return reinterpret_cast<T>(dll + address - 0x40000000); }
static int count, wrong;
static void check(bool good, const char* what) { ++count; if (!good) ++wrong, std::printf("WRONG %s\n", what); }

static LONG WINAPI report(EXCEPTION_POINTERS* e) {
    const auto* where = static_cast<unsigned char*>(e->ExceptionRecord->ExceptionAddress);
    std::printf("exception %08lx at %p (server %08x), %d done\n", e->ExceptionRecord->ExceptionCode, where, static_cast<unsigned>(where - dll + 0x40000000), count);
    std::fflush(stdout);
    return EXCEPTION_EXECUTE_HANDLER;
}

struct Class { const char* name; void* table; Class* next; int id, baseline; };
struct Table { unsigned char* props; int count; const char* name; };
struct Factory { void** methods; };

static void* __fastcall allocate(void*, void*, int bytes) { return std::calloc(1, bytes); }
static int __fastcall one_argument(void*, void*, int) { return 0; }
static void* __fastcall create_edict(void*, void*, int) { return std::calloc(1, 64); }
static int entities;
static int __fastcall index_of_edict(void*, void*, void*) { return ++entities; }
static unsigned char globals[256];
static void* engine_methods[256];
static void* engine[] = {engine_methods};

template <typename F> static F method(void* object, int slot) { return reinterpret_cast<F>((*static_cast<void***>(object))[slot]); }

static Factory* factory(const char* name) {
    void* dictionary = at<void*(__cdecl*)()>(0x402ff040)();
    return method<Factory*(__fastcall*)(void*, void*, const char*)>(dictionary, 3)(dictionary, nullptr, name);
}
static unsigned char* create(const char* name) {
    Factory* made = factory(name);
    check(made != nullptr, name);
    if (!made) return nullptr;
    auto* networkable = method<unsigned char*(__fastcall*)(void*, void*, const char*)>(made, 0)(made, nullptr, name);
    return networkable ? networkable - 0x16c : nullptr;
}
constexpr int KEY_VALUE = 34;
static bool key(void* self, const char* name, const char* value) {
    return method<bool(__fastcall*)(void*, void*, const char*, const char*)>(self, KEY_VALUE)(self, nullptr, name, value);
}

int main(int argc, char** argv) {
    if (argc != 3) return 2;
    SetUnhandledExceptionFilter(report);
    SetEnvironmentVariableA("PATH", argv[2]);
    dll = reinterpret_cast<unsigned char*>(LoadLibraryA(argv[1]));
    if (!dll) return std::printf("load failed: %lu\n", GetLastError()), 3;
    int classes = 0;
    Class *found = nullptr;
    for (Class* c = *at<Class**>(0x40d86d38); c; c = c->next) {
        ++classes;
        if (c->next) check(_stricmp(c->name, c->next->name) < 0, "order of the network classes");
        if (!std::strcmp(c->name, "CHookAnchorProp")) found = c;
    }
    check(found != nullptr, "network class CHookAnchorProp");
    if (found) {
        const auto* table = static_cast<Table*>(found->table);
        check(!std::strcmp(table->name, "DT_CHookAnchorProp") && table->count == 1, "network table");
        check(!std::strcmp(*reinterpret_cast<char**>(table->props + 0x2c), "baseclass"), "base property");
        check(!std::strcmp((*reinterpret_cast<Table**>(table->props + 0x40))->name, "DT_BaseAnimating"), "base table");
    }
    std::printf("%d network classes\n", classes);
    for (auto& m : engine_methods) m = reinterpret_cast<void*>(one_argument);
    engine_methods[25] = reinterpret_cast<void*>(allocate);
    engine_methods[20] = reinterpret_cast<void*>(index_of_edict);
    engine_methods[23] = reinterpret_cast<void*>(create_edict);
    *at<unsigned char**>(0x40d6ee48) = globals;
    *at<void**>(0x40d6ee50) = engine;
    std::fflush(stdout);
    if (unsigned char* anchor = create("hook_anchor_prop")) {
        check(key(anchor, "anchor_active", "1") && key(anchor, "force_height", "42.5") && key(anchor, "target_ladder", "1"), "keys of the anchor");
        check(key(anchor, "OnActive", "door,Open,,0,-1") && !key(anchor, "no_such_key", "1"), "output of the anchor");
        check(anchor[0x964] == 1 && anchor[0x965] == 1 && *reinterpret_cast<float*>(anchor + 0x968) == 42.5f && *reinterpret_cast<float*>(anchor + 0x96c) == 160.0f, "values of the anchor");
        check(!std::strcmp(method<const char*(*)()>(anchor, 9)(), "CHookAnchorProp"), "class name of the anchor");
    }
    std::fflush(stdout);
    if (unsigned char* shuttle = create("func_move_shuttle")) {
        check(key(shuttle, "KeepTime", "3.5") && key(shuttle, "MoveDistance", "120") && key(shuttle, "OnFullyClosed", "door,Open,,0,-1"), "keys of the shuttle");
        check(*reinterpret_cast<float*>(shuttle + 0x4b4) == 3.5f && *reinterpret_cast<float*>(shuttle + 0x46c) == 120.0f, "values of the shuttle");
        *reinterpret_cast<float*>(globals + 0x0c) = 10.0f, *reinterpret_cast<float*>(globals + 0x1c) = 0.5f;
        method<void(__fastcall*)(void*, void*)>(shuttle, 51)(shuttle, nullptr);
        const int* context = *reinterpret_cast<int**>(shuttle + 0x3c);
        check(context && context[0] && context[2] == 27, "way back of the shuttle, 3.5 s after arriving at 10 s");
    }
    std::printf("%d checks, %d wrong\n", count, wrong);
    return wrong != 0;
}
