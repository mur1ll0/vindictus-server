// Messages of the server with a GUID of ours (category 0): who reads them. How they are made is in docs/future/na-content/ein-lacher-desenho.md, 5.
#pragma once
#include "client169.h"

CLIENT(3895de5d, void, __fastcall, (void* self, void*, const void* guid, void* handler));  // Handler of a message by its GUID (3895dacf jumps here)

namespace message {

// Data1, Data2 and Data3 as the processor keeps them; on the wire they go from the highest byte.
struct Guid {
    unsigned a;
    unsigned short b, c;
    unsigned char d[8];
};

// Reader of a message. It never goes past the end: a message that is not whole is thrown away.
struct Reader {
    const unsigned char *at, *end;
    bool whole;

    int byte() {
        if (at >= end) return whole = false, 0;
        return *at++;
    }
    int number() {
        unsigned value = 0;
        for (int i = 0; i < 4; ++i) value = value << 8 | static_cast<unsigned>(byte());
        return static_cast<int>(value);
    }
    // The numbers without sign of the protocol are written as UTF-8 writes a letter, up to six bytes (38224ea0).
    unsigned count() {
        const unsigned first = static_cast<unsigned>(byte());
        if (first < 0x80) return first;
        int more = 0;
        while (more < 6 && first & 0x40u >> more) ++more;
        if (!more || more > 5) return whole = false, 0;
        unsigned value = first & (0x3fu >> more);
        for (int i = 0; i < more; ++i) {
            const unsigned next = static_cast<unsigned>(byte());
            if ((next & 0xc0) != 0x80) return whole = false, 0;
            value = value << 6 | (next & 0x3f);
        }
        return value;
    }
};

// Goes to the first field of the object: 8 bytes of header, category (0), length, GUID, and the byte that says the object is there.
inline bool open(Reader& reader, void* packet) {
    constexpr int HEADER = 8, GUID = 16;
    const unsigned char* const* bytes = *static_cast<const unsigned char* const**>(packet);
    reader = {bytes[0], bytes[1], true};
    if (reader.end - reader.at < HEADER) return false;
    reader.at += HEADER;
    if (reader.count() != 0) return false;
    reader.count();
    if (!reader.whole || reader.end - reader.at < GUID) return false;
    reader.at += GUID;
    return reader.byte() == 1;
}

}  // namespace message
