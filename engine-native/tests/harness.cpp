// harness <original.dll> <patched.dll>: maps both (no DllMain, no imports) and compares the replaced functions.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <random>

using Method = bool(__fastcall*)(int*, void*, int);
static int answer, calls;
static bool __fastcall overflow(int*, void*, int) { return ++calls, answer != 0; }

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
    const auto method = [&](int side, unsigned rva) { return reinterpret_cast<Method>(dll[side] + rva); };
    std::mt19937 random(169);
    const auto below = [&](int limit) { return static_cast<int>(random() % limit); };
    int count = 0, wrong = 0, allowed = 0, asked = 0;

    for (int round = 0; round < 20000; ++round) {
        int buffer[2][10] = {{0, below(40), 0, below(40), 0, below(8), 0, below(60), below(20), reinterpret_cast<int>(overflow)}};
        std::memcpy(buffer[1], buffer[0], sizeof buffer[0]);
        const int size = below(30);
        bool result[2];
        int used[2];
        answer = below(2);
        for (int i = 0; i < 2; ++i) calls = 0, result[i] = method(i, 0x440cb0)(buffer[i], nullptr, size), used[i] = calls;
        ++count, wrong += result[0] != result[1] || used[0] != used[1] || std::memcmp(buffer[0], buffer[1], sizeof buffer[0]) != 0;
        allowed += result[0], asked += used[0];
    }
    wrong += !allowed || allowed == 20000 || !asked;  // The cases must reach both answers and the callback.

    for (int element = -1; element < 6; ++element) {  // Four nodes of 0x38 bytes in a chain: previous at +0x30, next at +0x34.
        int nodes[2][4][14] = {}, list[2][8] = {};
        for (int i = 0; i < 2; ++i) {
            for (int n = 0; n < 4; ++n) nodes[i][n][12] = n - 1, nodes[i][n][13] = n < 3 ? n + 1 : -1;
            const int start[8] = {0, 0, 0, 0, 3, 0, 4, 4};
            std::memcpy(list[i], start, sizeof start);
            list[i][0] = reinterpret_cast<int>(nodes[i]);
            method(i, 0x1b9710)(list[i], nullptr, element);
            list[i][0] = 0;
        }
        ++count, wrong += std::memcmp(nodes[0], nodes[1], sizeof nodes[0]) != 0 || std::memcmp(list[0], list[1], sizeof list[0]) != 0;
        wrong += (list[0][6] == 3) != (element >= 0 && element < 4);
    }
    int ours[0x80] = {}, theirs[0x80] = {};  // The added case calls an engine function with an engine variable, rebased.
    method(1, 0x1b9710)(ours, nullptr, -2);
    method(0, 0x245110)(theirs, nullptr, 0x6c696146);
    ++count, wrong += std::memcmp(ours, theirs, sizeof ours) != 0 || !std::memchr(ours, 1, sizeof ours);
    std::printf("bases %p %p, %d comparisons, %d wrong\n", static_cast<void*>(dll[0]), static_cast<void*>(dll[1]), count, wrong);
    return wrong != 0 || dll[0] == dll[1];
}
