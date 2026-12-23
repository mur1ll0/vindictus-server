// harness <original.dll> <patched.dll>: maps both (no DllMain, no imports) and compares the replaced functions.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cmath>
#include <cstdio>

using Approach = float(__cdecl*)(float, float, float);
using Constructor = void(__cdecl*)();
using Rule = int(__fastcall*)(void*, void*, int);

static LONG WINAPI report(EXCEPTION_POINTERS* e) {
    std::printf("exception %08lx at %p\n", e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress);
    std::fflush(stdout);
    return EXCEPTION_EXECUTE_HANDLER;
}

int main(int argc, char** argv) {
    if (argc != 3) return 2;
    SetUnhandledExceptionFilter(report);
    unsigned char* dll[2];
    for (int i = 0; i < 2; ++i) {
        dll[i] = reinterpret_cast<unsigned char*>(LoadLibraryExA(argv[1 + i], nullptr, DONT_RESOLVE_DLL_REFERENCES));
        if (!dll[i]) return std::printf("load %d failed: %lu\n", i, GetLastError()), 3;
    }
    int count = 0, wrong = 0;
    const float steps[] = {0.0f, 0.1f, 0.5f, 1.0f, 3.0f, 9.0f};
    const auto before = reinterpret_cast<Approach>(dll[0] + 0x8f36a0), after = reinterpret_cast<Approach>(dll[1] + 0x8f36a0);
    for (float value = -4.0f; value <= 4.0f; value += 0.25f) for (float target = -4.0f; target <= 4.0f; target += 0.25f)
        for (float step : steps) {
            ++count, wrong += std::fabs(before(value, target, step) - after(value, target, step)) > 1e-6f;
        }
    ++count, wrong += after(0.0f, 0.0f, 777.0f) != 0.0f;
    for (unsigned char* base : dll) {  // The loader left the constructors alone; run the same entry in both.
        *reinterpret_cast<int*>(base + 0xf85c9c) = 41;
        (*reinterpret_cast<Constructor*>(base + 0xa390cc))();
        ++count, wrong += *reinterpret_cast<int*>(base + 0xdc4cf4) != 41;
    }
    ++count, wrong += after(0.0f, 0.0f, 777.0f) != 41.0f;
    for (int player = 0; player < 5; ++player) {
        const int a = (*reinterpret_cast<Rule*>(dll[0] + 0xadfb3c))(nullptr, nullptr, player);
        const int b = (*reinterpret_cast<Rule*>(dll[1] + 0xadfb3c))(nullptr, nullptr, player);
        ++count, wrong += a != 12 || b != 12 + player;
    }
    std::printf("bases %p %p, %d comparisons, %d wrong\n", static_cast<void*>(dll[0]), static_cast<void*>(dll[1]), count, wrong);
    return wrong != 0 || dll[0] == dll[1];
}
