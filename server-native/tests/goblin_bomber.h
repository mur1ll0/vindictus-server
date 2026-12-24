// The goblin that lays bombs and sets them off, the projectile it lays and the order that sends a monster after any other player
// (goblin_bomber.cpp, generic_linked_bomb.cpp and random_enemy.cpp). Follows furymace.h; the stand-ins are of bubble_prison.h.
#pragma once

namespace bomber {
static std::string happened;
static unsigned laid_now;
static unsigned char row[0x400], other_row[0x400], on_boom[0x18];
static void named(unsigned char* of, const char* type) { *reinterpret_cast<const char**>(of + 0x24) = type, *reinterpret_cast<int*>(of + 0x30) = 1; }

static void __fastcall base_event(unsigned char* self, void*, const int* event) {
    happened += *event == 0x7b ? "lay;" : "base;";
    if (*event == 0x7b) *reinterpret_cast<unsigned*>(self + 0xb5c) = laid_now;
}
static void __fastcall failed(void*, void*, const char* why) { happened += std::string(why) + ";"; }
static void __fastcall died(void*, void*, void*) { happened += "dead;"; }
static void __fastcall goes_off(void* self, void*, void* what, int, int, float delay, const char* why) {
    happened += what == on_boom && delay == 0 ? std::string(why) + std::to_string(*reinterpret_cast<unsigned*>(static_cast<unsigned char*>(self) + 0x358) & 0x3fff) + ";" : "?;";
}

static unsigned char* made;
static std::string asked;
static void* __fastcall row_of(void*, void*, const char* name) { return !std::strcmp(name, "goblin4_barrel_bomb") ? row : other_row; }
static void* __cdecl make_entity(const char* name, int) { return asked = name, made = create(name), nullptr; }

static void *enemy, *chosen;
static unsigned char* players[4];
static float far_away[4], least, most;
static void* __cdecl by_index(int i) { return i >= 1 && i <= 4 ? players[i - 1] : nullptr; }
static bool __fastcall yes(void*, void*) { return true; }
static void* __fastcall enemy_now(void*, void*) { return enemy; }
static void __fastcall take_enemy(void*, void*, void* who, bool force) { chosen = force ? who : nullptr; }
static void* __cdecl actions(int) { return row; }
static void* __fastcall action_named(void*, void*, const char* name) { return !std::strcmp(name, "bow") ? row : nullptr; }
static void* __cdecl cast(void* object, int, const void*, const void*, int) { return object; }
static float __fastcall from(void*, void*) { return least; }
static float __fastcall up_to(void*, void*) { return most; }
static float __fastcall away(void*, void*, void* who) {
    for (int i = 0; i < 4; ++i) if (players[i] == who) return far_away[i];
    return -1;
}
}  // namespace bomber

static void goblin_bomber() {
    using namespace bomber;
    named(row, "generic_linked_bomb"), named(other_row, "generic");
    *reinterpret_cast<void**>(row + 0x194) = on_boom;
    unsigned char* bombs[3];
    entities += 100;  // The tests after this one put theirs in the places that follow
    struct Back { ~Back() { entities -= 106; } } back;
    {
        const StandIn answers[] = {{0x405e8250, reinterpret_cast<void*>(nothing)}, {0x405dcef0, reinterpret_cast<void*>(row_of)}, {0x406a5920, reinterpret_cast<void*>(make_entity)}};
        StandIns kept(answers);
        const auto throw_one = [](const char* name) { return at<void*(__cdecl*)(const char*, const void*, const void*, void*, const char*, int, int, int, int, int)>(0x405e82d0)(name, nullptr, nullptr, nullptr, "", 0, 0, 0, 0, 0), made; };
        const auto kind = [](void* self) { return std::string(method<const char*(*)()>(self, 9)()); };
        for (auto& b : bombs) b = throw_one("goblin4_barrel_bomb");
        check(asked == "generic_projectile" && kind(bombs[0]) == "CGenericLinkedBombProjectile", "the projectile of the new type");
        check(!std::strcmp(*reinterpret_cast<const char**>(row + 0x24), "generic_linked_bomb"), "its row is as it was");
        check(kind(throw_one("arrow_of_somebody")) == "CProjectileGeneric", "the others are as before");
        check(kind(create("generic_linked_bomb_projectile")) == "CGenericLinkedBombProjectile", "it is an entity too");
    }
    unsigned char* goblin = create("npc_goblin");
    if (!goblin || !bombs[0] || !bombs[2]) return;
    const StandIn answers[] = {{0x403d7a90, reinterpret_cast<void*>(base_event)}, {0x403e0680, reinterpret_cast<void*>(died)}, {0x405e0f80, reinterpret_cast<void*>(goes_off)}};
    StandIns kept(answers);
    static void* methods[npc::SLOTS];
    std::memcpy(methods, *reinterpret_cast<void**>(goblin), sizeof(methods)), *reinterpret_cast<void**>(goblin) = methods;
    ours(goblin, npc::TASK_FAILED, reinterpret_cast<void*>(failed));
    const auto known = [](unsigned char* entity, int index) { place(entity, index, {}), --placed; };  // Where they are does not matter
    known(goblin, 60);
    for (int i = 0; i < 3; ++i) known(bombs[i], 61 + i), *reinterpret_cast<void**>(bombs[i] + 0x6e4) = row;
    const auto event = [&](int id) {
        const struct { int id; const char* options; } said = {id, ""};
        happened.clear(), method<void(__fastcall*)(void*, void*, const void*)>(goblin, npc::ANIM_EVENT)(goblin, nullptr, &said);
        return happened;
    };
    const auto lay = [&](unsigned char* bomb) { return laid_now = *reinterpret_cast<unsigned*>(bomb + 0x358), event(0x7b); };
    const auto kill = [&] { return happened.clear(), method<void(__fastcall*)(void*, void*, void*)>(goblin, 75)(goblin, nullptr, nullptr), happened; };
    const auto gone = [](unsigned char* bomb) { ++*reinterpret_cast<unsigned*>(*at<unsigned char**>(0x40cb3740) + (*reinterpret_cast<unsigned*>(bomb + 0x358) & 0x3fff) * 0x10 + 8); };
    const auto number = [](const char* name) { return at<int(__cdecl*)(const char*)>(0x401683e0)(name); };
    const int CHECK = number("AE_GOBLIN_BOMB_CHECK"), TRIGGER = number("AE_GOBLIN_BOMB_TRIGGER");

    strcpy_s(reinterpret_cast<char*>(goblin + 0x1764), 32, "general");
    lay(bombs[0]);
    check(event(TRIGGER) == "base;" && event(CHECK) == "base;" && kill() == "dead;", "an ordinary goblin");
    strcpy_s(reinterpret_cast<char*>(goblin + 0x1764), 32, "wild_bomber");
    check(event(CHECK) == "no bomb;base;", "without bombs the action ends");
    check(lay(bombs[0]) == "lay;" && event(CHECK).empty() && lay(bombs[1]) == "lay;", "it lays two");
    check(event(TRIGGER) == "OnLinkedBoom61;OnLinkedBoom62;" && event(TRIGGER).empty() && event(CHECK) == "no bomb;base;", "and sets them off once");
    strcpy_s(reinterpret_cast<char*>(goblin + 0x1764), 32, "wild_bomber_low");
    lay(bombs[0]), lay(bombs[2]), gone(bombs[0]);
    check(kill() == "OnLinkedBoom63;dead;", "its death sets off the ones left");
    *reinterpret_cast<void**>(bombs[1] + 0x6e4) = other_row, lay(bombs[1]);
    check(event(CHECK) == "no bomb;base;", "another projectile is not a bomb");
}

