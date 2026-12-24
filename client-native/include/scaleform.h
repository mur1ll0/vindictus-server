// The windows of client.dll 1.69 (HeroesGFxManager, 385f7ef0) for the panels of ours: calling a function of a film, showing and
// hiding a panel, and receiving what its film sends (FSCommand:<panel>).
#pragma once
#include "network169.h"

CLIENT(385f7ef0, void*, __cdecl, (void));                             // HeroesGFxManager
CLIENT(38589180, void*, __fastcall, (void* self, void*));             // IHeroesGFxDialogHandler: constructor
CLIENT(385895f0, bool, __fastcall, (void* self, void*));              // Third method of the dialogs: always true
CLIENT(38588ff0, short, __fastcall, (void* self, void*, const void* name, void* const* dialog));  // Map of the dialogs: add (copies the name)
CLIENT(389a00e0, void*, __cdecl, (void));                             // Texts of the language
CLIENT_DATA(38b8d94c, void*);                                         // Virtual table of IHeroesGFxDialogHandler

namespace scaleform {

inline int length(const char* text) {
    int count = 0;
    while (text[count]) ++count;
    return count;
}
inline bool same(const char* a, const char* b) {
    while (*a && *a == *b) ++a, ++b;
    return *a == *b;
}
// What follows `start` in the text, or nothing when it does not begin so.
inline const char* after(const char* text, const char* start) {
    while (*start)
        if (*text++ != *start++) return nullptr;
    return text;
}
struct Line {  // A text put together by us, always ended and never longer than its place.
    char text[256];
    int used = 0;
    Line() { text[0] = 0; }
    Line& add(const char* more) {
        while (more && *more && used < 255) text[used++] = *more++;
        text[used] = 0;
        return *this;
    }
};

// CUtlString over a text of ours: with -1 as growth the client neither changes nor frees it.
struct Text {
    const char* text;
    int room, growth, used;
};
inline Text as_text(const char* text) { return {text, length(text) + 1, -1, length(text) + 1}; }
inline const char* read(void* utl_string) {
    return client::field<int>(utl_string, 0xc) ? client::field<const char*>(utl_string, 0) : "";
}

struct Value {
    int type, unused;
    union {
        double number;
        bool flag;
    };
    Text text;
};
static_assert(sizeof(Value) == 0x20);
inline Value boolean(bool flag) {
    Value value = {2, 0, {0}, {}};
    value.flag = flag;
    return value;
}
inline Value number(double amount) { return {3, 0, {amount}, {}}; }
inline Value words(const char* text) { return {4, 0, {0}, as_text(text)}; }

constexpr int CALL = 4, SHOW = 8, IS_SHOWN = 9, MESSAGE = 15;
inline void call(const char* function, const Value* values = nullptr, int count = 0) {
    void* windows = client_385f7ef0();
    client::method<void(__fastcall*)(void*, void*, const char*, const Value*, int, void*)>(windows, CALL)(windows, nullptr, function, values, count, nullptr);
}
inline void call(const char* function, const Value& value) { call(function, &value, 1); }
inline void show(const char* panel, bool wanted) {
    void* windows = client_385f7ef0();
    client::method<void(__fastcall*)(void*, void*, const char*, bool)>(windows, SHOW)(windows, nullptr, panel, wanted);
}
inline bool shown(const char* panel) {
    void* windows = client_385f7ef0();
    return client::method<bool(__fastcall*)(void*, void*, const char*)>(windows, IS_SHOWN)(windows, nullptr, panel);
}
// Message with only the button that closes it, as 38275560 opens the one of the fishing dock.
inline void message(const char* title, const char* text) {
    void* windows = client_385f7ef0();
    client::method<void(__fastcall*)(void*, void*, const char*, const char*, int, void*, int)>(windows, MESSAGE)(windows, nullptr, title, text, 1, nullptr, 1);
}

// Text of the language in the code page the films get. A name without translation is answered as it is.
constexpr int FIND_TEXT = 3, TO_ANSI = 5;
inline const char* localized(const char* name, char* out, int size) {
    void* language = client_389a00e0();
    const wchar_t* wide = client::method<const wchar_t*(__fastcall*)(void*, void*, const char*)>(language, FIND_TEXT)(language, nullptr, name);
    if (!wide) return name;
    out[0] = 0;
    client::method<int(__fastcall*)(void*, void*, const wchar_t*, char*, int)>(language, TO_ANSI)(language, nullptr, wide, out, size);
    out[size - 1] = 0;
    return out;
}

// What a film sends to its panel: "OnShow", "OnHide" and the commands of its buttons.
using Receive = void(__fastcall*)(void* self, void*, void* movie, const char* panel, const char* command);
struct Dialog {
    unsigned char object[0x20];
    network::Table<3> table;
    // The object is ours and is never freed: its destructor does nothing.
    static void* __fastcall keep(void* self, void*, int) { return self; }
    void add(void* dialogs, const char* panel, Receive receive) {
        client_38589180(object, nullptr);
        table.copy(&data_38b8d94c);
        table.set(0, &Dialog::keep), table.set(1, receive), table.set(2, client_385895f0);
        client::field<void*>(object, 0) = table.pointer();
        const Text name = as_text(panel);
        void* self = object;
        client_38588ff0(dialogs, nullptr, &name, &self);
    }
};

}  // namespace scaleform
