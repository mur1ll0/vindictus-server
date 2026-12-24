// vertices <datacache.dll> <rounds>: reads made-up vertex files, with levels of detail and fixups, as version 4 and as
// version 5 with the second texture coordinates, through the function of the DLL. Prints "<n> comparisons, <n> wrong".
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <vector>

using Bytes = std::vector<unsigned char>;
struct Header { int id, version, checksum, levels, vertices[8], fixups, fixup_at, vertex_at, tangent_at; };
static int kept_size;

struct Slots { void* entry[64]; };
static void __fastcall nothing(void*, void*) {}
static int __fastcall hardware_level(void*, void*) { return 90; }
static void __fastcall keep(void*, void*, unsigned, void*, int size, void*) { kept_size = size; }

static Bytes file(std::mt19937& random, int version) {
    const auto below = [&](int n) { return static_cast<int>(random() % n); };
    const int levels = 1 + below(4), count = 20 + below(60);
    Header h{0x56534449, version, 77, levels};
    std::vector<int> fixups;  // Level, first vertex, count: the vertices of the least detailed level come first.
    int left = count, first = 0;
    for (int level = levels - 1; level >= 0; --level) {
        const int size = level ? left / 2 : left;
        fixups.insert(fixups.end(), {level, first, size});
        first += size, left -= size;
        for (int k = level; k >= 0; --k) h.vertices[k] = first;
    }
    for (int k = levels; k < 8; ++k) h.vertices[k] = h.vertices[levels - 1];
    h.fixups = levels > 1 ? levels : 0;
    h.fixup_at = version == 5 ? 68 : 64;
    h.vertex_at = (h.fixup_at + h.fixups * 12 + 15) & ~15;
    h.tangent_at = h.vertex_at + count * 48;
    const int second = h.tangent_at + count * 16;
    Bytes out(second + (version == 5 ? count * 8 : 0));
    std::memcpy(out.data(), &h, sizeof h);
    if (version == 5) std::memcpy(out.data() + 64, &second, 4);
    if (h.fixups) std::memcpy(out.data() + h.fixup_at, fixups.data(), h.fixups * 12);
    for (int i = h.vertex_at; i < static_cast<int>(out.size()); ++i) out[i] = static_cast<unsigned char>(random());
    return out;
}

int main(int argc, char** argv) {
    if (argc < 3) return 2;
    const HMODULE dll = LoadLibraryExA(argv[1], nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!dll) return std::printf("load failed: %lu\n", GetLastError()), 3;
    const auto read = reinterpret_cast<unsigned char*(__fastcall*)(void*, void*, const void*, void*)>(reinterpret_cast<char*>(dll) + 0x12f00);
    Slots cache_slots{}, hardware_slots{}, own_slots{};
    cache_slots.entry[0x38 / 4] = cache_slots.entry[0x44 / 4] = reinterpret_cast<void*>(nothing);
    cache_slots.entry[0x18 / 4] = reinterpret_cast<void*>(keep);
    hardware_slots.entry[0x74 / 4] = reinterpret_cast<void*>(hardware_level);
    void *cache = &cache_slots, *hardware = &hardware_slots;
    alignas(8) unsigned char self[0x100]{}, entry[0x40]{}, data[0x80]{};
    const auto put = [](unsigned char* at, void* value) { std::memcpy(at, &value, 4); };
    put(self, &own_slots), put(self + 0x10, &cache), put(self + 0x14, &hardware), put(self + 0x4c, entry), put(entry + 0xc, data);
    InitializeCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(self + 0x28));
    unsigned char model[408]{};
    const int version = 44, checksum = 77, flags = 0x4000;
    std::memcpy(model + 4, &version, 4), std::memcpy(model + 8, &checksum, 4), std::memcpy(model + 0x98, &flags, 4);
    std::strcpy(reinterpret_cast<char*>(model + 12), "test.mdl");

    int comparisons = 0, wrong = 0;
    const auto check = [&](bool right) { ++comparisons, wrong += !right; };
    std::mt19937 random(5);
    for (int round = 0; round < std::atoi(argv[2]); ++round) {
        std::mt19937 same = random;
        random.discard(1000);
        model[0x179] = static_cast<unsigned char>(round % 4);  // The least level of detail in use.
        for (const int number : {4, 5, 3, 6}) {
            std::mt19937 now = same;
            Bytes from = file(now, number);
            const Header h = *reinterpret_cast<Header*>(from.data());
            const unsigned char* got = read(self, nullptr, model, from.data());
            if (number == 3 || number == 6) {
                check(!got);
                continue;
            }
            check(got != nullptr);
            if (!got) continue;
            const Header& g = *reinterpret_cast<const Header*>(got);
            const int least = min(static_cast<int>(model[0x179]), h.levels - 1), count = h.vertices[least];
            check(g.version == 4 && g.vertices[0] == count && !g.fixups && kept_size == g.vertex_at + (count + 1) * 64);  // One to spare.
            // The vertices of the levels in use, in the order of the fixups.
            Bytes vertices, tangents;
            const int* fix = reinterpret_cast<const int*>(from.data() + h.fixup_at);
            const int all[3] = {0, 0, count};
            for (int k = 0; k < max(h.fixups, 1); ++k) {
                const int* f = h.fixups ? fix + 3 * k : all;
                if (h.fixups && f[0] < least) continue;
                vertices.insert(vertices.end(), &from[h.vertex_at + f[1] * 48], &from[h.vertex_at] + (f[1] + f[2]) * 48);
                tangents.insert(tangents.end(), &from[h.tangent_at + f[1] * 16], &from[h.tangent_at] + (f[1] + f[2]) * 16);
            }
            check(static_cast<int>(vertices.size()) == count * 48 && !std::memcmp(got + g.vertex_at, vertices.data(), vertices.size()));
            check(!std::memcmp(got + g.tangent_at, tangents.data(), tangents.size()));
        }
    }
    std::printf("%d comparisons, %d wrong\n", comparisons, wrong);
    std::fflush(stdout);
    ExitProcess(wrong ? 1 : 0);
}
