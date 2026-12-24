// The battle against npc_arcana played in the patched DLL: its mind, each event, the player it takes, the wall, the shooting,
// the status effects and the commands. Part of entities.cpp, after polymorph.h (its stand-ins are taken away at the end).
#pragma once
#include <cmath>
#include <map>
#include <string>
#include <vector>
#include "../include/arcana.h"

namespace absorbed {
static std::string did;                              // What was done, in order
static std::vector<unsigned char*> party;            // The players
static std::map<void*, std::map<std::string, int>> effects;  // Status effects of each player: level
static std::vector<std::string> words;               // Of the command being run
static arcana::Arcana* boss;
static arcana::Wall* barrier;
static float dealt[40];                              // The last damage the engine was given
static bool hidden_number, takes, is_absorbing, over, blocked, has_wall_row;
static const char* player_action;
static unsigned char attack[0x100];
static unsigned held_list[8];
static unsigned char controller[100];
static void* controller_methods[32];
static float rate_seen;

static void note(const std::string& what) { did += what + ";"; }
static bool done(const char* what) {
    const bool same = did == what;
    if (!same) std::printf("  did: %s\n", did.c_str());
    did.clear();
    return same;
}
static bool has(const char* what) { return did.find(what) != std::string::npos; }
static std::string whose(void* player) {
    for (size_t i = 0; i < party.size(); ++i) if (party[i] == player) return std::to_string(i + 1);
    return player == boss ? "boss" : player == barrier ? "wall" : "?";
}
static std::string rounded(Vec v) { return std::to_string(std::lround(v.x)) + "," + std::to_string(std::lround(v.y)) + "," + std::to_string(std::lround(v.z)); }

static bool __fastcall is_one(void* entity, void*) { return whose(entity).size() == 1 && whose(entity) != "?"; }
static void* __cdecl by_number(int i) { return i >= 1 && i <= static_cast<int>(party.size()) ? party[i - 1] : nullptr; }
static void __cdecl say_to(void*, void* edict, const char* format, ...) {
    char line[200];
    va_list list;
    va_start(list, format), vsprintf_s(line, format, list), va_end(list);
    note(std::to_string(reinterpret_cast<size_t>(edict)) + "<" + line);
}
static void __cdecl say_to_all(void*, const char* format, ...) {
    char line[200];
    va_list list;
    va_start(list, format), vsprintf_s(line, format, list), va_end(list);
    note(std::string("all<") + line);
}
static void __fastcall server_command(void*, void*, const char* text) { note(std::string("server<") + text); }
static int __fastcall fixed_index(void*, void*, void* edict) { return 40 + static_cast<int>(reinterpret_cast<size_t>(edict)); }
static int __fastcall argc(void*, void*) { return static_cast<int>(words.size()); }
static const char* __fastcall argv(void*, void*, int i) { return i < static_cast<int>(words.size()) ? words[i].c_str() : ""; }
static void run(std::vector<std::string> command) { words = command, run_command(words[0].c_str()); }

static int __fastcall add(void* player, void*, const char* name, int level, void*, int, int) { return effects[player][name] = level, note("+" + std::string(name) + whose(player) + "=" + std::to_string(level)), 0; }
static int __fastcall find(void* player, void*, const char* name, int level) {
    int at_ = 0;
    for (const auto& [known, l] : effects[player]) {
        if (known == name && (level == -1 || l == level)) return at_;
        ++at_;
    }
    return -1;
}
static void __fastcall remove(void* player, void*, int which, int) {
    auto it = effects[player].begin();
    std::advance(it, which);
    note("-" + it->first + whose(player));
    effects[player].erase(it);
}
static void __fastcall precache_status(void*, void*, const char* name) { note(std::string("knows ") + name); }
static void __fastcall killed(void* self, void*, float* damage) { note("killed " + whose(self) + (damage[11] != 0 ? " by the boss" : "")); }

static void* __fastcall empty_damage(float* d, void*) { return std::memset(d, 0, 0x8c), d; }
static void* __fastcall new_damage(float* d, void*, void* by, void*, float amount, int) {
    std::memset(d, 0, 0x8c), d[12] = amount;
    return reinterpret_cast<unsigned*>(d)[11] = by ? *reinterpret_cast<unsigned*>(static_cast<char*>(by) + 0x358) : 0xffffffff, d;
}
static void* __fastcall same_damage(void* d, void*, const void* other) { return std::memcpy(d, other, 0x8c); }
static int __fastcall takes_it(void* self, void*, float* d) { return std::memcpy(dealt, d, 0x8c), hidden_number = reinterpret_cast<bool*>(d)[0x7f], note("damage " + whose(self)), 1; }
static void __fastcall gives_to(void* self, void*, float* d) { method<int(__fastcall*)(void*, void*, float*)>(self, 67)(self, nullptr, d); }
static void __fastcall named_damage(void*, void*, const char* name) { note(name); }

static void __fastcall base_taken(void*, void*) { note("base took"); }
static bool __fastcall controller_takes(void*, void*, void* player, const char* bone, const char* attachment) {
    if (!takes) return false;
    held_list[0] = *reinterpret_cast<unsigned*>(static_cast<char*>(player) + 0x358);
    *reinterpret_cast<unsigned**>(controller + 8) = held_list, *reinterpret_cast<int*>(controller + 0x14) = 1;
    note(std::string("took ") + bone + " " + attachment);
    method<void(__fastcall*)(void*, void*)>(boss, 437)(boss, nullptr);
    return true;
}
static void __fastcall controller_ends(void*, void*) {
    note("controller ends");
    if (!*reinterpret_cast<int*>(controller + 0x14)) return;
    *reinterpret_cast<int*>(controller + 0x14) = 0;
    method<void(__fastcall*)(void*, void*, bool)>(boss, 438)(boss, nullptr, false);
}
template <int N> static void __fastcall controller_stops(void*, void*) { note("stop " + std::to_string(N)); }

static void __fastcall teleport(void*, void*, const Vec* to, const Vec* angles, const Vec*) { note("to " + rounded(*to) + " facing " + rounded(*angles)); }
static void __fastcall put_at(void* entity, void*, const Vec* to) { note(whose(entity) + " at " + rounded(*to)); }
static void __fastcall turn(void*, void*, const Vec*) {}
static int __fastcall hold(void*, void*, const char* name) { return std::strcmp(name, "absorb_player") ? -1 : 3; }
static bool __fastcall hold_at(void*, void*, int, Vec* to, Vec* angles) { return *to = {7, 8, 9}, *angles = {}, true; }
static void __fastcall keys_off(void* player, void*, bool off) { note((off ? "keys off " : "keys on ") + whose(player)); }
static void* __fastcall state_of(void* player, void*) { return player; }
static int __fastcall acts(void* player, void*, const char* name) { return note(whose(player) + " does " + name), 1; }
static void* __fastcall nobody_there(void*, void*) { return nullptr; }
static void* weapon;  // In the hand of the player; the DLL has the two methods side by side, with the same arguments.
static std::string weapon_log;
static void* __fastcall in_hand(void*, void*) { return weapon; }
static void __fastcall weapon_shown(void*, void*, int on) { weapon_log += on ? "shown;" : "hidden;"; }
static void __fastcall weapon_put_away(void*, void*, int) { weapon_log += "put away;"; }
static void* __cdecl action_named(void*, const char*) { return player_action ? attack : nullptr; }
static const char* __fastcall name_of_action(void*, void*) { return player_action; }
static void* __fastcall attack_by_index(void*, void*, int index) { return index >= 0 ? attack : nullptr; }
static const char* __fastcall text_of(const char** text, void*) { return *text ? *text : ""; }
static void __cdecl mission(int player, const char* what) { note(std::string(what) + " " + std::to_string(player)); }
static int __fastcall number_in_battle(void*, void*) { return 5; }
static int __fastcall any_sequence(void*, void*, const char* name) { return std::strcmp(name, "guard_hit") ? -1 : 31; }
static void __fastcall play_sequence(void*, void*, int sequence, bool) { note("sequence " + std::to_string(sequence)); }
static void __fastcall play_activity(void*, void*, int, bool) { note("activity"); }
static void __fastcall body_group(void*, void*, int group, int value) { note("group " + std::to_string(group) + "=" + std::to_string(value)); }
static void __fastcall front(void*, void*, Vec* forward, Vec*, Vec*) { *forward = {1, 0, 0}; }
static bool __fastcall in_absorb(void*, void*, int schedule, bool) { return is_absorbing && schedule == arcana::ABSORB_MODE; }
static bool __fastcall is_over(void*, void*) { return over; }
static void __fastcall fails(void*, void*, int why) { note("fails " + std::to_string(why)); }
static void __fastcall completes(void*, void*, int) { note("complete"); }
static void __fastcall base_fails(void*, void*, int) { note("base fails"); }
static void __fastcall hides(void*, void*, bool on) { note(on ? "hides" : "shows"); }
static void* enemy_now;
static void* __fastcall enemy(void*, void*) { return enemy_now; }
static void __fastcall choose_enemy(void*, void*, void* player, bool) { note("enemy " + whose(player)); }
static void __fastcall set_rate(void*, void*, const float* rate) { rate_seen = *rate; }
static bool __fastcall not_breaking(void*, void*) { return false; }
static bool __fastcall something_there(void*, void*) { return true; }
static void* __fastcall the_boss(void*, void*, void*, const char* name, void*, void*, void*) { return std::strcmp(name, "npc_arcana") ? nullptr : boss; }
static void __fastcall base_broken(void*, void*) { note("base broken"); }
static void __fastcall effect_of_break(void*, void*, void*, int index) { note("break effect " + std::to_string(index)); }

// The wall
static void* trigger;
static void* trigger_methods[260];
static void* trigger_object[] = {trigger_methods};
static void __fastcall toggle(void*, void*, void*) { note("trigger"); }
static void* __fastcall in_map(void*, void*, void*, const char* name, void*, void*, void*, void*) { return std::strcmp(name, "trig_shield_clip") ? nullptr : trigger_object; }
static void* __cdecl create_entity(const char* name, int);
static void* __cdecl rows() { return nullptr; }
static bool __fastcall row(void*, void*, void*, const char* name, const char* variation) { return has_wall_row && !std::strcmp(name, "npc_soul_absorb") && !std::strcmp(variation, "general"); }
static void __cdecl ground(const Vec*, const Vec*, unsigned, void*, int, float* trace) { trace[3] = 0, trace[4] = 0, trace[5] = -32, trace[11] = 0.5f; }
static int __cdecl spawns(void*) { return note("spawned"), 0; }
static int __cdecl precache_model(const char*, bool) { return 0; }
static void __fastcall set_model(void*, void*, const char*) { note("model"); }
static void __fastcall activates(void*, void*) { note("activated"); }
static bool __fastcall can_be_hit(void*, void*, void*, int) { return true; }

// Projectiles
static std::vector<Vec> aims;
static unsigned char bolt[0x900];
static void* bolt_methods[340];
static void* __fastcall no_idle(void*, void*, const char*, void*, const Vec*, const Vec*, int, int) { return nullptr; }
static void* __cdecl new_bolt(const char* name, const Vec*, const Vec*, void*, const char*, int, int, int, int, int) { return note(name), bolt; }
static int __fastcall keep_bolt(void*, void*, void*) { return 1; }
static void __cdecl throw_bolt(void*, Vec, Vec) { note("thrown"); }
static void __fastcall aim(void*, void*, Vec to) { aims.push_back(to); }
static void __fastcall follow(void*, void*, void* target, int, Vec) { note("follows " + whose(target)); }
static void* __fastcall target_of(void*, void*) { return party[0]; }
static const Vec* __fastcall no_angles(void*, void*) { static Vec zero; return &zero; }
static const Vec* __fastcall place_of_bolt(void*, void*) { static Vec at_ = {100, 0, 50}; return &at_; }

// Status effects
static void* owner_of_effect;
static void* __fastcall effect_owner(void*, void*, int) { return owner_of_effect; }
static double __fastcall row_number(void*, void*, const char* name, float) { return !std::strcmp(name, "attack_count") ? 3 : !std::strcmp(name, "add_damage") ? 250 : 0; }
static bool __cdecl enemies(void* one, void* other) { return one != other; }
static bool strong_blow;
static int scar;
static bool __cdecl is_strong(void*) { return strong_blow; }
static int __cdecl scar_of(const char*) { return scar; }
static float __fastcall usual_speed(void*, void*) { return 1; }

static void* __cdecl create_entity(const char* name, int) {
    auto* made = create(name);
    return barrier = reinterpret_cast<arcana::Wall*>(made), made;
}
static unsigned char* new_player(int index, Vec at_) {
    auto* player = static_cast<unsigned char*>(std::calloc(1, 0x4000));
    auto** methods = static_cast<void**>(std::calloc(900, sizeof(void*)));
    *reinterpret_cast<void***>(player) = methods;
    methods[2] = reinterpret_cast<void*>(handle_at), methods[18] = reinterpret_cast<void*>(position_of), methods[99] = reinterpret_cast<void*>(is_one);
    methods[75] = reinterpret_cast<void*>(killed), methods[224] = reinterpret_cast<void*>(add), methods[226] = reinterpret_cast<void*>(find), methods[228] = reinterpret_cast<void*>(remove);
    place(player, index, at_);
    *reinterpret_cast<size_t*>(player + 0x178) = party.size() + 1;  // The edict is only a number here.
    party.push_back(player);
    return player;
}
// The function as the file of the DLL has it: an earlier test may have put a stand-in over it for good.
static void as_built(unsigned address) {
    char path[MAX_PATH];
    unsigned char bytes[5];
    DWORD read = 0, old;
    GetModuleFileNameA(reinterpret_cast<HMODULE>(dll), path, MAX_PATH);
    const auto* head = reinterpret_cast<IMAGE_NT_HEADERS*>(dll + reinterpret_cast<IMAGE_DOS_HEADER*>(dll)->e_lfanew);
    const DWORD at_ = address - 0x40000000;
    const HANDLE file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    const auto* section = IMAGE_FIRST_SECTION(head);
    for (int i = 0; i < head->FileHeader.NumberOfSections; ++i, ++section) {
        if (at_ < section->VirtualAddress || at_ >= section->VirtualAddress + section->SizeOfRawData) continue;
        SetFilePointer(file, section->PointerToRawData + at_ - section->VirtualAddress, nullptr, FILE_BEGIN);
        if (!ReadFile(file, bytes, 5, &read, nullptr) || read != 5 || bytes[0] != 0xe9) break;  // Only our own jumps need no relocation.
        VirtualProtect(at<void*>(address), 5, PAGE_EXECUTE_READWRITE, &old);
        std::memcpy(at<void*>(address), bytes, 5);
    }
    CloseHandle(file);
}
static void* made_effect(const char* wanted_name) {
    auto* nodes = *at<unsigned char**>(0x40e1a834);
    for (int i = 0; nodes && i < *at<int*>(0x40e1a838); ++i) {
        const char* name = *reinterpret_cast<const char**>(nodes + i * 0x1c + 8);
        if (name && !std::strcmp(name, wanted_name)) return (*reinterpret_cast<void*(__cdecl**)()>(nodes + i * 0x1c + 0x18))();
    }
    return nullptr;
}
}  // namespace absorbed

