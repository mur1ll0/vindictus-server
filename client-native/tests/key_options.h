// What the player of a new class says to the list of the keys as it takes a weapon. Part of classes.cpp.
#pragma once

namespace keys {
constexpr int NOT_SET = 12345;
static int value;           // Of key_option_switch
static void* variable;
static std::vector<std::string> commands;
static const char* asked;   // Weapon the function of the 1.69 looked for
static void __fastcall set_value(void* self, void*, int to) { variable = self, value = to; }
static int __fastcall no_weapon(void*, void*, const char* name) { return asked = name, -1; }
static void __fastcall client_command(void*, void*, const char* text) { commands.push_back(text); }
}  // namespace keys

static int key_options(unsigned char* dll) {
    using namespace keys;
    int wrong = 0;
    auto check = [&](bool right, const char* what) { if (!right) ++wrong, std::printf("keys: %s (%d)\n", what, value); };
    static void* methods[256];
    methods[0x1c / 4] = reinterpret_cast<void*>(client_command);
    static void* engine[] = {methods};
    static unsigned char mine[0x5000], other[0x5000];
    void** const the_engine = reinterpret_cast<void**>(dll + 0xcd2f0c);
    void** const local = reinterpret_cast<void**>(dll + 0xcc83a4);
    void* const before[] = {*the_engine, *local};
    *the_engine = engine, *local = mine;
    answer(0x3888ce90, reinterpret_cast<void*>(no_weapon)), answer(0x3891d510, reinterpret_cast<void*>(set_value));
    // Through the table of the plain player, the one the new classes have.
    auto* take = (*reinterpret_cast<void(__fastcall**)(void*, void*, const char*, int)>(dll + 0xbb9fb8));
    auto takes = [&](unsigned char* player, int kind) {
        *reinterpret_cast<int*>(player + 0x18ec) = kind, value = NOT_SET, variable = nullptr, asked = nullptr, commands.clear();
        take(player, nullptr, "weapon_greatsword", 7);
        check(asked && !std::strcmp(asked, "weapon_greatsword") && commands.size() == 2, "the 1.69 still does its part");
        return value;
    };
    check(takes(mine, 11) == 110 && variable == dll + 0xe848a0, "the Miri has the row of her Fiery Evasion");
    check(takes(mine, 10) == -1, "the Delia has no row");
    for (int kind : {0, 1, 9, 12}) check(takes(mine, kind) == NOT_SET, "the other classes say it themselves");
    check(takes(other, 11) == NOT_SET, "the Miri of another player");
    *the_engine = before[0], *local = before[1];
    return wrong;
}
