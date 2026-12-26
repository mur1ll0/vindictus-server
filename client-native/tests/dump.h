// The DLL as it is in memory, for the test that looks at the functions our tables hold (test_client_source.py, CallbackTest):
// its address and then the whole image, zeros where a page cannot be read.
#pragma once
#include <windows.h>
#include <cstdio>
#include <vector>

inline bool dump(const char* path, const unsigned char* dll) {
    const auto* header = reinterpret_cast<const IMAGE_NT_HEADERS*>(dll + reinterpret_cast<const IMAGE_DOS_HEADER*>(dll)->e_lfanew);
    std::vector<unsigned char> image(header->OptionalHeader.SizeOfImage);
    for (size_t at = 0; at < image.size(); at += 4096) ReadProcessMemory(GetCurrentProcess(), dll + at, image.data() + at, 4096, nullptr);
    std::FILE* file = std::fopen(path, "wb");
    if (!file) return false;
    const bool done = std::fwrite(&dll, sizeof(dll), 1, file) == 1 && std::fwrite(image.data(), 1, image.size(), file) == image.size();
    return std::fclose(file) == 0 && done;
}
