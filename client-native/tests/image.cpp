// image <patched DLL> <folders with its dependencies, separated by ;> <file>: loads any DLL of ours for real (its global constructors
// fill our tables) and writes its image.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include "dump.h"

int main(int argc, char** argv) {
    if (argc != 4) return 2;
    SetEnvironmentVariableA("PATH", argv[2]);
    const auto* dll = reinterpret_cast<const unsigned char*>(LoadLibraryA(argv[1]));
    if (!dll) return std::printf("load failed: %lu\n", GetLastError()), 3;
    return dump(argv[3], dll) ? 0 : 4;
}
