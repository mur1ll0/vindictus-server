// The records the marketplace window keeps: what they cost and what they say. Part of classes.cpp.
#pragma once

namespace market {
static void* real;           // g_pMemAlloc of tier0
static long long bytes, blocks, alive;  // Asked since the last reset, and blocks not given back yet
template <typename F> static F slot(int i) { return reinterpret_cast<F>((*static_cast<void***>(real))[i]); }
static void* __fastcall take(void*, void*, unsigned size) {
    bytes += size, ++blocks, ++alive;
    return slot<void*(__fastcall*)(void*, void*, unsigned)>(1)(real, nullptr, size);
}
static void* __fastcall resize(void*, void*, void* old, unsigned size) {
    bytes += size, ++blocks, alive += !old;
    return slot<void*(__fastcall*)(void*, void*, void*, unsigned)>(3)(real, nullptr, old, size);
}
static void __fastcall give(void*, void*, void* old) {
    alive -= old != nullptr;
    slot<void(__fastcall*)(void*, void*, void*)>(5)(real, nullptr, old);
}
static void __fastcall other_method() { std::printf("market: another method of the allocator\n"), std::fflush(stdout), std::abort(); }
struct Part { char* name; int room, grow, length; bool channels[3]; };
struct Vector { unsigned char* memory; int room, grow, count; unsigned char* elements; };
}  // namespace market

