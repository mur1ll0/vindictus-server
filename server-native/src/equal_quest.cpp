// The two variables that turn the equalized mode on (NA 180187650 reads equal_quest_mod; the three numbers came in a message of
// their own, that the engine.dll of the 1.69 does not have). See docs/future/na-content/ein-lacher-desenho.md, 3.2.
#include "../include/equal_quest.h"

using server::field;

SERVER(408bc700, void*, __fastcall, (void* variable, void*, const char* name, const char* value, int flags, const char* help, bool has_min, float min,
                                     bool has_max, float max, void(__cdecl* changed)(void* variable, const char* old)));
SERVER(40994f61, double, __cdecl, (const char* text));  // atof
SERVER(40993f57, void*, __cdecl, (void* object, int, const void* from, const void* to, int));
SERVER(407594d0, int, __fastcall, (void* numbers, void*, int which));
SERVER(40a05170, void, __cdecl, (void));                // Global constructor whose place in the table we share
using Print = void(__cdecl*)(const char* format, ...);
SERVER_DATA(40a372a4, Print);                           // Msg
SERVER_DATA(40c99c20, unsigned char);                   // CBaseEntity
SERVER_DATA(40ca7a68, unsigned char);                   // CHeroesPlayer

extern "C" {
int equal_quest_rules;
int equal_quest_numbers;
}

namespace equal_quest {

Factor factor;

namespace {
constexpr unsigned PARENT = 0x18, TEXT = 0x20, WHOLE = 0x2c;
constexpr int VARIABLE_WORDS = 0x50 / 4, NO_FLAGS = 0;
void* mode[VARIABLE_WORDS];
void* numbers[VARIABLE_WORDS];
bool made;

const char* text_of(void* variable) {
    const char* text = field<const char*>(field<void*>(variable, PARENT), TEXT);
    return text ? text : "";
}

bool same(const char* a, const char* b) {
    while (*a && *a == *b) ++a, ++b;
    return *a == *b;
}

void say(const char* when) {
    const char* what = !equal_quest_rules ? "off" : equal_quest_numbers ? "on" : "on, but the factor cannot be used: damage of the 1.69";
    data_40a372a4("equal_quest (%s): mode %s, factor \"%s\"\n", when, what, text_of(numbers));
}

void __cdecl changed(void* variable, const char* old) {
    refresh();
    if (!old || !same(old, text_of(variable))) say("changed");
}

// One number: digits, and maybe a point and more digits. Neither sign nor exponent, so it is never infinite nor a NaN.
bool number(const char*& at, float most, float* out) {
    constexpr int LONGEST = 24;
    char word[LONGEST + 1];
    int length = 0, digits = 0;
    bool point = false;
    while (*at == ' ') ++at;
    for (; *at && *at != ' '; ++at) {
        const bool digit = *at >= '0' && *at <= '9';
        if ((!digit && (*at != '.' || point)) || length == LONGEST) return false;
        point = point || !digit;
        digits += digit;
        word[length++] = *at;
    }
    word[length] = 0;
    if (!digits) return false;
    *out = static_cast<float>(server_40994f61(word));
    return *out <= most;
}
}  // namespace

bool read(const char* text, Factor* out) {
    constexpr float MOST_DAMAGE = 1e6f, MOST_LIFE = 1e9f;
    Factor f;
    if (!number(text, MOST_DAMAGE, &f.a) || !number(text, MOST_DAMAGE, &f.b) || !number(text, MOST_LIFE, &f.c)) return false;
    while (*text == ' ') ++text;
    if (*text || !(f.a >= 1.0f) || !(f.b > 0.0f)) return false;  // Only the whole part of `a` counts: 0.5 would do no damage.
    f.a = static_cast<float>(server::whole(f.a));
    f.c = static_cast<float>(server::whole(f.c));  // A whole number in the NA
    *out = f;
    return true;
}

void refresh() {
    if (!made) return;
    Factor found = {};
    const bool good = read(text_of(numbers), &found);
    factor = found;
    equal_quest_rules = field<int>(field<void*>(mode, PARENT), WHOLE);
    equal_quest_numbers = equal_quest_rules && good;
}

bool is_player(void* entity) {
    constexpr int IS_PLAYER = 99;
    return entity && server::method<bool(__fastcall*)(void*, void*)>(entity, IS_PLAYER)(entity, nullptr);
}
bool is_monster(void* entity) {
    constexpr int IS_NPC = 82;
    return entity && server::method<bool(__fastcall*)(void*, void*)>(entity, IS_NPC)(entity, nullptr);
}
void* hero(void* entity) { return is_player(entity) ? server_40993f57(entity, 0, &data_40c99c20, &data_40ca7a68, 0) : nullptr; }
int added(void* player, int stat) {
    constexpr unsigned NUMBERS = 0x21e8;
    return server_407594d0(static_cast<unsigned char*>(player) + NUMBERS, nullptr, stat);
}
int life_max(void* player) {
    constexpr int LIFE_MAX = 616;
    return server::method<int(__fastcall*)(void*, void*)>(player, LIFE_MAX)(player, nullptr);
}

}  // namespace equal_quest

SLOT(40a3a394, void, __cdecl, (void)) {
    using namespace equal_quest;
    server_40a05170();
    server_408bc700(mode, nullptr, "equal_quest_mod", "0", NO_FLAGS, "Equalized mode of the next battle (Ein Lacher).", false, 0.0f, false, 0.0f, changed);
    server_408bc700(numbers, nullptr, "equal_quest_factor", "", NO_FLAGS, "Numbers of the equalized mode: damage done, damage taken, life of reference.",
                    false, 0.0f, false, 0.0f, changed);
    made = true;
}

// The map is born (CServerGameDLL, ServerActivate): the log tells which mode this battle has.
ORIGINAL(40191da0, void, __fastcall, (void* game, void*, void* edicts, int count, int players));
REPLACE(40191da0, void, __fastcall, (void* game, void*, void* edicts, int count, int players)) {
    original_40191da0(game, nullptr, edicts, count, players);
    equal_quest::refresh();
    equal_quest::say("map");
}
