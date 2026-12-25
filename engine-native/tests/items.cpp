// items <engine.dll> <folders with its dependencies, separated by ;> <folder with sql/heroes.db3> [original]: loads the DLL for real,
// has it read the whole item database, and says what every record tells (one digest, the same for the original and for ours) and what
// it cost. For ours it checks that no record has rows of its own and that the end of the database gives back each block once.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <psapi.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unordered_set>

#pragma comment(lib, "psapi")

struct Text { char* memory; int room, grow, length; };
struct Part { Text name; bool channels[3]; };
struct Vector { unsigned char* memory; int room, grow, count; unsigned char* elements; };
using Plain = void(__fastcall*)(void*, void*);

static LONG WINAPI report(EXCEPTION_POINTERS* e) {
    if (e->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION) return EXCEPTION_CONTINUE_SEARCH;
    std::printf("access violation at %p\n", e->ExceptionRecord->ExceptionAddress);
    for (auto* at = reinterpret_cast<unsigned*>(e->ContextRecord->Esp), *last = at + 600; at < last; ++at)
        if (*at >= 0x42001000 && *at < 0x426ee000) std::printf("%08x ", *at);  // Who called, when the DLL is at its own base
    std::fflush(stdout);
    TerminateProcess(GetCurrentProcess(), 4);
    return EXCEPTION_CONTINUE_SEARCH;
}
static long long megabytes() {
    PROCESS_MEMORY_COUNTERS_EX c = {sizeof c};
    GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&c), sizeof c);
    return c.PrivateUsage >> 20;
}

// The allocator of tier0, with a list of what is out (for the original the number alone: twelve million blocks).
static void* real;
static std::unordered_set<void*>* live;
static bool listed;
static long long out;
static int unknown;  // Blocks given back that were not out
static void took(void* p) { ++out; if (listed) live->insert(p); }
static bool gave(void* p) { --out; return !listed || live->erase(p); }
template <typename F> static F slot(int i) { return reinterpret_cast<F>((*static_cast<void***>(real))[i]); }
static void* __fastcall take(void*, void*, unsigned size) {
    void* p = slot<void*(__fastcall*)(void*, void*, unsigned)>(1)(real, nullptr, size);
    return took(p), p;
}
static void* __fastcall resize(void*, void*, void* old, unsigned size) {
    if (old) unknown += !gave(old);
    void* p = slot<void*(__fastcall*)(void*, void*, void*, unsigned)>(3)(real, nullptr, old, size);
    return took(p), p;
}
static void __fastcall give(void*, void*, void* old) {
    if (!old) return;
    if (!gave(old)) return void(++unknown);
    slot<void(__fastcall*)(void*, void*, void*)>(5)(real, nullptr, old);
}
static void other_method() { std::printf("another method of the allocator\n"), std::fflush(stdout), std::abort(); }
static const char* __fastcall region(void*, void*) { return "EN-EU-X-GM"; }

static unsigned long long digest = 14695981039346656037ull;
static void mix(const void* data, size_t size) {
    for (size_t i = 0; i < size; ++i) digest = (digest ^ static_cast<const unsigned char*>(data)[i]) * 1099511628211ull;
}
static void mix(const Text& t) { const char* s = t.memory ? t.memory : ""; mix(s, std::strlen(s) + 1); }