static int market_items(unsigned char* dll) {
    using namespace market;
    constexpr int RECORD = 0x264, ENTRY = 0x274, PARTS = 0x120, ROWS = 586, ITEMS = 100;
    int wrong = 0;
    auto check = [&](bool right, const char* what) { if (!right) ++wrong, std::printf("market: %s\n", what); };
    using Plain = void(__fastcall*)(void*, void*);
    const auto at = [&](unsigned address) { return dll + (address - 0x38000000); };
    const auto text = reinterpret_cast<void(__fastcall*)(void*, void*, const char*)>(at(0x3891cc50));
    const auto rows = reinterpret_cast<int(__fastcall*)(void*, void*, int, int, const void*)>(at(0x384dfdf0));
    const auto entry = reinterpret_cast<void*(__fastcall*)(void*, void*, const char*, const void*)>(at(0x384e6ea0));
    const auto insert = reinterpret_cast<int(__fastcall*)(void*, void*, int, const void*)>(at(0x384e76c0));
    const auto copy_rows = reinterpret_cast<void(__fastcall*)(void*, void*, const void*, int)>(at(0x384e4490));
    const auto make = reinterpret_cast<Plain>(at(0x384e28d0)), unmake = reinterpret_cast<Plain>(at(0x3832f460));
    const auto drop = reinterpret_cast<Plain>(at(0x384e2e30)), clear = reinterpret_cast<Plain>(at(0x384e6a90)), purge = reinterpret_cast<Plain>(at(0x384e7080));
    const auto purge_rows = reinterpret_cast<Plain>(at(0x38327610));

    void**& import = *reinterpret_cast<void***>(at(0x38ada3c4));
    void** const before = import;
    real = *before;
    static void* methods[32];
    for (void*& m : methods) m = reinterpret_cast<void*>(other_method);
    methods[1] = reinterpret_cast<void*>(take), methods[3] = reinterpret_cast<void*>(resize), methods[5] = reinterpret_cast<void*>(give);
    static void* counter[] = {methods};
    static void* allocator = counter;
    DWORD old;
    VirtualProtect(&import, 4, PAGE_READWRITE, &old);
    import = &allocator;
    bytes = blocks = alive = 0;

    // The record of an item as the engine has it.
    static unsigned char source[RECORD];
    make(source, nullptr);
    text(source, nullptr, "avatar_test_tunic"), text(source + 0x4c, nullptr, "AVATAR_TUNIC");
    *reinterpret_cast<int*>(source + 0x1a4) = 77;
    auto& table = *reinterpret_cast<Vector*>(source + PARTS);
    rows(&table, nullptr, 0, ROWS, nullptr);
    auto* parts = reinterpret_cast<Part*>(table.memory);
    char name[32];
    const auto name_of = [&](int i) { return std::snprintf(name, sizeof name, "inner_test_%d_miri", i), name; };
    for (int i = 0; i < ROWS; ++i) {
        text(&parts[i], nullptr, name_of(i));
        for (int c = 0; c < 3; ++c) parts[i].channels[c] = i >> c & 1;
    }
    const auto whole = [&](const Vector& list) {
        if (list.count != ROWS || list.elements != list.memory) return false;
        const auto* p = reinterpret_cast<const Part*>(list.memory);
        for (int i = 0; i < ROWS; ++i) {
            if (!p[i].name || std::strcmp(p[i].name, name_of(i))) return false;
            for (int c = 0; c < 3; ++c) if (p[i].channels[c] != bool(i >> c & 1)) return false;
        }
        return true;
    };
    const auto kept = alive;

    // What the window does with each item (384e83c3 to 384e83e7), and then a search that finds them all.
    static Vector all, found;
    static unsigned char one[ENTRY];
    bytes = blocks = 0;
    for (int i = 0; i < ITEMS; ++i) {
        std::memset(one, 0, sizeof one);
        entry(one, nullptr, "Tunic of the test", source), insert(&all, nullptr, all.count, one), drop(one, nullptr);
    }
    const auto opening = bytes / ITEMS;
    bytes = 0;
    for (int i = 0; i < ITEMS; ++i) insert(&found, nullptr, found.count, all.memory + i * ENTRY);
    const auto search = bytes / ITEMS;
    std::printf("market: %lld bytes asked per item as the window opens, %lld per item found\n", opening, search);
    check(opening < 6000 && search < 6000, "an item costs a copy of the table");
    const auto read = [&](const Vector& list) {
        if (list.count != ITEMS) return false;
        for (int i = 0; i < ITEMS; ++i) {
            unsigned char* e = list.memory + i * ENTRY;
            if (std::strcmp(*reinterpret_cast<char**>(e), "Tunic of the test") || std::strcmp(*reinterpret_cast<char**>(e + 0x10), "avatar_test_tunic")) return false;
            if (std::strcmp(*reinterpret_cast<char**>(e + 0x10 + 0x4c), "AVATAR_TUNIC") || *reinterpret_cast<int*>(e + 0x10 + 0x1a4) != 77) return false;
            if (!whole(*reinterpret_cast<Vector*>(e + 0x10 + PARTS))) return false;
        }
        return true;
    };
    check(read(all) && read(found), "a record says something else");

    // A new search, and the end of the window: the list of the engine stays.
    clear(&found, nullptr), check(found.count == 0 && read(all) && whole(table), "a new search took the table away");
    purge(&found, nullptr), purge(&all, nullptr);
    check(whole(table) && alive == kept, "the end of the window");

    // A list that has its own rows gives them back, both when it ends and when it starts to point to another.
    Vector mine = {};
    rows(&mine, nullptr, 0, ROWS, table.memory), check(whole(mine) && alive == kept + ROWS + 1, "a list with its own rows");
    copy_rows(&mine, nullptr, table.memory, ROWS), check(whole(mine) && alive == kept, "its rows were not given back");
    copy_rows(&mine, nullptr, nullptr, 0), check(!mine.count && !mine.memory && whole(table), "an empty list");
    rows(&mine, nullptr, 0, 3, table.memory), check(mine.count == 3 && mine.memory != table.memory, "a list that pointed to another takes rows");
    purge_rows(&mine, nullptr), check(alive == kept, "rows left behind");
    unmake(source, nullptr), check(alive == 0, "the record of the engine");
    import = before;
    VirtualProtect(&import, 4, old, &old);
    return wrong;
}
