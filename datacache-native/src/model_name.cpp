// Models of version 45 (NA client). The 1.69 does not check the version of a .mdl and version 45 only adds, after the
// header of 408 bytes, the name of the model with room for 260 characters: the one inside the header is cut at 64.
// The 1.69 opens the .vvd and the .vtx of a model by that name, so a longer one never found them. NA 18001cc50.
#include "datacache169.h"

DATACACHE(10020c80, void, __cdecl, (const char* path, char* out, int size));  // The path without its extension.
DATACACHE(10020970, int, __cdecl, (char* out, int size, const char* format, ...));
DATACACHE(100208c0, void, __cdecl, (char* path, char separator));

namespace {
constexpr int MaxPath = 260;

struct Header {  // studiohdr_t.
    int id, version, checksum;
    char name[64];
    unsigned char rest[408 - 76];
    char long_name[MaxPath];  // Not in version 44.
};
static_assert(sizeof(Header) == 408 + MaxPath);

void __cdecl companion(const Header* header, char* out, const char* extension) {
    char name[MaxPath];
    datacache_10020c80(header->version == 44 ? header->name : header->long_name, name, MaxPath);
    datacache_10020970(out, MaxPath, "models/%s%s", name, extension);
    datacache_100208c0(out, '\\');
}
}  // namespace

// The original takes `out` in ESI and `extension` in EDI.
extern "C" __declspec(naked) void __cdecl replace_1000b0f0(const Header*) {
    __asm {
        push edi
        push esi
        push dword ptr [esp + 12]
        call companion
        add esp, 12
        ret
    }
}
