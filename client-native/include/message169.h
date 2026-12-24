// Messages of the server with a GUID of ours (category 0): who reads them. How they are made is in docs/future/na-content/ein-lacher-desenho.md, 5.
#pragma once
#include "client169.h"

CLIENT(3895de5d, void, __fastcall, (void* self, void*, const void* guid, void* handler));  // Handler of a message by its GUID (3895dacf jumps here)
CLIENT(381e6e80, void*, __fastcall, (void* self, void*, unsigned size, unsigned category));  // Makes a packet with its header, category and length
CLIENT(381e4f70, void, __fastcall, (void* self, void*, const void* guid));                 // Writes a GUID in it
CLIENT(381e6b10, void, __fastcall, (void* self, void*, void* other));                      // Another packet in its place; the one it had is freed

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
    // A text: its length and one more, 0 when there is none. One that does not fit makes the message not whole.
    bool text(char* out, unsigned room) {
        const unsigned size = count();
        out[0] = 0;
        if (!whole || size > room) return whole = false;
        unsigned used = 0;
        for (unsigned letter = 1; letter < size; ++letter) client::field<volatile char>(out, used++) = static_cast<char>(byte());
        out[used] = 0;
        return whole;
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

// The fields of a message of ours, after the byte that says the object is there. What does not fit makes it not whole, and it is not sent.
struct Body {
    unsigned char bytes[0x100];
    unsigned used = 0;
    bool whole = true;

    Body() { byte(1); }
    Body& byte(int value) {
        if (used == sizeof(bytes)) return whole = false, *this;
        bytes[used++] = static_cast<unsigned char>(value);
        return *this;
    }
    Body& number(int value) {
        for (int shift = 24; shift >= 0; shift -= 8) byte(value >> shift);
        return *this;
    }
    Body& text(const char* value) {
        int size = 0;
        while (value[size]) ++size;
        if (size > 0x7e) return whole = false, *this;  // The length would need more than a byte
        byte(size + 1);
        for (int i = 0; i < size; ++i) byte(value[i]);
        return *this;
    }
};

// The EndPointNetwork of the engine.dll 1.69 is there since the client starts: this says whether it has a live connection (423249c0). Its send
// (4231fd90) is protected and cannot be read, so nothing is given to it without one.
inline bool connected(void* network) {
    constexpr int CONNECTED = 11;
    return network && client::method<bool(__fastcall*)(void*, void*)>(network, CONNECTED)(network, nullptr);
}

// As 383a2fa0 does for a message of the 1.69 the server gave no number: category 0, the GUID and the object.
// False when it was not sent.
inline bool send(void* network, const Guid& guid, const Body& body) {
    constexpr int SEND = 17;
    if (!body.whole || !connected(network)) return false;
    struct {
        void* packet;
        int at;
    } writer;
    client_381e6e80(&writer, nullptr, sizeof(Guid) + body.used, 0);
    client_381e4f70(&writer, nullptr, &guid);
    client::copy(**static_cast<unsigned char***>(writer.packet) + writer.at, body.bytes, body.used);
    client::method<void(__fastcall*)(void*, void*, void*)>(network, SEND)(network, nullptr, writer.packet);
    client_381e6b10(&writer, nullptr, nullptr);
    return true;
}

}  // namespace message