int main(int argc, char** argv) {
    if (argc < 4) return 2;
    const bool ours = argc == 4;
    AddVectoredExceptionHandler(1, report);  // The engine has a filter of its own
    SetEnvironmentVariableA("PATH", argv[2]);
    auto* dll = reinterpret_cast<unsigned char*>(LoadLibraryA(argv[1]));
    if (!dll || !SetCurrentDirectoryA(argv[3])) return std::printf("load failed: %lu\n", GetLastError()), 3;
    int wrong = 0, checks = 0;
    auto check = [&](bool right, const char* what) { ++checks; if (!right && ++wrong < 20) std::printf("items: %s\n", what); };

    static void* methods[64];
    for (void*& m : methods) m = reinterpret_cast<void*>(other_method);
    methods[1] = reinterpret_cast<void*>(take), methods[3] = reinterpret_cast<void*>(resize), methods[5] = reinterpret_cast<void*>(give);
    static void* counter[] = {methods};
    static void* allocator = counter;
    void**& import = *reinterpret_cast<void***>(dll + 0x6ee830);
    live = new std::unordered_set<void*>;
    real = *import;
    DWORD old;
    VirtualProtect(&import, 4, PAGE_READWRITE, &old);
    listed = ours, import = &allocator;
    static void* names[] = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, reinterpret_cast<void*>(region)};
    static void* setting[] = {names};
    *reinterpret_cast<void***>(dll + 0x86f720) = setting;  // Which column of FeatureMatrix

    // Virtual 5, the map of the items, as the marketplace asks for it: the first call reads the database.
    unsigned char* const database = dll + 0xe5b6f8;
    void** const table = *reinterpret_cast<void***>(database);
    const auto before = megabytes();
    auto* map = reinterpret_cast<unsigned char*(__fastcall*)(void*, void*)>(table[5])(database, nullptr);
    const auto cost = megabytes() - before;
    const auto& parts = *reinterpret_cast<Vector*>(database + 0x94);
    const auto* rows = reinterpret_cast<const Part*>(parts.memory);
    check(parts.count > 100 && parts.grow == 0, "the table");

    const auto record = [&](unsigned char* r) {
        for (int at : {0, 0x10, 0x20, 0x30, 0x4c, 0x5c, 0x6c, 0xa4, 0xb4, 0xc4, 0xd4, 0xe4, 0xf4, 0x1b4, 0x1d4, 0x1e4, 0x1f4, 0x204, 0x214, 0x224, 0x234, 0x244, 0x254})
            mix(*reinterpret_cast<Text*>(r + at));
        mix(r + 0x44, 8), mix(r + 0x7c, 12), mix(r + 0x8c, 0x18), mix(r + 0x104, 4), mix(r + 0x134, 0x64 + 12), mix(r + 0x1a4, 0x10), mix(r + 0x1c4, 8);
        const auto& decorations = *reinterpret_cast<Vector*>(r + 0x10c);
        mix(&decorations.count, 4);
        const auto& list = *reinterpret_cast<Vector*>(r + 0x120);
        const auto* mine = reinterpret_cast<const Part*>(list.memory);
        check(list.elements == list.memory && list.count && list.count % parts.count == 0, "the rows of an item");
        if (ours) check(mine == rows && list.count == parts.count && list.grow < 0, "an item with rows of its own");
        for (int i = 0; i < parts.count && i < list.count; ++i) mix(mine[i].name), mix(mine[i].channels, 3);
        return list.count;
    };
    int items = 0, twice = 0;
    for (int i = 0; i < *reinterpret_cast<unsigned short*>(map + 0x12); ++i) {  // Nothing is ever taken out: the nodes are the first ones
        unsigned char* node = *reinterpret_cast<unsigned char**>(map + 4) + i * 0x27c;
        ++items, mix(*reinterpret_cast<Text*>(node + 8)), twice += record(node + 0x18) > parts.count;
    }
    check(items > 10000, "the items");
    // The copy of a record, which the database makes for the history books (a feature this region has off), and its end.
    const auto blocks = out;
    for (int i = 0; i < 50; ++i) {
        alignas(8) static unsigned char copy[0x264];
        std::memset(copy, 0, sizeof copy);
        reinterpret_cast<void*(__fastcall*)(void*, void*, const void*)>(dll + 0x2a94c0)(copy, nullptr, *reinterpret_cast<unsigned char**>(map + 4) + i * 0x27c + 0x18);
        record(copy), reinterpret_cast<Plain>(dll + 0x2b0ba0)(copy, nullptr);
    }
    check(out == blocks, "the end of a copy");
    // What takes dye is asked by name.
    const auto find = reinterpret_cast<const Part*(__fastcall*)(void*, void*, const Text*)>(table[7]);
    static Text asked;
    for (int i = 0; i < parts.count; ++i) {
        asked = rows[i].name;
        check(find(database, nullptr, &asked) == rows + i, "a row by name");
    }
    std::printf("%d items (%d with the rows twice), %d rows, %lld MB, digest %016llx\n", items, twice, parts.count, cost, digest);

    if (ours) {
        // A list that has a view and gets another row: rows of its own from then on.
        const auto insert = reinterpret_cast<int(__fastcall*)(void*, void*, int, const void*)>(dll + 0x296810);
        const auto end = reinterpret_cast<Plain>(dll + 0x2a7080);
        const auto then = out;
        Vector list = {};
        for (int i = 0; i < 5; ++i) check(insert(&list, nullptr, i, rows + i) == i, "a view grows");
        check(out == then && list.count == 5 && insert(&list, nullptr, 5, rows + 2) == 2 && list.count == 5, "a row the view has");
        Part stranger = rows[7];
        check(insert(&list, nullptr, 5, &stranger) == 5 && list.count == 6 && list.memory != parts.memory && out == then + 7, "a row from elsewhere");
        for (int i = 0; i < 6; ++i) {
            const auto& mine = reinterpret_cast<Part*>(list.memory)[i];
            check(mine.name.memory != rows[i < 5 ? i : 7].name.memory && !std::strcmp(mine.name.memory, rows[i < 5 ? i : 7].name.memory), "its own rows");
        }
        end(&list, nullptr), check(out == then && !list.memory && !list.count, "the end of a list with its own rows");
        for (int i = 0; i < 9; ++i) insert(&list, nullptr, i, rows + i);
        end(&list, nullptr), check(out == then && !list.memory && !list.count && parts.memory && *rows[0].name.memory, "the end of a view");
    }
    // The end of the process: what atexit runs. Ours leaves the same blocks behind as the original.
    reinterpret_cast<void(__cdecl*)()>(dll + 0x6ec270)();
    check(!unknown, "a block given back twice"), check(!parts.memory && !parts.count, "the table is still there");
    std::printf("%lld blocks left\n", out);
    std::printf("%d checks, %d wrong\n", checks, wrong);
    std::fflush(stdout);
    TerminateProcess(GetCurrentProcess(), wrong != 0);
}