static void random_enemy() {
    using namespace bomber;
    const StandIn answers[] = {
        {0x402f9b80, reinterpret_cast<void*>(by_index)}, {0x407fbab0, reinterpret_cast<void*>(actions)}, {0x407fb6a0, reinterpret_cast<void*>(action_named)}, {0x40993f57, reinterpret_cast<void*>(cast)},
        {0x407f9da0, reinterpret_cast<void*>(from)}, {0x407f9de0, reinterpret_cast<void*>(up_to)}, {0x400299d0, reinterpret_cast<void*>(away)},
    };
    at<void(__cdecl*)()>(0x4039bd00)();
    StandIns kept(answers);
    static void *player_methods[128], *npc_methods[600];
    static unsigned char people[4][0x200], monster[16], orders[0x50];
    player_methods[99] = reinterpret_cast<void*>(yes), npc_methods[115] = reinterpret_cast<void*>(enemy_now), npc_methods[npc::SET_ENEMY] = reinterpret_cast<void*>(take_enemy);
    for (int i = 0; i < 4; ++i) players[i] = people[i], *reinterpret_cast<void**>(people[i]) = player_methods, far_away[i] = 100.0f * static_cast<float>(i + 1);
    *reinterpret_cast<void**>(monster) = npc_methods;
    *reinterpret_cast<const char**>(orders + 0x28) = "bow", *reinterpret_cast<int*>(orders + 0x34) = 3;
    unsigned char behavior[0x100] = {};
    *reinterpret_cast<void**>(behavior + 4) = monster, *reinterpret_cast<int*>(behavior + 0xac) = 1, *reinterpret_cast<void**>(behavior + 0xc8) = orders, *reinterpret_cast<int*>(behavior + 0xd4) = 2;
    int& seats = *reinterpret_cast<int*>(globals + 0x14);
    const int seats_before = seats;
    seats = 5;
    const struct { int id; const char* options; } said = {at<int(__cdecl*)(const char*)>(0x401683e0)("AE_HEROES_RANDOM_CHOOSE_PLAYER_ENEMY"), ""};
    const auto seen = [&] {  // Who comes out in many times, one digit for each
        bool out[4] = {};
        for (int n = 0; n < 200; ++n) {
            chosen = nullptr, at<void(__fastcall*)(void*, void*, const void*)>(0x4039caf0)(behavior, nullptr, &said);
            for (int i = 0; i < 4; ++i) out[i] = out[i] || chosen == players[i];
        }
        return std::string() + (out[0] ? "1" : "") + (out[1] ? "2" : "") + (out[2] ? "3" : "") + (out[3] ? "4" : "");
    };
    least = most = -1, enemy = players[1];
    check(seen() == "134", "any other player");
    people[2][0x9c] = 1, check(seen() == "14", "that is alive");
    people[2][0x9c] = 0, least = 150, most = 350, check(seen() == "3", "and that the action reaches");
    *reinterpret_cast<int*>(behavior + 0xac) = -1, check(seen() == "134", "without an action, how far does not matter");
    seats = 4, check(seen() == "13", "the last place never comes in, as in the NA");
    enemy = players[0], seats = 2, check(seen().empty(), "nobody else");
    seats = seats_before;
}
