// paths <datacache.dll> <rounds> [44]: the file names a datacache.dll makes from the headers of models of version 44
// and 45, or 44 only. Built for x64 it runs the DLL of the NA client, built for x86 the 1.69; the outputs must be equal.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>

struct Header {
    int id, version, checksum;
    char name[64];
    unsigned char rest[408 - 76];
    char long_name[260];
};

static void path(HMODULE dll, const Header* header, char* out, const char* extension) {
#ifdef _WIN64
    reinterpret_cast<void (*)(char*, const Header*, const char*)>(reinterpret_cast<char*>(dll) + 0x1cc50)(out, header, extension);
#else
    void* entry = reinterpret_cast<char*>(dll) + 0xb0f0;
    int kept = 0;
    __asm {
        push ebx
        push esi
        push edi
        mov ebx, 0x169
        mov esi, out
        mov edi, extension
        mov eax, entry
        push header
        call eax
        add esp, 4
        cmp ebx, 0x169
        jne lost
        cmp esi, out
        jne lost
        cmp edi, extension
        jne lost
        mov kept, 1
    lost:
        pop edi
        pop esi
        pop ebx
    }
    if (!kept) std::printf("registers lost\n"), ExitProcess(6);
#endif
}

int main(int argc, char** argv) {
    if (argc < 3) return 2;
    const HMODULE dll = LoadLibraryExA(argv[1], nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!dll) return std::printf("load failed: %lu\n", GetLastError()), 3;
    std::mt19937 random(45);
    const auto below = [&](int n) { return static_cast<int>(random() % n); };
    for (int round = 0; round < std::atoi(argv[2]); ++round) {
        Header header{0x54534449, argc > 3 || below(2) ? 44 : 45, 7};
        std::string name = "monster";
        const int size = header.version == 44 ? 10 + below(50) : 10 + below(240);
        while (static_cast<int>(name.size()) < size) name += "abcXYZ019_.-/\\ "[below(15)];
        if (below(8)) name.resize(name.size() < 4 ? 0 : name.size() - 4), name += ".mdl";
        std::memcpy(header.name, name.c_str(), min(name.size(), sizeof header.name));  // Cut without a final zero, as in the NA files.
        if (header.version == 45) std::memcpy(header.long_name, name.c_str(), name.size());
        char out[300] = {};
        path(dll, &header, out, below(2) ? ".vvd" : ".dx90.vtx");
        std::printf("%d %s\n", header.version, out);
    }
    std::fflush(stdout);
    ExitProcess(0);
}