static void arcana_battle() {
    using namespace absorbed;
    using namespace arcana;
    transformed::Standins stand;
    struct Before {  // What the tests after this one had
        void *engine_had[256], *player_had = the_player;
        int placed_had = placed;
        Place places_had[8];
        unsigned char globals_had[sizeof globals];
        Before() { std::memcpy(globals_had, globals, sizeof globals), std::memcpy(engine_had, engine_methods, sizeof engine_had), std::memcpy(places_had, places, sizeof places_had); }
        ~Before() { std::memcpy(globals, globals_had, sizeof globals), std::memcpy(engine_methods, engine_had, sizeof engine_had), std::memcpy(places, places_had, sizeof places_had), placed = placed_had, the_player = player_had; }
    } before;
    stand(0x403d7a90, reinterpret_cast<void*>(nothing_4)), as_built(0x403d7a90);  // Put back with the others
#define STAND(address, function) stand(0x##address, reinterpret_cast<void*>(function))
    STAND(403dc340, as_it_is), STAND(403cfb70, nothing), STAND(402f9b80, by_number), STAND(403d43c0, nothing_4), STAND(403cc780, nothing_4), STAND(403da840, some_schedule), STAND(403c1040, nothing);
    STAND(402cabd0, empty_damage), STAND(402cac40, new_damage), STAND(400383c0, same_damage), STAND(4003d580, nothing), STAND(402c98b0, named_damage), STAND(403deb40, takes_it);
    STAND(400f8740, takes_it), STAND(4010ff30, gives_to), STAND(403baa10, base_taken), STAND(400d44a0, hold), STAND(400cfce0, hold_at), STAND(4010ceb0, put_at), STAND(4010cfe0, turn);
    STAND(405511d0, keys_off), STAND(405380a0, state_of), STAND(407ec1d0, acts), STAND(400fd1b0, in_hand), STAND(4053a1d0, nobody_there), STAND(407fc380, action_named);
    STAND(407f9380, name_of_action), STAND(407fa670, attack_by_index), STAND(408bcca0, text_of), STAND(4035faa0, mission), STAND(40537ed0, number_in_battle), STAND(400d3430, any_sequence);
    STAND(400e2440, body_group), STAND(4006fa50, in_absorb), STAND(40029f70, want), STAND(403ac650, base_fails), STAND(403b8f50, hides), STAND(4002ba90, set_rate), STAND(40654540, not_breaking);
    STAND(403ad4f0, something_there), STAND(40152b00, the_boss), STAND(403ba0d0, base_broken), STAND(403b98d0, effect_of_break), STAND(403e1db0, nothing), STAND(401523e0, in_map);
    STAND(406a5920, create_entity), STAND(40851260, rows), STAND(408522e0, row), STAND(40027ec0, ground), STAND(402fac60, spawns), STAND(40114940, precache_model), STAND(40843600, can_be_hit);
    STAND(405e8920, no_idle), STAND(405e82d0, new_bolt), STAND(405dcad0, keep_bolt), STAND(405cdc50, throw_bolt), STAND(4071ab80, nobody_there), STAND(404f5930, effect_owner);
    STAND(404f6ac0, row_number), STAND(40719aa0, enemies), STAND(400fd4a0, usual_speed), STAND(4081ffa0, is_strong), STAND(4081c950, scar_of);
#undef STAND
    engine_methods[20] = reinterpret_cast<void*>(fixed_index), engine_methods[38] = reinterpret_cast<void*>(server_command), engine_methods[40] = reinterpret_cast<void*>(say_to);
    engine_methods[41] = reinterpret_cast<void*>(say_to_all), engine_methods[52] = reinterpret_cast<void*>(argc), engine_methods[53] = reinterpret_cast<void*>(argv);
    float& time = *reinterpret_cast<float*>(globals + 0x0c);
    time = 100, *reinterpret_cast<int*>(globals + 0x14) = 4;
    placed = 0;
    unsigned char *one = new_player(30, {200, 0, 0}), *two = new_player(31, {-200, 0, 0});

    // --- Creation ---
    unsigned char* raw = create("npc_arcana");
    if (!raw) return;
    boss = reinterpret_cast<Arcana*>(raw);
    place(boss, 32, {0, 0, 0});
    *reinterpret_cast<size_t*>(raw + 0x178) = 9;
    check(!std::strcmp(method<const char*(*)()>(boss, 9)(), "CNPC_Arcana") && method<int(__fastcall*)(void*, void*)>(boss, 58)(boss, nullptr) == 0x79, "class name and number of Arcana");
    check(method<bool(__fastcall*)(void*, void*)>(boss, npc::SCHEDULES_LOADED)(boss, nullptr), "schedules of Arcana");
    check(!std::strcmp(method<const char*(__fastcall*)(void*, void*)>(boss, npc::AI_CLASS_NAME)(boss, nullptr), "CNPC_Arcana"), "its mind");
    // Built on CHeroes_AI_BaseActor, as in the NA, with its own class in the network and in what is saved
    void** base = at<void**>(0x40b20b74);
    void** normal = at<void**>(0x40b63e7c);
    auto of = [](void* entity, int slot) { return (*static_cast<void***>(entity))[slot]; };
    for (int slot : {489, 490, 492, 649}) check(normal[slot] != base[slot] && of(boss, slot) != normal[slot], "nothing of CNPC_NormalMonster");
    auto own_class = [&](void* entity, const char* name, const char* table_name) {
        const Table* sent = table_of(name);
        const auto* part = property(sent, "baseclass");
        check(sent && !std::strcmp(sent->name, table_name) && sent->count == 1 && part && method<Class*(*)()>(entity, 10)()->table == sent, table_name);
        check(!std::strcmp(method<const char*(*)()>(entity, 11)(), name) && method<entity::DataMap*(*)()>(entity, 13)()->base == at<entity::DataMap*>(0x40cefa80), "its names");
    };
    own_class(boss, "CNPC_Arcana", "DT_NPC_ARCANA");
    ours(boss, 2, reinterpret_cast<void*>(handle_at)), ours(boss, 18, reinterpret_cast<void*>(position_of)), ours(boss, 99, reinterpret_cast<void*>(is_one)), ours(boss, 156, reinterpret_cast<void*>(front));
    ours(boss, 449, reinterpret_cast<void*>(nothing)), ours(boss, 230, reinterpret_cast<void*>(precache_status)), ours(boss, 115, reinterpret_cast<void*>(enemy));
    ours(boss, npc::TELEPORT, reinterpret_cast<void*>(teleport)), ours(boss, npc::SELECT_SEQUENCE, reinterpret_cast<void*>(one_sequence)), ours(boss, npc::IS_ACTIVITY_FINISHED, reinterpret_cast<void*>(is_over));
    ours(boss, npc::AUTO_MOVEMENT, reinterpret_cast<void*>(nothing_8)), ours(boss, npc::TASK_COMPLETE, reinterpret_cast<void*>(completes)), ours(boss, npc::SET_ENEMY, reinterpret_cast<void*>(choose_enemy));
    ours(boss, 770, reinterpret_cast<void*>(play_sequence)), ours(boss, npc::PLAY_ACTIVITY, reinterpret_cast<void*>(play_activity));
    auto* own_failure = method<void(__fastcall*)(void*, void*, int)>(boss, npc::TASK_FAILED);
    did.clear();
    method<void(__fastcall*)(void*, void*)>(boss, entity::SPAWN)(boss, nullptr);
    auto* real_controller = *reinterpret_cast<void**>(raw + npc::SNATCH);
    check(done("knows infighter_player;") && real_controller && !std::strcmp(method<const char*(*)()>(real_controller, 0)(), "SnatchControllerArcana") &&
          !std::strcmp(method<const char*(*)()>(real_controller, 18)(), "TakeSnatchArcana"), "spawns with its own controller");
    controller_methods[2] = reinterpret_cast<void*>(controller_takes), controller_methods[17] = reinterpret_cast<void*>(controller_ends);
    controller_methods[12] = reinterpret_cast<void*>(controller_stops<12>), controller_methods[14] = reinterpret_cast<void*>(controller_stops<14>), controller_methods[1] = reinterpret_cast<void*>(nothing_4);
    *reinterpret_cast<void***>(controller) = controller_methods;
    *reinterpret_cast<void**>(raw + npc::SNATCH) = controller;

    auto event_of = [&](void* entity, const char* name, const char* options) {
        const struct { int id; const char* options; } said = {at<int(__cdecl*)(const char*)>(0x401683e0)(name), options};
        method<void(__fastcall*)(void*, void*, const void*)>(entity, npc::ANIM_EVENT)(entity, nullptr, &said);
    };
    auto event = [&](const char* name, const char* options) { event_of(boss, name, options); };
    auto call = [&](int slot) { method<void(__fastcall*)(void*, void*)>(boss, slot)(boss, nullptr); };
    auto choose = [&] { return method<int(__fastcall*)(void*, void*)>(boss, npc::SELECT_SCHEDULE)(boss, nullptr); };
    auto start = [&](int task) { method<void(__fastcall*)(void*, void*, const int*)>(boss, npc::START_TASK)(boss, nullptr, &task); };
    auto work = [&](int task) { method<void(__fastcall*)(void*, void*, const int*)>(boss, npc::RUN_TASK)(boss, nullptr, &task); };
    auto blow = [&](void* target, int slot, void* from, float amount) {
        float damage[40] = {};
        damage[12] = amount, damage[18] = 9;
        reinterpret_cast<unsigned*>(damage)[11] = from ? *handle_at(static_cast<unsigned char*>(from), nullptr) : 0xffffffff;
        reinterpret_cast<const char**>(damage)[24] = player_action;
        method<int(__fastcall*)(void*, void*, float*)>(target, slot)(target, nullptr, damage);
    };

    // --- Slow blows ---
    auto hits = [&](void* victim, int type) {
        float damage[40] = {};
        damage[12] = 500, reinterpret_cast<int*>(damage)[15] = type;
        method<void(__fastcall*)(void*, void*, float*, void*)>(boss, 70)(boss, nullptr, damage, victim);
        return damage[12];
    };
    event("AE_ARCANA_HITSLOW_START", "0.2"), check(!boss->hit_slow, "two words or nothing");
    event("AE_ARCANA_HITSLOW_START", "0.2 0.5"), hits(one, 0);
    check(boss->hit_slow && near_to(rate_seen, 0.2f) && boss->slow_since == 100, "a blow that lands slows it down");
    time = 100.4f, call(npc::THINK), check(near_to(boss->rate, 0.2f), "for the time of the event");
    time = 100.6f, call(npc::THINK), check(boss->rate == -1 && boss->slow_since == -1, "and no more");
    event("AE_ARCANA_HITSLOW_END", ""), rate_seen = 0, hits(one, 0), check(!boss->hit_slow && !rate_seen, "the event ends it");

    // --- Guard ---
    event("AE_ARCANA_GUARD_START", "60 guard_hit"), did.clear();
    blow(boss, 347, two, 800), check(done("damage boss;") && dealt[12] == 800 && boss->guard, "a blow from behind hurts");
    blow(boss, 347, one, 800), check(done("sequence 31;damage boss;") && dealt[12] == 1 && dealt[18] == 0 && !boss->guard, "one from the front is guarded");
    blow(boss, 347, one, 800), check(done("damage boss;") && dealt[12] == 800, "once");
    event("AE_ARCANA_GUARD_START", "60 guard_hit"), event("AE_ARCANA_GUARD_END", ""), check(!boss->guard, "end of the guard");

    // --- Taking a player ---
    event("AE_ARCANA_ABSORB_MODE", ""), check(choose() == ABSORB_MODE && choose() == 0x55, "the event asks for the schedule, once");
    is_absorbing = true;
    check(!method<bool(__fastcall*)(void*, void*)>(boss, 821)(boss, nullptr), "its place is free while it absorbs");
    start(ABSORB_BEGIN), check(boss->can_take && !boss->escaped && boss->held == NOBODY, "it can take a player");
    did.clear(), takes = true;
    check(hits(one, 0x8000000) == 500 && done(""), "not with a blow that cannot");
    static void* weapon_methods[360];
    static void* weapon_object[] = {weapon_methods};
    weapon_methods[338] = reinterpret_cast<void*>(weapon_put_away), weapon_methods[340] = reinterpret_cast<void*>(weapon_shown), weapon = weapon_object;
    check(hits(one, 0) == 0 && done("took ValveBiped.Bip01 absorb_player;base took;1 at 7,8,9;") && boss->held == *handle_at(one, nullptr) && !boss->can_take, "it takes who it hits");
    check(weapon_log == "hidden;", "whose weapon is not drawn, but stays in the hand"), weapon = nullptr;
    check(hits(two, 0) == 500 && done(""), "only one");
    work(ABSORB_BEGIN), check(done("complete;"), "the first part ends with a player");
    start(ABSORB_DURING), check(done("to 90,90,0 facing 0,221,0;"), "to its place");
    event("AE_ARCANA_ABSORB_TARGET_SNATCH_MOTION", "TakeSnatchFallingArcana"), check(done("1 does TakeSnatchFallingArcana;"), "motion of the player");
    event("AE_ARCANA_START_LOOKAT_TARGET", "attachment_CAM"), check(done(""), "three words to look");
    event("AE_ARCANA_START_LOOKAT_TARGET", "cam_a cam_b 60");
    check(done("1<cc_camera_to_entity_attachment_on 49 cam_a cam_b;;1<cc_camera_to_entity_attachment_fov 60.000000;;"), "the player sees it from outside");
    event("AE_ARCANA_STOP_LOOKAT_TARGET", ""), check(done("1<cc_camera_to_entity_attachment_off;;"), "and not any more");

    // --- The wall ---
    event("AE_ARCANA_ABSORB_WALL_INFO", "1000 5 8 12 16"), check(boss->hits_needed == 8 && boss->others_for_one == 1000, "hits for two players");
    static unsigned life = 8000 ^ 0x5a5a5a5a;
    static unsigned char scramble = 0x5a;
    unsigned char* first_wall = create("npc_soul_absorb");
    check(first_wall && !std::strcmp(method<const char*(*)()>(first_wall, 9)(), "CNPC_SoulAbsorb") && method<int(__fastcall*)(void*, void*)>(first_wall, 58)(first_wall, nullptr) == 0x3c, "class of the wall");
    if (!first_wall) return;
    own_class(first_wall, "CNPC_SoulAbsorb", "DT_NPC_SoulAbsorb");
    for (int slot : {489, 490, 492, 649, 702}) check(of(first_wall, slot) == base[slot], "the mind of the wall is the one of the base");
    ours(first_wall, 2, reinterpret_cast<void*>(handle_at)), ours(first_wall, 18, reinterpret_cast<void*>(position_of)), ours(first_wall, 27, reinterpret_cast<void*>(nothing));
    ours(first_wall, 28, reinterpret_cast<void*>(set_model)), ours(first_wall, 35, reinterpret_cast<void*>(activates)), ours(first_wall, 75, reinterpret_cast<void*>(killed)), ours(first_wall, 99, reinterpret_cast<void*>(is_one));
    stand(0x406a5920, reinterpret_cast<void*>(+[](const char* name, int) -> void* {
        auto* made = static_cast<unsigned char*>(create_entity(name, -1));
        place(made, 33, {}), *reinterpret_cast<size_t*>(made + 0x178) = 10;
        life = 8000 ^ 0x5a5a5a5a;
        *reinterpret_cast<unsigned**>(made + npc::HEALTH) = &life, *reinterpret_cast<unsigned char**>(made + npc::HEALTH + 4) = &scramble;
        return made;
    }));
    did.clear(), event("AE_ARCANA_ABSORB_WALL_CREATE", "");
    check(done("") && barrier && barrier->held == NOBODY && boss->wall == *handle_at(reinterpret_cast<unsigned char*>(barrier), nullptr), "without its row the wall is only created");
    placed -= 1, boss->wall = NOBODY, has_wall_row = true, did.clear();
    event("AE_ARCANA_ABSORB_WALL_CREATE", "");
    check(done("wall at 0,0,-32;model;spawned;activated;") && barrier->each == 1000 && barrier->others == 1000 && barrier->held == boss->held, "the wall, with an eighth of its life for each hit");
    event("AE_ARCANA_ABSORB_WALL_CREATE", ""), check(done(""), "only one wall");
    auto* wall_raw = reinterpret_cast<unsigned char*>(barrier);
    ours(barrier, 110, reinterpret_cast<void*>(nothing_4));
    transformed::Standins of_spawn;
    for (unsigned plain : {0x403a6390u, 0x40118370u, 0x40117a30u, 0x400380e0u}) of_spawn(plain, reinterpret_cast<void*>(nothing_4));
    of_spawn(0x4010cb60, reinterpret_cast<void*>(nothing_8)), ours(barrier, 449, reinterpret_cast<void*>(nothing));
    method<void(__fastcall*)(void*, void*)>(barrier, entity::SPAWN)(barrier, nullptr);
    check(done("all<cc_player_set_cur_targeting_boss 50;"), "the bar shows the life of the wall");
    blow(barrier, 67, one, 300), check(done("damage wall;") && dealt[12] == 0 && hidden_number, "nothing hurts it before the minigame");

    // The scars of Lynn: the wall refuses them, and the blow hurts more.
    static unsigned char lynn[0x4000];
    int& any_scar = *reinterpret_cast<int*>(*at<unsigned char**>(0x40e2de18) + 0x2c);
    const int any_scar_before = any_scar;
    auto scars = [&](void* target) {
        float damage[40] = {};
        damage[12] = 100;
        at<void(__fastcall*)(void*, void*, float*, void*)>(0x40595890)(lynn, nullptr, damage, target);
        return damage[12];
    };
    any_scar = 0, strong_blow = true, scar = 3, check(scars(barrier) == 150, "a blow that leaves a scar hurts the wall half as much again");
    scar = -1, check(scars(barrier) == 100, "another blow does not"), any_scar = 1, check(scars(barrier) == 100, "nor with the setting alone");
    *reinterpret_cast<int*>(lynn + 0x3c48) = 1, check(scars(barrier) == 150, "but it does when any blow leaves one"), any_scar = 0;
    scar = -1, check(scars(boss) == 100, "the others as usual"), scar = 3, strong_blow = false, check(scars(barrier) == 100, "only a strong one"), any_scar = any_scar_before;

    // --- Minigame ---
    trigger_methods[248] = reinterpret_cast<void*>(toggle);
    event("AE_ARCANA_ABSORB_MINIGAME_START", "");
    check(done("keys off 1;1<cc_arcana_minigame_start; cc_pestis_minigame_ui 1;;") && boss->minigame && barrier->vulnerable, "the minigame starts");
    run({"arcana_target_input"}), check(done("damage wall;") && dealt[12] == 1000 && !hidden_number, "each key is a hit");
    blow(barrier, 67, two, 700), check(done("damage wall;") && dealt[12] == 0 && barrier->collected == 700, "the others need more");
    blow(barrier, 67, two, 1500), check(done("damage wall;") && dealt[12] == 2000 && barrier->collected == 200, "two hits of theirs");
    blow(barrier, 67, boss, 9999), check(done("damage wall;") && dealt[12] == 0, "nobody else");
    over = false, work(ABSORB_DURING), check(done(""), "still inside");
    check(method<bool(__fastcall*)(void*, void*, void*, int)>(barrier, 390)(barrier, nullptr, one, 0), "it can be hit");
    wall_raw[npc::LIFE] = 1, life = static_cast<unsigned>(-1) ^ 0x5a5a5a5a;
    check(!method<bool(__fastcall*)(void*, void*, void*, int)>(barrier, 390)(barrier, nullptr, one, 0), "not when it is broken");
    const int won = method<int(__fastcall*)(void*, void*)>(barrier, 352)(barrier, nullptr);
    check(done("trigger;all<cc_player_set_cur_targeting_boss 49;") && won == at<int(__cdecl*)(const char*)>(0x40002fb0)("ACT_END_SUCCESS"), "the wall falls and the bar is of the boss again");
    work(ABSORB_DURING);
    check(done("arcana_escape_success 5;arcana_prison_success -1;controller ends;1 at 7,8,9;1<cc_camera_to_entity_attachment_off;;keys on 1;1<cc_arcana_minigame_end; cc_pestis_minigame_ui 0;;killed wall;complete;") &&
          boss->escaped && boss->held == NOBODY && boss->wall == NOBODY && !boss->minigame, "success: the player goes free");
    run({"arcana_target_input"}), check(done(""), "no key counts outside of it");
    start(ABSORB_END), check(wanted == at<int(__cdecl*)(const char*)>(0x40002fb0)("ACT_ARCANA_ABSORB_END_FAIL"), "its own failure");
    over = true, work(ABSORB_END), check(done("complete;"), "end of the schedule");

    // The players lose.
    over = false, wall_raw[npc::LIFE] = 0;
    start(ABSORB_BEGIN), hits(one, 0), work(ABSORB_BEGIN), start(ABSORB_DURING), placed = 3, event("AE_ARCANA_ABSORB_WALL_CREATE", ""), event("AE_ARCANA_ABSORB_MINIGAME_START", ""), did.clear();
    over = true, work(ABSORB_DURING);
    check(done("keys on 1;1<cc_arcana_minigame_end; cc_pestis_minigame_ui 0;;complete;") && !boss->escaped && !barrier->vulnerable, "the time of the minigame ends");
    start(ABSORB_END), check(wanted == at<int(__cdecl*)(const char*)>(0x40002fb0)("ACT_ARCANA_ABSORB_END"), "its success");
    event("AE_ARCANA_MINIGAME_FAIL", "");
    check(has("Arcana_AbsorbMinigameFail;killed 1 by the boss;controller ends;") && has("killed wall;") && boss->held == NOBODY && (did.clear(), true), "fail: the player inside dies");
    life = 100 ^ 0x5a5a5a5a;
    check(method<int(__fastcall*)(void*, void*)>(barrier, 352)(barrier, nullptr) == at<int(__cdecl*)(const char*)>(0x40002fb0)("ACT_END_FAIL"), "the wall goes away whole");
    did.clear();

    // Nobody is taken, and an interruption.
    start(ABSORB_BEGIN), over = true, ours(boss, npc::TASK_FAILED, reinterpret_cast<void*>(fails)), work(ABSORB_BEGIN);
    check(done("fails 1;") && !boss->can_take, "nobody was near");
    start(ABSORB_DURING), check(done("fails 1;"), "nothing to absorb");
    ours(boss, npc::TASK_FAILED, reinterpret_cast<void*>(own_failure));
    own_failure(boss, nullptr, 1), check(done("controller ends;shows;base fails;"), "a failure lets everything go");
    is_absorbing = false, own_failure(boss, nullptr, 1), check(done("base fails;"), "any other failure as usual");
    check(method<bool(__fastcall*)(void*, void*)>(boss, 821)(boss, nullptr), "its place as usual");

    // --- Shooting ---
    event("AE_ARCANA_SHOOTING_KICK_INFO", "1 2 3 4"), check(boss->kicks_needed == 2, "kicks for two players");
    event("AE_ARCANA_SHOOTING_START", ""), check(done("all<cc_camera_to_entity_attachment_fov 75.000000;;") && boss->shooting, "the shooting starts");
    event("AE_ARCANA_SHOOTING_BEGIN", ""), check(done("server<arcana_shooting_mode 1;;to -10,2,-32 facing 0,172,0;"), "from its place");
    run({"arcana_shooting_mode", "1"});
    check(done("+confinement_player1=1;1 does BattleIdle;1<cl_attack_keyclear;;+confinement_player2=1;2 does BattleIdle;2<cl_attack_keyclear;;"), "every player is tied");
    event("AE_ARCANA_SHOOTING_CAMERA_MOVE", "1.5 10 20 30 4 5 6");
    check(done("all<move_point_fix_view_cam_on 1.500000 10.000000 20.000000 30.000000 4.000000 5.000000 6.000000;"), "the camera of all goes to a point");
    event("AE_ARCANA_SHOOTING_CAMERA_MOVE", "1 2 3"), check(done(""), "with its seven numbers");
    enemy_now = one, event("AE_ARCANA_SHOOTING_TARGET_CHANGE", ""), check(done("enemy 2;"), "another target");
    two[npc::LIFE] = 1, event("AE_ARCANA_SHOOTING_TARGET_CHANGE", ""), check(done(""), "nobody else alive"), two[npc::LIFE] = 0;
    // One who comes back during it has lost the effect; its camera asks for it.
    the_player = two, effects[two].clear();
    run({"arcana_reconnet_shooting_mode", "1"}), run({"arcana_reconnet_shooting_mode", "1"}), check(done("+confinement_player2=1;"), "reconnection: tied again, once");
    run({"arcana_reconnet_shooting_mode"}), check(done(""), "a command with no word");
    two[0x21a4] = 1, run({"item_skill_useable", "0"}), check(!two[0x21a4], "no items"), run({"item_skill_useable", "1"}), check(two[0x21a4], "items again");
    auto weapon_breaks = [&] { boss->base[0x1bcc] = 0, *reinterpret_cast<int*>(raw + 0x1bb0) = 3, at<void(__fastcall*)(void*, void*, int)>(0x403abf40)(boss, nullptr, 1); return boss->base[0x1bcc] != 0; };
    check(!weapon_breaks(), "no weak point breaks while it shoots");
    player_action = "Fiona_SwordAttack", blow(boss, 347, one, 10), check(boss->kicks == 0, "only kicks count");
    player_action = "kick_01", blow(boss, 347, one, 10), check(boss->kicks == 1 && boss->shooting, "one kick"), did.clear();
    blow(boss, 347, two, 10), check(done("activity;all<move_point_fix_view_cam_off 1;arcana_kick_success -1;damage boss;") && !boss->shooting && !boss->kicks, "enough kicks stop it");
    check(weapon_breaks(), "weak points as usual");
    event("AE_ARCANA_SHOOTING_CAMERA_END", ""), event("AE_ARCANA_SHOOTING_END", "");
    check(done("all<move_point_fix_view_cam_off 1;server<arcana_shooting_mode 0;;"), "end of the shooting");
    run({"arcana_shooting_mode", "0"}), run({"arcana_shooting_mode", "0"}), check(done("-confinement_player1;-confinement_player2;"), "every player is free");

    // --- Status effects ---
    void *tie = made_effect("tie_up"), *infighter = made_effect("arcana_infighter");
    check(tie && infighter, "status effects tie_up and arcana_infighter");
    if (!tie || !infighter) return;
    owner_of_effect = one;
    // It goes in a field of the player, that the engine sends whenever it changes and to who comes back.
    const auto* sent = property(table_of("CHeroesPlayer"), "m_isOnlyKickMovement");
    const auto* sheet = property(table_of("CHeroesPlayer"), "m_polymorphSheet");
    check(sent && sheet && sent == sheet + 0x4c && *reinterpret_cast<const int*>(sent + 0x08) == 0 && *reinterpret_cast<const int*>(sent + 0x0c) == 1 && *reinterpret_cast<const int*>(sent + 0x34) == 1, "one bit, right after the sheet");
    auto sent_to = [&](void* player) {
        the_player = player;
        return value_sent("m_isOnlyKickMovement");
    };
    one[0x208] = 1;  // Then the change is only marked, without the edict of the engine.
    auto marked = [&] { const bool was = one[0x20c] != 0; return one[0x20c] = 0, was; };
    check(sent_to(one) == 0, "free to begin with"), marked(), did.clear();
    for (int i = 0; i < 2; ++i) {
        run_effect(tie, 1);
        check(sent_to(one) == 1 && sent_to(two) == 0 && marked() == !i && done(i ? "" : "1<cl_movementkeyclear;1<cl_attack_keyclear;"), "tied: only kicks, said once");
    }
    for (int i = 0; i < 2; ++i) {
        run_effect(tie, 3);
        check(sent_to(one) == 0 && marked() == !i && done(i ? "" : "1<cl_movementkeyclear;1<cl_attack_keyclear;"), "free, said once");
    }
    event("AE_ARCANA_INFIGHTER_INFO", "1 2 3 6 5 10 7 14"), check(boss->first_break == 3 && boss->second_break == 6, "breaks for two players");
    run_effect(infighter, 1);
    auto strike = [&](void* target) {
        float damage[40] = {};
        damage[12] = 100, reinterpret_cast<const char**>(damage)[24] = player_action;
        effects[one]["infighter_player"] = 2;
        run_effect(infighter, 4, damage, target);
        return damage[12];
    };
    attack[0x33] = 1;
    check(strike(boss) == 100 && done(""), "nothing before the time to break");
    event("AE_ARCANA_INFIGHTER_BREAK_START", ""), attack[0x33] = 0, check(strike(boss) == 100 && done(""), "nor with a weak attack");
    attack[0x33] = 1, check(strike(two) == 100 && done(""), "nor on another");
    check(strike(boss) == 350 && done("1<cc_arcana_infighter_attack_effect;group 1=1;activity;-infighter_player1;") && boss->first_broken, "first break");
    check(strike(boss) == 350 && done("1<cc_arcana_infighter_attack_effect;group 1=2;activity;arcana_broken_success -1;-infighter_player1;") && boss->second_broken, "second break");
    check(strike(boss) == 350 && done("1<cc_arcana_infighter_attack_effect;-infighter_player1;"), "no third");
    event("AE_ARCANA_INFIGHTER_BREAK_END", ""), check(strike(boss) == 100 && done(""), "the time to break ends");

    // --- Weak points, projectiles, events of every monster ---
    int& point = *reinterpret_cast<int*>(raw + 0x1bd4);
    *reinterpret_cast<unsigned*>(raw + 0x1c0c) = 0xffffffff, *reinterpret_cast<int*>(raw + 0x1bc4) = 2;
    *reinterpret_cast<void**>(raw + 0xbd8) = *reinterpret_cast<void**>(raw + 0xbe0) = controller;
    point = 0, call(828), check(done("base broken;"), "the first weak point as usual");
    point = 1, call(828), check(done("stop 12;stop 14;stop 14;break effect 1;"), "the second one is not told to the mission");
    *reinterpret_cast<void**>(raw + 0xbd8) = *reinterpret_cast<void**>(raw + 0xbe0) = nullptr;
    static void* mother_methods[340];
    static void* mother[] = {mother_methods};
    mother_methods[18] = reinterpret_cast<void*>(place_of_bolt), mother_methods[19] = reinterpret_cast<void*>(no_angles), mother_methods[318] = reinterpret_cast<void*>(target_of);
    bolt_methods[317] = reinterpret_cast<void*>(aim), bolt_methods[315] = reinterpret_cast<void*>(follow), *reinterpret_cast<void***>(bolt) = bolt_methods;
    const char* order = "arcana_orb 3 0.5";
    method<void(__fastcall*)(void*, void*, void*, const char**, void*, void*, const Vec*)>(boss, 240)(boss, nullptr, mother, &order, nullptr, nullptr, nullptr);
    check(did.find("arcana_orb;? at 100,0,80;thrown;follows 1;") == 0 && aims.size() == 3 && aims[2].x > 120 && near_to(aims[2].z, 130), "a projectile that ends throws three"), did.clear();
    event("AE_NPC_ATTACH_CAM", "attachment_CAM attachment_CAM_Targe"), check(done("all<cc_camera_to_entity_attachment_on 49 attachment_CAM attachment_CAM_Targe 0;;"), "camera of the monster");
    event("AE_NPC_SET_ATTACH_FOV", "80"), event("AE_NPC_DETACH_CAM", ""), check(done("all<cc_camera_to_entity_attachment_fov 80.000000;;all<cc_camera_to_entity_attachment_off 0;;"), "and back");
    const int monsters = *at<int*>(0x40d1ba98);
    *at<int*>(0x40d1ba98) = 0, effects.clear();
    event("AE_ADD_ACCUM_STATUS_EFFECT", "slow 300 1"), check(done(""), "four words to accumulate");
    for (int i = 0; i < 3; ++i) event("AE_ADD_ACCUM_STATUS_EFFECT", "slow 300 1 2");
    check(done("+slow1=1;+slow2=1;+slow1=2;+slow2=2;+slow1=2;+slow2=2;"), "one level more each time, up to the most");
    event("AE_ADD_ACCUM_STATUS_EFFECT", "slow 100 1 2"), event("AE_ADD_ACCUM_STATUS_EFFECT", "slow 300 1 2 2"), check(done(""), "only who is near, and an enemy");
    effects.clear(), effects[one]["slow"] = effects[two]["slow"] = 1;
    void *monster[] = {two}, *list_before = *at<void**>(0x40d1ba8c);
    party.pop_back(), *at<int*>(0x40d1ba98) = 1, *at<void**>(0x40d1ba8c) = monster;
    event("AE_ADD_ACCUM_STATUS_EFFECT", "slow 300 1 2"), check(done("+slow1=2;+slow?=0;"), "a monster that has it is asked for the level 0");
    effects.clear(), event("AE_ADD_ACCUM_STATUS_EFFECT", "slow 300 1 2"), check(done("+slow1=1;+slow?=1;"), "and one that does not, for the first");
    party.push_back(two), *at<void**>(0x40d1ba8c) = list_before;
    *at<int*>(0x40d1ba98) = monsters;
    std::printf("Arcana: struct of %zu bytes, wall of %zu\n", sizeof(Arcana), sizeof(Wall));
}
