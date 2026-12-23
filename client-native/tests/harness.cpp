// harness <original.dll> <patched.dll>: maps both (no DllMain, no imports) and compares the replaced functions.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cmath>
#include <cstdio>

using Envelope = float(__stdcall*)(float, float, float, float);
using Kind = int(__stdcall*)(int);

static LONG WINAPI report(EXCEPTION_POINTERS* e) {
    std::printf("exception %08lx at %p, access %08lx, esp %08lx\n", e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress,
                e->ExceptionRecord->NumberParameters > 1 ? e->ExceptionRecord->ExceptionInformation[1] : 0, e->ContextRecord->Esp);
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
    std::printf("loaded at %p and %p\n", static_cast<void*>(dll[0]), static_cast<void*>(dll[1]));
    const auto before = reinterpret_cast<Envelope>(dll[0] + 0xfc3c0), after = reinterpret_cast<Envelope>(dll[1] + 0xfc3c0);
    int count = 0, wrong = 0;
    const float steps[] = {-1.0f, 0.0f, 0.1f, 0.25f, 1.0f, 1.5f, 3.0f};
    for (float in : steps) for (float out : steps) for (float hold : steps) for (float t = -0.5f; t < 6.0f; t += 0.0625f) {
        const float a = before(in, out, hold, t), b = after(in, out, hold, t);
        ++count;
        if (!(std::fabs(a - b) <= 1e-5f * (1.0f + std::fabs(a)))) {
            if (++wrong < 5) std::printf("envelope(%g, %g, %g, %g): %g, ours %g\n", in, out, hold, t, a, b);
        }
    }
    const auto kindBefore = reinterpret_cast<Kind>(dll[0] + 0x6edd20), kindAfter = reinterpret_cast<Kind>(dll[1] + 0x6edd20);
    for (int k = -3; k < 10; ++k) ++count, wrong += kindBefore(k) != kindAfter(k);
    ++count, wrong += kindAfter(77) != 101;
    ++count, wrong += kindAfter(78) != 15;
    ++count, wrong += kindAfter(79) != 6;  // Calls a client function and reads a client variable, rebased.
    std::printf("bases %p %p, %d comparisons, %d wrong\n", static_cast<void*>(dll[0]), static_cast<void*>(dll[1]), count, wrong);
    return wrong != 0 || dll[0] == dll[1];
}
