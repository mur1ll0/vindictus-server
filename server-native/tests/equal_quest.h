// The equalized mode (Ein Lacher): with the mode off, damage, critical blows and potions are, bit for bit, those of the DLL
// without us; with it on, those of the formulas of the NA. Part of entities.cpp.
#pragma once
#include <cmath>
#include <string>

namespace equalized {
struct Entry { unsigned address; unsigned char bytes[5]; };
constexpr Entry ENTRIES[] = {  // What the functions we take over begin with in the DLL of the 1.69
    {0x408a7740, {0x83, 0xec, 0x58, 0x56, 0x57}}, {0x408a1040, {0x53, 0x8b, 0x1d, 0xcc, 0x72}}, {0x408a1130, {0x53, 0x8b, 0x1d, 0xc8, 0x72}},
    {0x40812400, {0x56, 0x8b, 0x74, 0x24, 0x10}}, {0x408122d0, {0x51, 0x80, 0x7c, 0x24, 0x0c}}, {0x408a83b0, {0x53, 0x55, 0x56, 0x57, 0xe8}},
    {0x4081f260, {0x51, 0x53, 0x55, 0x56, 0x57}}, {0x40520e20, {0x83, 0xec, 0x08, 0x56, 0x57}}, {0x40520c80, {0x51, 0x56, 0x57, 0x8b, 0xf1}},
    {0x40532920, {0x56, 0x8b, 0x74, 0x24, 0x08}}, {0x408522e0, {0x83, 0xec, 0x64, 0x56, 0x57}}, {0x405229a0, {0x55, 0x8b, 0xec, 0x83, 0xe4}},
    {0x404feee0, {0x83, 0xec, 0x14, 0x55, 0x8b}}, {0x404e0260, {0x83, 0xec, 0x10, 0x56, 0x57}}, {0x4051bf80, {0x83, 0xec, 0x1c, 0xa1, 0x48}},
    {0x40532710, {0x51, 0xd9, 0xe8, 0x56, 0xd9}}, {0x40684970, {0x8b, 0x44, 0x24, 0x08, 0x50}}, {0x40684350, {0x83, 0xec, 0x78, 0x56, 0x57}},
    {0x405573d0, {0x51, 0x56, 0x8b, 0xf1, 0x8b}}, {0x405540e0, {0x51, 0x56, 0x8b, 0xf1, 0x8b}}, {0x407409d0, {0x56, 0x8b, 0xf1, 0x8b, 0x0d}},
    {0x406d6ae0, {0xa1, 0x8c, 0x9f, 0xe3, 0x40}}, {0x4068f170, {0x51, 0x55, 0x8b, 0xe9, 0xe8}}, {0x4003e920, {0x81, 0xec, 0x34, 0x01, 0x00}},
    {0x40191da0, {0x80, 0x3d, 0xed, 0xee, 0xd6}},
};
constexpr int NUMERIC = 10;  // The first ones, whose results are compared with those of the DLL without us

// While it lives, those functions are the ones of the DLL.
struct Untouched {
    unsigned char ours[NUMERIC][5];
    Untouched() { for (int i = 0; i < NUMERIC; ++i) std::memcpy(ours[i], at<void*>(ENTRIES[i].address), 5), std::memcpy(at<void*>(ENTRIES[i].address), ENTRIES[i].bytes, 5); }
    ~Untouched() { for (int i = 0; i < NUMERIC; ++i) std::memcpy(at<void*>(ENTRIES[i].address), ours[i], 5); }
};

// The body the DLL had, as our function calls it: found by the way it begins, and replaced by a stand-in while this lives.
struct Body {
    unsigned char* found = nullptr;
    unsigned char before[5];
    Body(unsigned address, void* function) {
        const Entry* entry = nullptr;
        for (const Entry& e : ENTRIES) if (e.address == address) entry = &e;
        auto* code = at<unsigned char*>(address);
        const auto target = [](unsigned char* jump) { return jump + 5 + *reinterpret_cast<int*>(jump + 1); };
        code = target(code);
        const auto* headers = reinterpret_cast<IMAGE_NT_HEADERS*>(dll + reinterpret_cast<IMAGE_DOS_HEADER*>(dll)->e_lfanew);
        const IMAGE_SECTION_HEADER& last = IMAGE_FIRST_SECTION(headers)[headers->FileHeader.NumberOfSections - 1];  // Everything of ours
        auto* const from = dll + last.VirtualAddress;
        for (int i = 0; i < 400 && !found; ++i) {
            if (code[i] != 0xe8 && code[i] != 0xe9) continue;
            unsigned char* to = target(code + i);
            if (to > from && to < from + last.Misc.VirtualSize && !std::memcmp(to, entry->bytes, address == 0x406d6ae0 ? 1 : address == 0x405229a0 ? 5 : 3)) found = to;
        }
        check(found != nullptr, "the body of the DLL behind ours");
        if (!found) return;
        std::memcpy(before, found, 5);
        found[0] = 0xe9;
        *reinterpret_cast<int*>(found + 1) = static_cast<int>(static_cast<unsigned char*>(function) - found - 5);
    }
    ~Body() { if (found) std::memcpy(found, before, 5); }
};

struct Ten { unsigned char bits[10]; };
static int left_by_callee;
// Calls with these words on the stack; the answer is the whole register of the x87, or eax.
__declspec(noinline) static Ten call(void* function, void* self, const int* words, int count, bool number) {
    Ten answer = {};
    int before = 0, after = 0;
    __asm {
        mov edi, esp
        mov ecx, count
        mov esi, words
    next:
        dec ecx
        js pushed
        push dword ptr [esi + ecx * 4]
        jmp next
    pushed:
        mov before, esp
        mov ecx, self
        call function
        mov after, esp
        mov esp, edi
        cmp number, 0
        je whole
        fstp tbyte ptr answer
        jmp done
    whole:
        mov dword ptr answer, eax
    done:
    }
    left_by_callee = after - before;
    return answer;
}
static int bits(float value) { int out; return std::memcpy(&out, &value, 4), out; }
static int word(const void* p) { return static_cast<int>(reinterpret_cast<unsigned>(p)); }
__declspec(noinline) static float as_float(const Ten& ten) {
    float result;
    const unsigned char* from = ten.bits;
    __asm {
        mov eax, from
        fld tbyte ptr [eax]
        fstp result
    }
    return result;
}
static int as_int(const Ten& ten) { int out; return std::memcpy(&out, ten.bits, 4), out; }
static bool same(const Ten& a, const Ten& b) { return !std::memcmp(a.bits, b.bits, 10); }
static bool close(float a, float b) { return std::fabs(a - b) <= std::fabs(b) * 2e-6f; }

// --- A player and a monster, with only what these functions look at.
struct Someone {
    void* methods[1000];
    unsigned char body[0x4000];
    unsigned scrambled[128];
    int used;
    void* self() { return body; }
    template <typename T> T& field(unsigned offset) { return *reinterpret_cast<T*>(body + offset); }
    void hide(unsigned offset, int value) {  // {pointer to the value, pointer to the key}
        unsigned*& at_ = field<unsigned*>(offset);
        if (!at_) at_ = &scrambled[used], field<unsigned*>(offset + 4) = &scrambled[used + 1], used += 2;
        at_[1] = 0x5a, *at_ = static_cast<unsigned>(value) ^ 0x5a5a5a5au;
    }
    int hidden(unsigned offset) { return static_cast<int>(*field<unsigned*>(offset) ^ *reinterpret_cast<unsigned char*>(field<unsigned*>(offset + 4)) * 0x01010101u); }
};
static Someone player, monster, other;
static int life_most, own_balance, times_changed;
static int __fastcall yes(void*, void*) { return 1; }
static int __fastcall nothing(void*, void*) { return 0; }
static int __fastcall most_life(void*, void*) { return life_most; }
static int __fastcall monster_balance(void*, void*) { return own_balance; }
static void __fastcall something_changed(void*, void*, void*) { ++times_changed; }
static void* __fastcall own_self(void* self, void*) { return self; }
static unsigned* __fastcall own_handle(void* self, void*) { return reinterpret_cast<unsigned*>(static_cast<char*>(self) + 0x358); }
constexpr unsigned ADDED = 0x21e8 + 0xcc, LAST = 0x21e8 + 0x194, LIFE = 0x90, MOST_LIFE = 0x88, LEVEL = 0xb18;
static void make(Someone& who, bool is_player, unsigned handle) {
    std::memset(&who, 0, sizeof who);
    for (auto& m : who.methods) m = reinterpret_cast<void*>(nothing);
    *reinterpret_cast<void***>(who.body) = who.methods;
    who.methods[is_player ? 99 : 82] = reinterpret_cast<void*>(yes);
    who.methods[2] = reinterpret_cast<void*>(own_handle), who.methods[616] = reinterpret_cast<void*>(most_life), who.methods[406] = reinterpret_cast<void*>(monster_balance);
    if (!is_player) who.methods[88] = reinterpret_cast<void*>(own_self);  // What has a model, for the chance bonus of the player
    who.methods[138] = who.methods[140] = reinterpret_cast<void*>(something_changed);
    who.field<unsigned>(0x358) = handle;
    who.hide(LEVEL, is_player ? 95 : 100), who.hide(LIFE, 5000), who.hide(MOST_LIFE, 20000);
    if (is_player) for (int i = 0; i < 25; ++i) who.hide(ADDED + 8 * i, 0), who.hide(LAST + 8 * i, 0);
    who.field<int>(0x2eb8) = is_player;
    who.field<float>(0x2a0c) = who.field<float>(0x29fc) = who.field<float>(0x1f54) = who.field<float>(0x1f44) = 1.0f;
}
static void* __cdecl cast(void* object, int, const void*, const void* to, int) {
    if (!object) return nullptr;
    const bool is_player = static_cast<Someone*>(static_cast<void*>(static_cast<char*>(object) - offsetof(Someone, body)))->methods[99] == reinterpret_cast<void*>(yes);
    return to == at<void*>(0x40c9a0e0) || to == at<void*>(is_player ? 0x40ca7a68 : 0x40c9d068) ? object : nullptr;
}

// --- The game around them.
static bool player_formula;
static bool __fastcall feature(void*, void*, const char* name) { return !std::strcmp(name, "CombatFormula_PtoM") && player_formula; }
static int __fastcall feature_number(void*, void*, const char*) { return 0; }
static int __fastcall no_group(void*, void*, int) { return 0; }
static float __fastcall most_gap(void*, void*, const char*, const char*, int, int) { return 10000.0f; }
static int mode_of_game, asked_player, asked_stat, whole_defence;
static bool __cdecl is_mode(int mode) { return mode == mode_of_game; }
static float __cdecl difficulty() { return 1.25f; }
static int __fastcall edict_number(void*, void*, void*) { return 7; }
static int __fastcall number_in_party(void*, void*) { return 41; }
static int __fastcall number_of_server(void*, void*, int who, int stat) { return asked_player = who, asked_stat = stat, whole_defence; }
static float most_critical;
static float __fastcall critical_limit(void*, void*) { return most_critical; }
static void* local_player;
static void* __cdecl host() { return local_player; }
static void* __cdecl by_number(int i) { return i == 1 ? player.self() : i == 2 ? other.self() : nullptr; }

static std::string said, told_client;
static void __cdecl print(const char* format, ...) {
    char line[256];
    va_list list;
    va_start(list, format), vsprintf_s(line, format, list), va_end(list);
    said += line;
}
static void __cdecl client_command(void* engine_, void* edict, const char* format, ...) {
    char line[128];
    va_list list;
    va_start(list, format), vsprintf_s(line, format, list), va_end(list);
    told_client += (engine_ == *at<void**>(0x40d6ee50) && edict == player.field<void*>(0x178) ? "" : "to nobody: ") + std::string(line) + ";";
}

// --- The two variables, as the console changes them.
static unsigned char* variable(const char* name) {
    struct Command { void** table; Command* next; bool registered; const char* name; const char* help; int flags; };
    for (Command* c = *at<Command**>(0x40f7b024); c; c = c->next)
        if (c->name && !std::strcmp(c->name, name)) return reinterpret_cast<unsigned char*>(c);
    return nullptr;
}
static void change(const char* name, const char* value) {
    unsigned char* made = variable(name);
    if (!made) return;
    auto* own = *reinterpret_cast<unsigned char**>(made + 0x18);
    const std::string old = *reinterpret_cast<const char**>(own + 0x20) ? *reinterpret_cast<const char**>(own + 0x20) : "";
    static std::map<std::string, std::string> kept;
    kept[name] = value;
    *reinterpret_cast<const char**>(own + 0x20) = kept[name].c_str();
    *reinterpret_cast<int*>(own + 0x2c) = std::atoi(value);
    (*reinterpret_cast<void(__cdecl**)(void*, const char*)>(own + 0x40))(own, old.c_str());
}
static void mode(const char* factor, const char* on = "1") { change("equal_quest_factor", factor), change("equal_quest_mod", on); }

static unsigned dice = 12345;
static int any(int from, int to) { return dice = dice * 0x343fd + 0x269ec3, from + static_cast<int>((dice >> 8) % static_cast<unsigned>(to - from + 1)); }
static float part(float from, float to) { return from + (to - from) * static_cast<float>(any(0, 100000)) / 100000.0f; }
static void any_numbers() {
    for (int i = 0; i < 25; ++i) player.hide(ADDED + 8 * i, any(0, 3) ? any(0, 90) : any(-200, 4000)), player.hide(LAST + 8 * i, any(0, 3) ? any(0, 90) : any(0, 40000));
    player.field<float>(0x2a20) = any(0, 1) ? part(0, 1) : 0, player.field<int>(0x2a10) = any(0, 3000), player.field<int>(0x2a14) = any(0, 40);
    player.field<float>(0x2a24) = 0, player.field<float>(0x2a0c) = part(-0.2f, 2), player.field<float>(0x29fc) = part(-0.2f, 2);
    monster.field<float>(0x1f44) = part(0, 3), monster.field<int>(0x1f4c) = any(-10, 40), monster.field<float>(0x1f54) = part(0.5f, 1.5f);
    player.field<int>(0x3a2c) = 0;
    own_balance = any(-5, 120), life_most = any(500, 40000), player_formula = any(0, 3) != 0, mode_of_game = any(0, 9) ? 0 : 3, most_critical = part(0, 30);
}

struct Call { unsigned address; void* self; int words[8]; int count; bool number; int taken; };
static Call any_call(int kind) {
    void* const who[] = {player.self(), monster.self(), nullptr};
    void* a = who[kind & 1], * b = who[any(0, 4) ? 1 - (kind & 1) : any(0, 1)];
    switch (kind / 2) {
        case 0: return {0x408a7740, nullptr, {word(any(0, 20) ? a : nullptr), word(b), any(-50, 45000), any(0, 40000), any(0, 1 << 24), 0}, 6, true, 0};
        case 1: return {0x408a83b0, nullptr, {word(any(0, 20) ? a : nullptr), word(b), any(0, 3), bits(part(0, 60)), bits(part(0, 900)), bits(part(0, 3)), any(0, 1 << 24), bits(any(0, 2) ? 0 : part(0, 99))}, 8, true, 0};
        case 2: return {0x40812400, monster.scrambled, {bits(part(-0.3f, 1.5f)), word(a), word(b)}, 3, true, 12};
        case 3: return {0x408122d0, monster.scrambled, {word(a), any(0, 2)}, 2, true, 8};
        case 4: return {0x4081f260, player.self(), {any(0, 3)}, 1, false, 4};
        default: return {0x40532920, player.self(), {any(0, 24)}, 1, false, 4};
    }
}
static Ten make_call(const Call& c) { return call(at<void*>(c.address), c.self, c.words, c.count, c.number); }

static float roll(int balance, void* victim, int hit) {
    const int words[] = {balance, word(victim), hit};
    return as_float(call(at<void*>(0x408a1040), nullptr, words, 3, true));
}
static bool lucky(void* victim, int hit, float chance) {
    const int words[] = {word(victim), hit, bits(chance)};
    return as_int(call(at<void*>(0x408a1130), nullptr, words, 3, false)) & 0xff;
}
static int clamp(int value, int most) { return value < 0 ? 0 : value > most ? most : value; }

static int bodies;
static std::string arguments;
static int body_answer;
static int __fastcall body_0(void* self, void*) { return ++bodies, arguments = std::to_string(word(self)), body_answer; }
static int __fastcall body_1(void* self, void*, int a) { return ++bodies, arguments = std::to_string(word(self)) + "," + std::to_string(a), body_answer; }
static int __fastcall body_2(void* self, void*, int a, int b) { return ++bodies, arguments = std::to_string(word(self)) + "," + std::to_string(a) + "," + std::to_string(b), body_answer; }
static int __fastcall body_3(void* self, void*, int a, int b, int c) { return ++bodies, arguments = std::to_string(word(self)) + "," + std::to_string(a) + "," + std::to_string(b) + "," + std::to_string(c), body_answer; }
static int __fastcall body_4(void* self, void*, int a, int b, int c, int d) { return ++bodies, arguments = std::to_string(word(self)) + "," + std::to_string(a) + "," + std::to_string(b) + "," + std::to_string(c) + "," + std::to_string(d), body_answer; }
static int __cdecl body_c2(int a, int b) { return ++bodies, arguments = std::to_string(a) + "," + std::to_string(b), body_answer; }
static bool revives;
static int __cdecl body_revive(int a, int b, int c) {  // Fills the skill points as the DLL does, through the virtual method
    ++bodies, arguments = std::to_string(a) + "," + std::to_string(b) + "," + std::to_string(c);
    const int words[] = {bits(500.0f), 0}, others[] = {bits(20.0f), 0};
    if (revives) call(at<void*>(0x40532710), player.self(), words, 2, false), call(at<void*>(0x40532710), player.self(), others, 2, false);
    return 0;
}
struct Words { const char* text; int capacity, grows, length; };  // CUtlString
static const char* __fastcall text_of(Words* self, void*) { return self->length ? self->text : ""; }
static std::string thinks;
static int __fastcall set_think(void* self, void*, void* think, float when, const char* context) { return thinks += self == monster.self() && !context ? "thinks " + std::to_string(word(think)) + " " + std::to_string(static_cast<int>(when)) + ";" : "wrong;", 0; }
static void __fastcall set_next_think(void* self, void*, float when, const char* context) { thinks += self == monster.self() && !context ? "at " + std::to_string(static_cast<int>(when)) + ";" : "wrong;"; }
static std::string filled;
static int __fastcall body_fill(void*, void*, float points, int) { return filled += std::to_string(static_cast<int>(points)) + ";", 0; }
static int group_part;
static int __fastcall body_group(void*, void*) { return other.hide(LIFE, 5000 + group_part), 0; }
static void* owner, * data;
static void* __fastcall owner_of(void*, void*) { return owner; }
static void* __fastcall data_of(void*, void*) { return data; }
static int __fastcall life_at_level(void*, void*, int level) { return level == 95 ? 300 : -1; }

static void the_variables() {
    for (const char* name : {"equal_quest_mod", "equal_quest_factor"}) {
        unsigned char* made = variable(name);
        check(made != nullptr, name);
        if (made) check(*reinterpret_cast<int*>(made + 0x14) == 0 && *reinterpret_cast<unsigned char**>(made + 0x18) == made && *reinterpret_cast<void**>(made + 0x40) != nullptr, "variable without flags, that tells when it changes");
    }
    said.clear(), mode("20 30.5 21000");
    check(said.find("factor \"20 30.5 21000\"") != std::string::npos && said.find("(changed): mode on, factor") != std::string::npos, "the log tells the change");
    said.clear(), change("equal_quest_mod", "1"), check(said.empty(), "and nothing when the value is the same");
    std::string wrong_ones;
    for (const char* bad : {"", " ", "20", "20 30", "0 30 1", "0.9 30 1", "20 0 1", "20 0.0 1", "-20 30 1", "20 -30 1", "20 30 -1", "nan 30 1", "inf 30 1", "1e3 30 1", "20 30 1 5", "20 30 x", "20,30,1", "2.0.0 30 1", ". 30 1", "20 . 1",
                            "9999999 30 1", "20 9999999 1", "20 30 99999999999", "11111111111111111111111111 30 1", "20 30 1a"}) {
        said.clear(), change("equal_quest_factor", "7 7 7"), said.clear(), change("equal_quest_factor", bad);
        if (said.find("cannot be used") == std::string::npos) wrong_ones += std::string("[") + bad + "]";
    }
    if (!wrong_ones.empty()) std::printf("equal: accepted %s\n", wrong_ones.c_str());
    check(wrong_ones.empty(), "a factor that is missing or wrong is refused");
    for (const char* good : {"1 0.1 0", " 20  30.25 21000 ", "43.6 100 21000.5", "1000000 1000000 999999999"}) {
        change("equal_quest_factor", "x"), said.clear(), change("equal_quest_factor", good);
        check(said.find("mode on, factor") != std::string::npos, good);
    }
    // The map is born.
    const unsigned char kept = *at<unsigned char*>(0x40d6eeed);
    *at<unsigned char*>(0x40d6eeed) = 1;
    const int words[] = {1, 2, 3};
    for (const char* on : {"1", "0"}) {
        mode("20 30 21000", on), said.clear();
        call(at<void*>(0x40191da0), nullptr, words, 3, false);
        check(said == std::string("equal_quest (map): mode ") + (*on == '1' ? "on" : "off") + ", factor \"20 30 21000\"\n" && left_by_callee == 12, "the log tells the mode of the map");
    }
    *at<unsigned char*>(0x40d6eeed) = kept;
}

static void as_the_dll() {
    struct { const char* factor, * on, * what; bool all; } off[] = {
        {"", "0", "never set", true}, {"20 30 21000", "0", "mode 0", true}, {"20 30 21000", "", "mode empty", true}, {"20 30 21000", "x", "mode wrong", true}, {"20 zero 1", "1", "factor wrong", false}};
    for (auto& o : off) {
        mode(o.factor, o.on);
        int different = 0, stack = 0, done = 0;
        for (int i = 0; i < 24000; ++i) {
            any_numbers();
            const Call c = any_call(i % 12);
            const Ten ours = make_call(c);
            stack += left_by_callee != c.taken;
            Ten dll_s;
            { Untouched dll_only; dll_s = make_call(c); }
            stack += left_by_callee != c.taken;
            if (!same(ours, dll_s) && !different++) std::printf("equal: %s %08x %g instead of %g\n", o.what, c.address, as_float(ours), as_float(dll_s));
            ++done;
        }
        // Potions: the life left behind.
        for (int i = 0; o.all && i < 4000; ++i) {
            any_numbers(), owner = player.self();
            const int before = any(1, life_most), value = any(0, 20000), words[] = {i & 1 ? bits(part(0, 20000)) : value};
            const unsigned address = i & 1 ? 0x40520e20 : 0x40520c80;
            player.hide(LIFE, before), call(at<void*>(address), monster.scrambled, words, 1, false);
            stack += left_by_callee != 4;
            const int ours = player.hidden(LIFE);
            { Untouched dll_only; player.hide(LIFE, before), call(at<void*>(address), monster.scrambled, words, 1, false); }
            different += ours != player.hidden(LIFE), ++done;
        }
        std::printf("equal: %s: %d results, %d different from the DLL, %d with another stack\n", o.what, done, different, stack);
        check(!different && !stack, "with the mode off the numbers are the ones of the DLL");
    }
}

// The coefficient of the DLL without the balance: what it gives to a player whose balance is 100, and without the chance bonus.
static float of_the_dll(const int* blow) {
    Untouched dll_only;
    auto* const most = *at<unsigned**>(0x40f79554);
    const unsigned before = *most;
    const int last = player.hidden(LAST + 8 * 19), added = player.hidden(ADDED + 8 * 19);
    const float chance = player.field<float>(0x2a20);
    *most = 100u ^ **at<unsigned char**>(0x40f79558) * 0x01010101u;
    player.hide(LAST + 8 * 19, 100), player.hide(ADDED + 8 * 19, 0), player.field<float>(0x2a20) = 0;
    const float answer = as_float(call(at<void*>(0x408a7740), nullptr, blow, 6, true));
    player.hide(LAST + 8 * 19, last), player.hide(ADDED + 8 * 19, added), player.field<float>(0x2a20) = chance;
    *most = before;
    return answer;
}

static void damage_done_and_taken() {
    mode("21.9 33.5 21000");
    const int most = static_cast<int>(**at<unsigned**>(0x40f79554) ^ **at<unsigned char**>(0x40f79558) * 0x01010101u);
    int bad = 0, stack = 0, rolled = 0, lucks = 0, bare = 0;
    float least = 1e9f, greatest = 0;
    for (int i = 0; i < 6000; ++i) {
        any_numbers(), mode_of_game = 0;
        const int attack = any(0, 2) ? any(1, 30000) : any(-20, 0), defence = any(0, 40000), hit = any(0, 1 << 24);
        const int stat = player.hidden(LAST + 8 * 19) + player.hidden(ADDED + 8 * 19), balance = clamp(stat, most);
        player.field<float>(0x2a20) = 0;
        const int blow[] = {word(player.self()), word(monster.self()), attack, defence, hit, word(monster.scrambled)};
        float expected = attack > 0 ? of_the_dll(blow) + 21.0f : 21.0f;
        bare += attack <= 0;
        float before = 1;
        if (balance != 100) before = expected, expected *= roll(balance, monster.self(), hit), ++rolled;
        expected += static_cast<float>(static_cast<float>(most - balance) * before * 0.005);
        const float ours = as_float(call(at<void*>(0x408a7740), nullptr, blow, 6, true));
        stack += left_by_callee != 0;
        if (!close(ours, expected) && !bad++) std::printf("equal: done %g instead of %g (attack %d, balance %d)\n", ours, expected, attack, balance);
        least = ours < least ? ours : least, greatest = ours > greatest ? ours : greatest;
    }
    std::printf("equal: damage done, 6000 blows, %d wrong, %d without attack, %d rolled, from %g to %g, most balance %d\n", bad, bare, rolled, least, greatest, most);
    check(!bad && !stack && bare > 1000 && least > 0 && greatest < 200, "coefficient of the player: the one of the 1.69, plus the whole part of a, with the missing balance halved");

    // The chance bonus of the player: more attack and more balance.
    bad = 0;
    for (int i = 0; i < 2000; ++i) {
        any_numbers(), mode_of_game = 0, player.field<float>(0x2a20) = part(0.05f, 0.95f), player.field<int>(0x2a10) = any(500, 3000);
        const int hit = any(0, 1 << 24), bonus = player.field<int>(0x2a10), more = player.field<int>(0x2a14);
        const int blow[] = {word(player.self()), word(monster.self()), 500 - bonus, 5000, hit, 0};  // With the bonus the attack is 500
        const int with_bonus[] = {blow[0], blow[1], 500, 5000, hit, 0};
        const bool luck = lucky(monster.self(), hit, player.field<float>(0x2a20));
        const int balance = clamp(player.hidden(LAST + 8 * 19) + player.hidden(ADDED + 8 * 19), most), with = luck ? clamp(balance + more, most) : balance;
        float expected = luck ? of_the_dll(with_bonus) + 21.0f : 21.0f, before = 1;
        if (with != 100) before = expected, expected *= roll(with, monster.self(), hit);
        expected += static_cast<float>(static_cast<float>(most - balance) * before * 0.005);
        const float ours = as_float(call(at<void*>(0x408a7740), nullptr, blow, 6, true));
        if (!close(ours, expected) && !bad++) std::printf("equal: lucky %g instead of %g\n", ours, expected);
        lucks += luck;
    }
    check(!bad && lucks > 500 && lucks < 1500, "chance bonus of the player: attack and balance");

    bad = 0;
    for (int i = 0; i < 3000; ++i) {
        any_numbers(), whole_defence = any(0, 40000), asked_player = 0;
        const int defence = any(0, 40000), hit = any(0, 1 << 24), blow[] = {word(monster.self()), word(player.self()), any(0, 50000), defence, hit, 0};
        float expected = 33.5f + static_cast<float>(whole_defence - defence) * 0.00506f;
        const int balance = clamp(own_balance > 100 ? 100 : own_balance, most);
        if (own_balance > 0) expected *= roll(balance, player.self(), hit), expected = expected < 0 ? 0 : expected;
        const float ours = as_float(call(at<void*>(0x408a7740), nullptr, blow, 6, true));
        if ((std::fabs(ours - expected) > 1e-4f || asked_player != 41 || asked_stat != 2) && !bad++) std::printf("equal: taken %g instead of %g\n", ours, expected);
    }
    check(!bad, "coefficient of the monster: b and the armour lost");

    // Between two monsters, and without anybody, nothing changes.
    bad = 0;
    for (int i = 0; i < 1000; ++i) {
        any_numbers();
        const int blow[] = {i & 1 ? word(monster.self()) : 0, word(monster.self()), any(0, 50000), any(0, 40000), any(0, 1 << 24), 0};
        const Ten ours = call(at<void*>(0x408a7740), nullptr, blow, 6, true);
        Untouched dll_only;
        bad += !same(ours, call(at<void*>(0x408a7740), nullptr, blow, 6, true));
    }
    check(!bad, "blows without the player are the ones of the DLL");
}

// Runs the call of the DLL that asks for the additional damage; right after it there is a return, put by the test.
__declspec(noinline) static int additional_damage(void* place, void* self) {
    int answer = 0;
    __asm {
        push offset back
        mov eax, self
        jmp place
    back:
        mov answer, eax
    }
    return answer;
}

static void critical_and_life() {
    mode("20 30 21000");
    int bad = 0, tested = 0;
    for (int i = 0; i < 4000; ++i) {
        any_numbers(), mode_of_game = 0;
        const bool by_player = i & 1;
        Someone& a = by_player ? player : monster, & v = by_player ? monster : player;
        const float chance = part(-0.2f, 1.2f);
        const int test[] = {bits(chance), word(a.self()), word(v.self())};
        const Ten ours = call(at<void*>(0x40812400), monster.scrambled, test, 3, true);
        const bool stack = left_by_callee == 12;
        Ten dll_s;
        { Untouched dll_only; dll_s = call(at<void*>(0x40812400), monster.scrambled, test, 3, true); }
        const int resists = by_player ? monster.field<int>(0x1f4c) : player.hidden(LAST + 8 * 18) + player.hidden(ADDED + 8 * 18);
        float p = chance - (by_player ? static_cast<float>(player.hidden(ADDED + 8 * 16)) / 100.0f : 0);
        if (resists > 0) p -= static_cast<float>(resists) / 100.0f;
        const float limit = by_player ? 0.5f + most_critical / 100.0f : 0.5f;
        p = p > limit ? limit : p < 0.01f ? 0.01f : p;
        const float m = by_player ? static_cast<float>(player.hidden(LAST + 8 * 17) + player.hidden(ADDED + 8 * 17)) / 100.0f : monster.field<float>(0x1f44);
        const float r = std::fmin(p, (1.25f * m - 1) / (2 * m)), expected = m > 0 ? (0.25f - r) * m + m : m;
        // The same blow, critical and not: only the multiplier is between them.
        player.field<float>(0x29fc) = player.field<float>(0x2a0c) = 1, monster.field<float>(0x1f54) = 1;
        int blow[] = {word(a.self()), word(v.self()), 0, bits(10), bits(100), bits(1), 5, 0};
        const float plain = as_float(call(at<void*>(0x408a83b0), nullptr, blow, 8, true));
        blow[2] = 1;
        const float critical = as_float(call(at<void*>(0x408a83b0), nullptr, blow, 8, true));
        const bool floor = !by_player && plain * expected < 20;  // A monster does 10 at least... in the DLL, not here
        if ((!same(ours, dll_s) || !stack || std::fabs(critical / plain - expected) > std::fabs(expected) * 1e-4f + 1e-5f) && !floor && !bad++)
            std::printf("equal: critical %g instead of %g (m %g, p %g, by player %d)\n", critical / plain, expected, m, p, by_player);
        ++tested;
        // What the monster does is a part of the life of who takes it.
        if (by_player) continue;
        float without;
        { Untouched dll_only; blow[2] = 0, without = as_float(call(at<void*>(0x408a83b0), nullptr, blow, 8, true)); }
        if (!close(plain, without * (static_cast<float>(life_most) / 21000.0f)) && !bad++) std::printf("equal: life %g, %g without the mode, most %d\n", plain, without, life_most);
    }
    std::printf("equal: critical blows, %d tested, %d wrong\n", tested, bad);
    check(!bad, "critical multiplier of the mode, and damage taken as a part of the life");
    // A critical blow before any test; c = 0; the player hurt by nobody.
    make(other, false, 0x99), other.field<float>(0x1f44) = 2.0f, any_numbers(), player.field<float>(0x29fc) = 1, other.field<float>(0x1f54) = 1, life_most = 10500;
    int blow[] = {word(other.self()), word(player.self()), 1, bits(10), bits(100), bits(1), 5, 0};
    const float unknown = as_float(call(at<void*>(0x408a83b0), nullptr, blow, 8, true));
    blow[2] = 0;
    const float plain = as_float(call(at<void*>(0x408a83b0), nullptr, blow, 8, true));
    check(close(unknown / plain, 2.5f), "an attacker never tested has no chance to discount");
    blow[0] = 0;
    const float fallen = as_float(call(at<void*>(0x408a83b0), nullptr, blow, 8, true));
    change("equal_quest_factor", "20 30 0");
    check(close(as_float(call(at<void*>(0x408a83b0), nullptr, blow, 8, true)), fallen * 2), "c = 0 leaves the damage taken alone");

    // The attack is what the effects add; the additional damage does not count.
    mode("20 30 21000");
    any_numbers(), player.hide(LAST, 20000), player.hide(ADDED, 700), player.hide(LAST + 8 * 15, 80), player.hide(ADDED + 8 * 15, 5);
    const int action[] = {1}, first[] = {0}, additional[] = {15};
    check(as_int(call(at<void*>(0x4081f260), player.self(), action, 1, false)) == 700 && left_by_callee == 4, "attack given by the effects only");
    check(as_int(call(at<void*>(0x40532920), player.self(), first, 1, false)) == 20700 && as_int(call(at<void*>(0x40532920), player.self(), additional, 1, false)) == 85, "whoever else asks gets the whole number");
    // The place in 408a8940 that asks for the additional damage: mov ecx, player; push 0xf; call; what follows is replaced by a return.
    auto* place = at<unsigned char*>(0x408a9196);
    unsigned char before[16];
    DWORD old;
    VirtualProtect(place, 16, PAGE_EXECUTE_READWRITE, &old);
    std::memcpy(before, place + 9, 3), place[9] = 0xc3;
    const int in_mode = additional_damage(place, player.self());
    change("equal_quest_mod", "0");
    const int common = additional_damage(place, player.self());
    std::memcpy(place + 9, before, 3);
    check(in_mode == 0 && common == 85, "additional damage");
}

static void life_of_monsters_and_potions() {
    const int words[] = {word(monster.self()), word("npc"), word("general")};
    struct { int last, added, most; } cases[] = {{0, 0, 100000}, {50, 0, 110000}, {60, 30, 112000}, {500, 0, 120000}, {-40, 0, 100000}};
    for (const char* on : {"1", "0"}) {
        mode("not numbers", on);
        Body body(0x408522e0, reinterpret_cast<void*>(body_3));
        local_player = player.self();
        for (auto& c : cases) {
            player.hide(LAST + 8 * 14, c.last), player.hide(ADDED + 8 * 14, c.added), monster.hide(MOST_LIFE, 100000), monster.field<int>(0x80) = 100000;
            times_changed = 0, body_answer = 1, bodies = 0;
            const int answer = as_int(call(at<void*>(0x408522e0), monster.scrambled, words, 3, false));
            const int expected = *on == '1' ? c.most : 100000;
            check(answer == 1 && bodies == 1 && left_by_callee == 12 && std::abs(monster.hidden(MOST_LIFE) - expected) <= 1 && monster.field<int>(0x80) == monster.hidden(MOST_LIFE) && times_changed == (expected != 100000), "life of the monster");
            check(monster.hidden(LIFE) == 5000, "only the most changes");
        }
        body_answer = 0, call(at<void*>(0x408522e0), monster.scrambled, words, 3, false);
        monster.hide(MOST_LIFE, 100000);
        body_answer = 0, call(at<void*>(0x408522e0), monster.scrambled, words, 3, false);
        check(monster.hidden(MOST_LIFE) == 100000, "a monster without a row stays as it is");
    }
    local_player = nullptr;
    mode("", "1");
    owner = player.self();
    for (unsigned address : {0x40520e20u, 0x40520c80u}) {
        life_most = 20000, player.hide(LIFE, 1000);
        const int value[] = {address == 0x40520e20 ? bits(1500.9f) : 1500};
        call(at<void*>(address), monster.scrambled, value, 1, false);
        check(player.hidden(LIFE) == 5200 && left_by_callee == 4, "potion of 1500 with 20000 of life gives 4200");
        life_most = 3000, player.hide(LIFE, 2500), call(at<void*>(address), monster.scrambled, value, 1, false);
        check(player.hidden(LIFE) == 3000, "and never more than the life");
    }
    // The party: 5% of 20000 and 300 for the level 95, 1300 that count as 3640.
    make(other, true, 0x77), life_most = 20000, group_part = 1300;
    Someone& item = monster;
    item.hide(0xd8, bits(0.05f)), data = item.self();
    Body body(0x405229a0, reinterpret_cast<void*>(body_group));
    player.hide(LIFE, 1000), other.hide(LIFE, 5000), call(at<void*>(0x405229a0), monster.scrambled, nullptr, 0, false);
    check(player.hidden(LIFE) == 1000 && other.hidden(LIFE) == 8640 && other.field<int>(0x84) == 8640, "potion of the party");
    change("equal_quest_mod", "0"), other.hide(LIFE, 5000), call(at<void*>(0x405229a0), monster.scrambled, nullptr, 0, false);
    check(other.hidden(LIFE) == 6300, "potion of the party out of the mode");
}

static void the_score() {
    void* const* training = at<void* const*>(0x40e3f100);
    int& in_training = *reinterpret_cast<int*>(static_cast<char*>(*training) + 0x2c);
    const int kept = in_training;
    static unsigned char counts[0x80], record[0x40];
    *reinterpret_cast<void**>(record + 0x24) = counts, *reinterpret_cast<void**>(record + 0x28) = player.self();
    player.field<void*>(0x178) = counts;
    const int words[] = {word(player.self())};
    const auto play = [&] {
        std::memset(counts, 0, sizeof counts), told_client.clear();
        bool stack = true;
        call(at<void*>(0x40681dc0), record, words, 1, false), stack = stack && left_by_callee == 4;
        call(at<void*>(0x40681dc0), record, words, 1, false);
        call(at<void*>(0x40681f90), record, words, 1, false), stack = stack && left_by_callee == 4;
        call(at<void*>(0x406820b0), record, nullptr, 0, false), stack = stack && left_by_callee == 0;
        check(stack && *reinterpret_cast<int*>(counts + 0x48) == 1 && *reinterpret_cast<int*>(counts + 0x50) == 0, "the DLL counts blows and falls");
        return told_client;
    };
    const std::string all = "practice_mode_set_hit 1;practice_mode_set_hit 2;practice_mode_set_death 1;practice_mode_set_hit 0;";
    in_training = 0, mode("", "0"), check(play().empty(), "the client is not told in a common battle");
    mode("", "1"), check(play() == all, "the client is told in the mode");
    in_training = 1, check(play() == all, "once, in the training"), mode("", "0"), check(play() == all, "training as it was");
    in_training = kept, player.field<void*>(0x178) = nullptr;
}

static void the_rules() {
    static struct { int first; Words name; } effect;
    const int apply[] = {word(&effect), 2, 3, 4};
    struct { unsigned address; void* body; int words, taken, off; } simple[] = {
        {0x40684970, reinterpret_cast<void*>(body_c2), 2, 0, 1}, {0x40684350, reinterpret_cast<void*>(body_c2), 2, 0, 1}, {0x405573d0, reinterpret_cast<void*>(body_0), 0, 0, 1},
        {0x405540e0, reinterpret_cast<void*>(body_0), 0, 0, 1}, {0x407409d0, reinterpret_cast<void*>(body_0), 0, 0, 1}, {0x406d6ae0, reinterpret_cast<void*>(body_0), 0, 0, 1}, {0x4068f170, reinterpret_cast<void*>(body_0), 0, 0, 1}};
    for (const char* on : {"1", "0"}) {
        const bool in_mode = *on == '1';
        mode("", on);
        const int two[] = {11, 22};
        for (auto& s : simple) {
            Body body(s.address, s.body);
            bodies = 0, body_answer = 1;
            const int answer = as_int(call(at<void*>(s.address), player.self(), two, s.words, false));
            const std::string expected = s.words ? "11,22" : std::to_string(word(player.self()));
            const bool answers = s.address != 0x40684970 && s.address != 0x40684350 && s.address != 0x4068f170;
            if (s.address == 0x406d6ae0) arguments = expected;
            if (!(bodies == !in_mode && left_by_callee == s.taken && (in_mode || arguments == expected) && (!answers || (answer & 0xff) == !in_mode))) std::printf("equal: rule %08x\n", s.address), check(false, "what the mode skips");
            else check(true, "");
        }
        {
            Body body(0x404feee0, reinterpret_cast<void*>(body_4));
            struct { const char* name; bool refused; } effects[] = {{"weapon_stim_lvl3", true}, {"buff_powerup_comback", true}, {"weapon_sti", false}, {"buff_powerup", false}, {"", false}};
            for (auto& e : effects) {
                effect.name = {e.name, 64, 0, static_cast<int>(std::strlen(e.name))}, bodies = 0, body_answer = 9;
                const int answer = as_int(call(at<void*>(0x404feee0), monster.scrambled, apply, 4, false));
                const bool refused = e.refused && in_mode;
                check(answer == (refused ? -1 : 9) && bodies == !refused && left_by_callee == 16 && (refused || arguments == std::to_string(word(monster.scrambled)) + "," + std::to_string(word(&effect)) + ",2,3,4"), "stimulants");
            }
        }
        {
            Body body(0x404e0260, reinterpret_cast<void*>(body_0));
            bodies = 0, thinks.clear();
            call(at<void*>(0x404e0260), monster.self(), nullptr, 0, false);
            check(bodies == 1 && left_by_callee == 0 && thinks == (in_mode ? "thinks 0 0;at -1;" : ""), "torch");
        }
        {
            Body body(0x4051bf80, reinterpret_cast<void*>(body_revive)), fill(0x40532710, reinterpret_cast<void*>(body_fill));
            for (const char* item : {"cash_revive", "cash_revive_equal_quest_1", static_cast<const char*>(nullptr)}) {
                const int words[] = {5, word(item), 6};
                revives = true, filled.clear(), bodies = 0;
                call(at<void*>(0x4051bf80), nullptr, words, 3, false);
                const bool full = !in_mode || (item && std::strstr(item, "equal"));
                check(bodies == 1 && left_by_callee == 0 && arguments == "5," + std::to_string(word(item)) + ",6" && filled == (full ? "500;20;" : "20;"), "revived by an item");
            }
            const int words[] = {bits(500.0f), 1};
            filled.clear(), call(at<void*>(0x40532710), player.self(), words, 2, false);
            check(filled == "500;" && left_by_callee == 8, "the same points given by something else");
        }
        {
            Body body(0x4003e920, reinterpret_cast<void*>(body_1));
            for (int id : {0x4a, 0x4b, 0x4c, 0x4d}) for (int activity : {1, 7, 11, 8, 3}) for (Someone* who : {&monster, &player}) {
                const int event[] = {id, 0}, words[] = {word(event)};
                who->field<int>(0xd34) = activity, bodies = 0;
                call(at<void*>(0x4003e920), who->self(), words, 1, false);
                const bool ignored = in_mode && who == &monster && (id == 0x4b || id == 0x4c) && (activity == 7 || activity == 11);
                check(bodies == !ignored && left_by_callee == 4, "hit boxes of who walks");
            }
        }
    }
}

static void run() {
    transformed::Standins stand;
    make(player, true, 0x51), make(monster, false, 0x62), make(other, true, 0x77);
    static void* features[64], * server_methods[64];
    static void* features_object[] = {features}, * server_object[] = {server_methods};
    for (auto& m : features) m = reinterpret_cast<void*>(no_group);
    for (auto& m : server_methods) m = reinterpret_cast<void*>(nothing);
    features[6] = reinterpret_cast<void*>(feature), features[7] = reinterpret_cast<void*>(feature_number), server_methods[16] = reinterpret_cast<void*>(number_of_server);
    // The test of the transformation leaves the host transformed; in a replay it does not count
    static void* game_methods[32], * game_object[] = {game_methods};
    for (auto& m : game_methods) m = reinterpret_cast<void*>(nothing);
    game_methods[13] = reinterpret_cast<void*>(yes);
    void* const game = *at<void**>(0x40f5a0dc);
    *at<void**>(0x40f5a0dc) = game_object;
    void* const kept[] = {*at<void**>(0x40d6eee0), *at<void**>(0x40d6eeac), *at<void**>(0x40a372a4), engine_methods[20], engine_methods[40], *at<void**>(0x40d6ee50), *at<void**>(0x40d6ee48)};
    *at<void**>(0x40d6eee0) = features_object, *at<void**>(0x40d6eeac) = server_object;
    DWORD old;
    VirtualProtect(at<void*>(0x40a372a4), 4, PAGE_READWRITE, &old);
    *at<void**>(0x40a372a4) = reinterpret_cast<void*>(print);
    engine_methods[20] = reinterpret_cast<void*>(edict_number), engine_methods[40] = reinterpret_cast<void*>(client_command);
    static void* own_engine[] = {engine_methods};
    *at<void**>(0x40d6ee50) = own_engine;
    static unsigned char own_globals[256];
    *reinterpret_cast<int*>(own_globals + 0x14) = 2, *reinterpret_cast<float*>(own_globals + 0x1c) = 0.015f;
    *at<unsigned char**>(0x40d6ee48) = own_globals;
    for (const Entry& e : ENTRIES) VirtualProtect(at<void*>(e.address), 5, PAGE_EXECUTE_READWRITE, &old);
    stand(0x40993f57, reinterpret_cast<void*>(cast)), stand(0x4071a700, reinterpret_cast<void*>(is_mode)), stand(0x4071a370, reinterpret_cast<void*>(difficulty)), stand(0x4081ddb0, reinterpret_cast<void*>(most_gap));
    stand(0x40537ed0, reinterpret_cast<void*>(number_in_party)), stand(0x408252a0, reinterpret_cast<void*>(critical_limit)), stand(0x402f9c30, reinterpret_cast<void*>(host)), stand(0x402f9b80, reinterpret_cast<void*>(by_number));
    stand(0x408b7a50, reinterpret_cast<void*>(static_cast<int(__cdecl*)(const char*, const char*, size_t)>(_strnicmp)));  // Others left their own in these
    stand(0x408bcca0, reinterpret_cast<void*>(text_of)), stand(0x40118100, reinterpret_cast<void*>(set_think)), stand(0x401181b0, reinterpret_cast<void*>(set_next_think));
    stand(0x4076c830, reinterpret_cast<void*>(+[] {})), stand(0x400cfef0, reinterpret_cast<void*>(nothing)), stand(0x4051d350, reinterpret_cast<void*>(owner_of)), stand(0x4051d360, reinterpret_cast<void*>(data_of)), stand(0x40520b00, reinterpret_cast<void*>(life_at_level)), stand(0x407fc140, reinterpret_cast<void*>(nothing));

    the_variables();
    std::fflush(stdout);
    as_the_dll();
    std::fflush(stdout);
    damage_done_and_taken();
    std::fflush(stdout);
    critical_and_life();
    std::fflush(stdout);
    life_of_monsters_and_potions();
    the_score();
    the_rules();
    mode("", "0");
    *at<void**>(0x40f5a0dc) = game;
    *at<void**>(0x40d6eee0) = kept[0], *at<void**>(0x40d6eeac) = kept[1], *at<void**>(0x40a372a4) = kept[2], engine_methods[20] = kept[3], engine_methods[40] = kept[4];
    *at<void**>(0x40d6ee50) = kept[5], *at<void**>(0x40d6ee48) = kept[6];
}
}  // namespace equalized

static void equalized_mode() { equalized::run(); }
