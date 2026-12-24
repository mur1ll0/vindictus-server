// CNPC_Dullahan (180d56a40 to 180d595d0) and CNPC_Ghost (1808c4700 to 1808c5a90) of the NA server. From 70 % of his life
// he keeps a shield of ice and goes for the seal with his head; a bomb on the head takes his ghost out of the armor, and
// the two fight apart until the ghost comes back.
#include "../include/dullahan.h"
#include "../include/duel_loss.h"
#include "../../client-native/include/anim_events.h"

namespace {
using namespace entity;
using namespace npc;
using namespace dullahan;

SERVER(401523e0, void*, __fastcall, (void* list, void*, void* after, const char* name, void*, void*, void*, void*));
SERVER(4010ceb0, void, __fastcall, (void* entity, void*, const Vector* position));
SERVER(4010cfe0, void, __fastcall, (void* entity, void*, const Vector* angles));
SERVER(4010d900, void, __fastcall, (void* entity, void*, bool on));             // excludeAutoTargeting
SERVER(40118370, void, __fastcall, (void* entity, void*, int group));           // Collision group
SERVER(40025910, void, __fastcall, (void* self, void*, void* target));          // Target of the tasks
SERVER(40088d00, void, __fastcall, (void* navigator, void*, int activity));     // Movement activity
SERVER(40039c80, void, __fastcall, (void* self, void*, void* enemy, bool));     // CAI_BaseNPC: sets the enemy
SERVER(403c6680, void, __fastcall, (void* self, void*, void* enemy, bool));     // CHeroes_AI_BaseActor
SERVER(400332b0, void, __fastcall, (void* self, void*, const Vector*, const Vector*, const Vector*));  // CAI_BaseNPC: teleports
SERVER(403b2b80, void, __fastcall, (void* self, void*, void* damage));
SERVER(403a5860, int, __fastcall, (void* self, void*));                         // Mode now
SERVER(403cebc0, int, __fastcall, (void* self, void*, const char* mode));
SERVER(403acb70, int, __fastcall, (void* self, void*));                         // How it is down
SERVER(403c32e0, void, __fastcall, (void* self, void*));                        // Stands up at once
SERVER(403caeb0, bool, __fastcall, (void* self, void*));
SERVER(40654540, bool, __fastcall, (void* weak_points, void*));                 // One of them is breaking
SERVER(403d7160, void, __fastcall, (void* self, void*, int which, int count, float, float));  // Calls the monsters of `summon_zacco`
SERVER(405ff060, unsigned char*, __fastcall, (void* actions, void*, const char* name));       // A wide area attack
SERVER(405e82d0, void*, __cdecl, (const char* projectile, const Vector* at, const Vector* angles, void* by, int, int, int, int, int, int));
SERVER(405cdc50, void, __cdecl, (void* projectile, Vector, Vector));            // Throws it
SERVER(408efad0, void, __cdecl, (const Vector* way, Vector* angles));
SERVER(40537ed0, int, __fastcall, (void* player, void*));
SERVER(4035faa0, void, __cdecl, (int player, const char* what));                // Tells the mission something was done
SERVER(4038c130, void, __cdecl, (const char* text, const char* words, int, int));  // Message of the game to everybody
SERVER(408b88c0, int, __cdecl, (char* out, int size, const char* format, ...));
SERVER(40489830, void*, __fastcall, (void* self, void*, int flags));            // CNPC_NormalMonster: destructor
SERVER_DATA(40cb3740, unsigned char*);                                          // List of entities
SERVER_DATA(40f85c68, Vector);                                                  // Zero
SERVER_DATA(40f85c74, Vector);

constexpr int GET_PATH_TO_TARGET = 0x1a, GET_PATH_TO_SAVEPOSITION = 0x29, COND_NEW_SCHEDULE = 0x24, RUN = 7, ANGLES = 19, COLLISION_GROUP = 0x218,
              SERVER_COMMAND = 38, PROJECTILE_TARGET = 317, WIDE_AREA_ON = 0xd0, WIDE_AREA_OFF = 0xd3, IGNORES_PLAYERS = 1, BOMBS = 1;
constexpr unsigned MODE_AT_ONCE = 0x1ddd, WEAK_POINTS = 0x1e18, ACTIONS = 0xbf8, MEMORY = 0xe7c, IN_COVER = 2, SUMMONED = 0x1dc0, FIRST_SUMMONED = 0x1dcc,
                   ENTITY = 0x3fff, NOBODY = 0xffffffff, ATTACKER = 0x2c, AMOUNT = 0x30;
constexpr float GHOST_COMES = 5.0f, HEAD = 50.0f, PI = 3.1415927f, ARRIVAL = 100.0f;
constexpr Vector CENTER = {0, 115, 5};

constexpr const char *CLASS = "CNPC_Dullahan", *GHOST = "CNPC_Ghost", *ATTACK = "mode_attack", *LEVEL_1 = "mode_attack_hp_lv1", *LEVEL_2 = "mode_attack_hp_lv2",
                     *ICE = "mode_attack_ice", *LOW = "mode_attack_low", *LAST_1 = "mode_attack_last_lv1", *LAST_2 = "mode_attack_last_lv2";
struct { float life; const char *from, *to; } constexpr MODES[] = {
    {0.1f, LAST_1, LAST_2}, {0.3f, LOW, LAST_1}, {0.7f, LEVEL_2, ICE}, {0.8f, LEVEL_1, LEVEL_2}, {0.9f, ATTACK, LEVEL_1}};

constexpr Named SCHEDULES[] = {
    {"SCHED_DULLAHAN_SPIRIT_BATTLE", SPIRIT_BATTLE}, {"SCHED_DULLAHAN_RETURN_NORMAL_BATTLE", RETURN_NORMAL_BATTLE}, {"SCHED_DULLAHAN_ATTACK_SEAL", ATTACK_SEAL},
    {"SCHED_DULLAHAN_SHIELD", SHIELD}, {"SCHED_DULLAHAN_MOVE_TO_CENTER", MOVE_TO_CENTER}, {"SCHED_DULLAHAN_ROUTE_BLOCKED_ATTACK", ROUTE_BLOCKED_ATTACK},
    {"SCHED_DULLAHAN_DUEL_LOSE_DAMAGE", DUEL_LOSS}};
constexpr Named TASKS[] = {
    {"TASK_DULLAHAN_SPIRIT_SEPARATION", SEPARATION}, {"TASK_DULLAHAN_SPIRIT_COMBINE", COMBINE}, {"TASK_DULLAHAN_MOVE_TO_TARGET", MOVE_TO_TARGET},
    {"TASK_DULLAHAN_TARGET_SEAL", TARGET_SEAL}, {"TASK_DULLAHAN_EQUIP_SHIELD", EQUIP_SHIELD}, {"TASK_DULLAHAN_ROUTE_BLOCKED_ATTACK", DO_ROUTE_BLOCKED_ATTACK},
    {"TASK_DULLAHAN_IGNORE_COLLISION_ON", IGNORE_COLLISION}, {"TASK_DULLAHAN_DUEL_LOSE_DAMAGE", DO_DUEL_LOSS}};
constexpr Named CONDITIONS[] = {
    {"COND_DULLAHAN_SPIRIT_BATTLE_START", COND_BATTLE_START}, {"COND_DULLAHAN_SPIRIT_BATTLE_END", COND_BATTLE_END}, {"COND_DULLAHAN_ATTACK_SEAL", COND_ATTACK_SEAL},
    {"COND_DULLAHAN_EQUIP_SHIELD", COND_EQUIP_SHIELD}, {"COND_DULLAHAN_MOVE_TO_CENTER", COND_MOVE_TO_CENTER}, {"COND_DULLAHAN_ROUTE_BLOCKED", COND_ROUTE_BLOCKED},
    {"COND_DULLAHAN_DUEL_LOSE_DAMAGE", COND_DUEL_LOSS}};
int act_escape, act_fusion, act_route_blocked;
constexpr Number ACTIVITIES[] = {{"ACT_DULLAHAN_ESCAPE", &act_escape}, {"ACT_DULLAHAN_FUSION", &act_fusion}, {"ACT_DULLAHAN_ROUTE_BLOCKED_ATTACK", &act_route_blocked}};
int on_storm_start, on_storm_end, on_shield_create, on_shield_remove, on_seal_start, on_seal_end, on_fusion, on_center, on_look, on_stop_look;
constexpr Number EVENTS[] = {
    {"AE_DULLAHAN_STORM_BOLT_START", &on_storm_start}, {"AE_DULLAHAN_STORM_BOLT_END", &on_storm_end}, {"AE_DULLAHAN_SHIELD_CREATE", &on_shield_create},
    {"AE_DULLAHAN_SHIELD_REMOVE", &on_shield_remove}, {"AE_DULLAHAN_ATTACK_SEAL_START", &on_seal_start}, {"AE_DULLAHAN_ATTACK_SEAL_END", &on_seal_end},
    {"AE_DULLAHAN_GHOST_FUSION", &on_fusion}, {"AE_DULLAHAN_MOVE_TO_CENTER", &on_center}, {"AE_DULLAHAN_LOOKATTARGET", &on_look},
    {"AE_DULLAHAN_STOP_LOOKATTARGET", &on_stop_look}};
constexpr const char* TEXTS[] = {
    "\n\tSchedule\n\t\tSCHED_DULLAHAN_SPIRIT_BATTLE\tTasks\t\tTASK_DULLAHAN_SPIRIT_SEPARATION\t0\tInterrupts\n",
    "\n\tSchedule\n\t\tSCHED_DULLAHAN_RETURN_NORMAL_BATTLE\tTasks\t\tTASK_DULLAHAN_SPIRIT_COMBINE\t0\tInterrupts\n",
    "\n\tSchedule\n\t\tSCHED_DULLAHAN_ATTACK_SEAL\tTasks\t\tTASK_GET_PATH_TO_TARGET\t0\t\tTASK_DULLAHAN_MOVE_TO_TARGET\t0\t\tTASK_WAIT_FOR_MOVEMENT\t0"
    "\t\tTASK_STOP_MOVING\t0\t\tTASK_DULLAHAN_TARGET_SEAL\t0\tInterrupts\n",
    "\n\tSchedule\n\t\tSCHED_DULLAHAN_SHIELD\tTasks\t\tTASK_DULLAHAN_EQUIP_SHIELD\t0\tInterrupts\n",
    "\n\tSchedule\n\t\tSCHED_DULLAHAN_MOVE_TO_CENTER\tTasks\t\tTASK_DULLAHAN_IGNORE_COLLISION_ON\t0\t\tTASK_GET_PATH_TO_SAVEPOSITION\t0"
    "\t\tTASK_DULLAHAN_MOVE_TO_TARGET\t0\t\tTASK_WAIT_FOR_MOVEMENT\t0\t\tTASK_STOP_MOVING\t0\tInterrupts\t\tCOND_DULLAHAN_ROUTE_BLOCKED\n",
    "\n\tSchedule\n\t\tSCHED_DULLAHAN_ROUTE_BLOCKED_ATTACK\tTasks\t\tTASK_DULLAHAN_ROUTE_BLOCKED_ATTACK\t0\tInterrupts\n",
    "\n\tSchedule\n\t\tSCHED_DULLAHAN_DUEL_LOSE_DAMAGE\tTasks\t\tTASK_DULLAHAN_DUEL_LOSE_DAMAGE\t\t0\tInterrupts\t\tCOND_HEROES_FORCE_FLINCH\n"};

constexpr Named GHOST_SCHEDULES[] = {{"SCHED_GHOST_FUSION", GHOST_FUSION}};
constexpr Named GHOST_TASKS[] = {{"TASK_GHOST_FUSION", DO_GHOST_FUSION}, {"TASK_GHOST_DISAPPEAR", GHOST_DISAPPEAR}};
constexpr Named GHOST_CONDITIONS[] = {{"COND_GHOST_FUSION", COND_GHOST_FUSION}};
int act_ghost_fusion, on_ghost_fusion, on_ghost_move;
constexpr Number GHOST_ACTIVITIES[] = {{"ACT_GHOST_FUSION", &act_ghost_fusion}};
// The NA has a third one, AE_GHOST_MARK_TARGET, that its own animations only name in comments.
constexpr Number GHOST_EVENTS[] = {{"AE_DULLAHAN_GHOST_FUSION", &on_ghost_fusion}, {"AE_GHOST_MOVE_TO_DULLAHAN", &on_ghost_move}};
constexpr const char* GHOST_TEXTS[] = {"\n\tSchedule\n\t\tSCHED_GHOST_FUSION\tTasks\t\tTASK_GHOST_FUSION\t0\t\tTASK_GHOST_DISAPPEAR\t0\tInterrupts\n"};

using Loss = npc::DuelLoss<COND_DUEL_LOSS, DUEL_LOSS, DO_DUEL_LOSS>;
Mind mind(CLASS), ghost_mind(GHOST);
Table<SLOTS> table, ghost_table;

void set(void* self, int condition) { server_4002e6e0(self, nullptr, condition); }
bool in_mode(void* self, const char* mode) { return server_403a5860(self, nullptr) == server_403cebc0(self, nullptr, mode); }
void change_mode(void* self, const char* mode) { ask(self, CHANGE_MODE, mode); }
void* named(const char* name) { return server_401523e0(data_40cb3740, nullptr, nullptr, name, nullptr, nullptr, nullptr, nullptr); }
void act(void* self, int activity) { server_40029f70(self, nullptr, activity); }

Ghost* as_ghost(void* entity) { return entity && *static_cast<void**>(entity) == ghost_table.pointer() ? static_cast<Ghost*>(entity) : nullptr; }
Dullahan* as_dullahan(void* entity) { return is_dullahan(entity) ? static_cast<Dullahan*>(entity) : nullptr; }

// --- Dullahan ---

void find_seal(Dullahan* self) {
    void* seal = named("icehead");
    self->seal = seal ? rope::handle_of(seal) : NOBODY;
    self->seal_alive = seal != nullptr;
}

void interrupt(Dullahan* self) {  // 180d581f0
    set(self, COND_NEW_SCHEDULE);
    const int down = server_403acb70(self, nullptr);
    if (down == 1 || down == 2 || down == 4) server_403c32e0(self, nullptr);
}

void call_ghost_back(Dullahan* self) {  // 180d56e70
    if (Ghost* ghost = as_ghost(rope::from_handle(self->ghost))) set(ghost, COND_NEW_SCHEDULE), set(ghost, COND_GHOST_FUSION);
    self->ghost = NOBODY;
}

void fuse(Dullahan* self) {  // 180d587e0
    if (!in_mode(self, ICE) && !in_mode(self, LOW)) return call_ghost_back(self);
    interrupt(self);
    set(self, COND_BATTLE_END);
}

void show_shield(Dullahan* self, bool on) {  // 180d58910
    if (on && !in_mode(self, ICE) && !in_mode(self, LOW)) return;
    self->shield = on;
    self->shown_life = -1;
    tell_all("cocoon_gauge_visible %d", on ? 1 : 0);
}

void summon_ghost(Dullahan* self) {  // 180d58b60
    constexpr unsigned ENTRY = 0x0c;
    constexpr unsigned short NONE = 0xffff;
    server_403d7160(self, nullptr, 0, 1, 1.0f, 0.0f);
    const unsigned short first = field<unsigned short>(self, FIRST_SUMMONED);
    void* summoned = first == NONE ? nullptr : rope::from_handle(field<unsigned>(field<void*>(self, SUMMONED), first * ENTRY));
    if (!summoned) return;
    if (void* point = named(any_of(2) ? "ghost_spawn_02" : "ghost_spawn_01")) {
        const Vector at = rope::origin(point), angles = *ask<const Vector*>(point, ANGLES), still{};
        ask(summoned, TELEPORT, &at, &angles, &still);
    }
    if (Ghost* ghost = as_ghost(summoned)) {
        ghost->owner = rope::handle_of(self);
        self->ghost = rope::handle_of(ghost);
    }
    server_4010d900(summoned, nullptr, true);
}

void throw_storm(Dullahan* self) {  // 180d56ed0
    constexpr unsigned AREA_PLACE = 0x08, AREA_INFO = 0x20, RADIUS = 0x68;
    if (!self->storm || !self->area) return;
    const void* info = field<void*>(self->area, AREA_INFO);
    const float radius = info ? field<float>(const_cast<void*>(info), RADIUS) : 0.0f, turn = static_cast<float>(any_of(3600)) * (PI / 1800.0f);
    const Vector from = field<Vector>(self->area, AREA_PLACE) + Vector{rope::cosine(turn) * radius, rope::cosine(turn - PI / 2) * radius, HEAD};
    void* player = nullptr;
    for (int tries = most_players(); !player && tries > 0; --tries) {
        self->storm_player = self->storm_player % most_players() + 1;
        player = player_at(self->storm_player);
    }
    void* projectile = player ? server_405e82d0(self->storm_projectile, &data_40f85c68, &data_40f85c74, self, 0, 0, 0, 0, 0, 0) : nullptr;
    if (!projectile) return;
    const Vector to = rope::origin(player) + Vector{0, 0, HEAD}, way = rope::unit(to - from);
    Vector angles;
    server_408efad0(&way, &angles);
    ask(projectile, PROJECTILE_TARGET, to);
    server_4010ceb0(projectile, nullptr, &from);
    server_4010cfe0(projectile, nullptr, &angles);
    server_405cdc50(projectile, {}, {});
}

void start_storm(Dullahan* self, const anim_event::Words& words) {
    if (words.count() < 3 || !self->wide_area) return;
    self->storm_every = words.number(2);
    self->storm = true;
    if (void* actions = field<void*>(self, ACTIONS)) {
        self->area = server_405ff060(actions, nullptr, words.text(0));
        if (!self->area) return;
        server_408b88c0(self->storm_projectile, sizeof(self->storm_projectile), "%s", words.text(1));
    }
    self->storm_next = now() + self->storm_every;
}

void look_from(Dullahan* self, const anim_event::Words& words) {
    if (words.count() < 3 || words.integer(2) != 1) return;
    char text[160];
    server_408b88c0(text, sizeof(text), "cc_camera_to_entity_attachment_on %d %s %s;", rope::handle_of(self) & ENTITY, words.text(0), words.text(1));
    for (int i = 1; i <= most_players(); ++i)
        if (void* player = player_at(i)) rope::command(player, text);
}

void __fastcall on_event(Dullahan* self, void*, const anim_event::Event* event) {
    const int id = event->id;
    if (id == WIDE_AREA_ON || id == WIDE_AREA_OFF) self->wide_area = id == WIDE_AREA_ON;
    bool ours = false;
    for (const Number& known : EVENTS) ours = ours || *known.id == id;
    if (!ours) return server_403d7a90(self, nullptr, event);
    const anim_event::Words words(event->options);
    if (id == on_storm_start) {
        start_storm(self, words);
    } else if (id == on_storm_end) {
        self->storm = false;
        self->area = nullptr;
        if (self->collision != NO_GROUP) server_40118370(self, nullptr, self->collision);
    } else if (id == on_shield_create || id == on_shield_remove) {
        show_shield(self, id == on_shield_create);
    } else if (id == on_seal_start) {
        set(self, COND_ATTACK_SEAL);
    } else if (id == on_seal_end) {
        self->attacks_seal = false;
    } else if (id == on_fusion) {
        fuse(self);
    } else if (id == on_center) {
        call_ghost_back(self);
        set(self, COND_NEW_SCHEDULE);
        set(self, COND_MOVE_TO_CENTER);
    } else if (id == on_look) {
        look_from(self, words);
    } else if (id == on_stop_look) {
        for (int i = 1; i <= most_players(); ++i)
            if (void* player = player_at(i)) rope::command(player, "cc_camera_to_entity_attachment_off;");
    }
}

void show_life(Dullahan* self) {  // The client of the NA reads it from the entity (180b55930).
    const int life = hidden(self, HEALTH);
    if (!self->shield || life == self->shown_life) return;
    self->shown_life = life;
    if (life < 1) return tell_all("cocoon_gauge_visible %d", 0);
    const LifeLine shown = life_line(life, hidden(self, MAX_HEALTH));
    tell_all("cocoon_gauge_update %d %d", shown.life, shown.each);
}

void look_at_life(Dullahan* self) {
    if (server_40654540(self->base + WEAK_POINTS, nullptr)) return;
    const float life = static_cast<float>(hidden(self, HEALTH)) / static_cast<float>(hidden(self, MAX_HEALTH));
    for (const auto& change : MODES) {
        if (life >= change.life) continue;
        if (in_mode(self, change.from)) {
            interrupt(self);
            change_mode(self, change.to);
        }
        return;
    }
}

void __fastcall think(Dullahan* self, void*) {
    if (self->seal_alive && !rope::from_handle(self->seal)) {  // The NA is told by the seal itself (virtual 62).
        self->seal_alive = self->attacks_seal = false;
        set(self, COND_EQUIP_SHIELD);
    }
    if (self->wide_area && now() > self->storm_next) {
        self->storm_next = now() + self->storm_every;
        throw_storm(self);
    }
    if (self->summon && now() > self->split_at + GHOST_COMES) {
        self->summon = false;
        if (in_mode(self, ICE) || in_mode(self, LOW)) summon_ghost(self);
    }
    if (now() > self->next_look) {
        self->next_look = now() + 1.0f;
        look_at_life(self);
    }
    show_life(self);
    server_403c1040(self, nullptr);
}

int __fastcall select_schedule(Dullahan* self, void*) {
    for (int i = 0; i <= COND_ROUTE_BLOCKED - COND_BATTLE_START; ++i) {
        const int condition = COND_BATTLE_START + i;
        if (!server_4002e740(self, nullptr, condition)) continue;
        if (condition == COND_ATTACK_SEAL) {
            self->attacks_seal = true;
            if (!rope::from_handle(self->seal)) find_seal(self);
        } else if (condition == COND_ROUTE_BLOCKED) {
            server_4002e820(self, nullptr, condition);
        }
        return SPIRIT_BATTLE + i;  // Both lists are in the same order.
    }
    return Loss::select(self);
}

void __fastcall start_task(Dullahan* self, void*, const int* task) {
    switch (*task) {
        case GET_PATH_TO_TARGET:
            server_40025910(self, nullptr, rope::from_handle(self->seal));
            break;
        case GET_PATH_TO_SAVEPOSITION:
            go_to(self, CENTER, ARRIVAL);
            return complete_task(self);
        case SEPARATION:
            server_4002e820(self, nullptr, COND_BATTLE_START);
            field<bool>(self, MODE_AT_ONCE) = true;
            change_mode(self, LOW);
            act(self, act_escape);
            self->summon = self->split = true;
            self->split_at = now();
            return server_4035faa0(-1, "spirit_separation");
        case COMBINE:
            server_4002e820(self, nullptr, COND_BATTLE_END);
            change_mode(self, ICE);
            call_ghost_back(self);
            self->split = false;
            self->bombs = 0;
            return act(self, act_fusion);
        case MOVE_TO_TARGET:
            server_40088d00(field<void*>(self, NAVIGATOR), nullptr, RUN);
            field<unsigned>(self, MEMORY) &= ~IN_COVER;
            return complete_task(self);
        case TARGET_SEAL:
            return ask(self, SET_ENEMY, rope::from_handle(self->seal), true);
        case EQUIP_SHIELD:
            complete_task(self);
            return change_mode(self, ICE);
        case DO_ROUTE_BLOCKED_ATTACK:
            return act(self, act_route_blocked);
        case IGNORE_COLLISION:
            if (self->collision == NO_GROUP) {
                self->collision = field<int>(self, COLLISION_GROUP);
                server_40118370(self, nullptr, IGNORES_PLAYERS);
            }
            return complete_task(self);
    }
    server_403cc780(self, nullptr, task);
}

void __fastcall run_task(Dullahan* self, void*, const int* task) {
    switch (*task) {
        case SEPARATION:
        case COMBINE:
            if (ask<bool>(self, IS_ACTIVITY_FINISHED)) complete_task(self);
            return;
        case TARGET_SEAL:
            return complete_task(self);
        case DO_ROUTE_BLOCKED_ATTACK:
            ask(self, AUTO_MOVEMENT, 0, 0);
            if (!ask<bool>(self, IS_ACTIVITY_FINISHED)) return;
            complete_task(self);
            return set(self, COND_MOVE_TO_CENTER);
    }
    server_403d43c0(self, nullptr, task);
}

void __fastcall task_failed(Dullahan* self, void*, int why) {
    constexpr int ROUTE[] = {0xb, 0xc, 0xd, 0xe, 0xf, 0x14, 0x16, 0x19};  // The reasons of a route
    for (int failed : ROUTE)
        if (why == failed && server_4006fa50(self, nullptr, MOVE_TO_CENTER, false)) set(self, COND_ROUTE_BLOCKED);
    server_403ac650(self, nullptr, why);
}

void __fastcall choose_interrupts(Dullahan* self, void*) {
    Loss::interrupts(self, nullptr);
    if (!server_4006fa50(self, nullptr, ROUTE_BLOCKED_ATTACK, false)) server_4002ebf0(self, nullptr, COND_ROUTE_BLOCKED);
}

void __fastcall set_enemy(Dullahan* self, void*, void* enemy, bool remember) {
    void* seal = self->attacks_seal ? rope::from_handle(self->seal) : nullptr;
    if (seal) server_40039c80(self, nullptr, seal, true);
    else server_403c6680(self, nullptr, enemy, remember);
}

void __fastcall spawn(Dullahan* self, void*) {
    server_403e1db0(self, nullptr);
    ask(self, 449);
    find_seal(self);
    self->next_look = now() + 1.0f;
}

const char* __cdecl class_name() { return CLASS; }

void* begin(int bytes, Table<SLOTS>& own) {
    void* self = server_400ffe30(bytes);
    if (!self) return nullptr;
    server_40489760(self, nullptr);
    *static_cast<void**>(self) = own.pointer();
    return self;
}

void* __fastcall create(Factory*, void*, const char* name) {
    auto* self = static_cast<Dullahan*>(begin(sizeof(Dullahan), table));
    if (!self) return nullptr;
    mind.learn(SCHEDULES, TASKS, CONDITIONS, ACTIVITIES, EVENTS, TEXTS);
    self->seal = self->ghost = NOBODY;
    self->seal_alive = self->attacks_seal = self->split = self->summon = self->wide_area = self->storm = self->shield = false;
    self->split_at = self->storm_next = self->next_look = 0.0f;
    self->storm_every = 0.5f;
    self->bombs = self->storm_player = 0;
    self->area = nullptr;
    self->storm_projectile[0] = 0;
    self->shown_life = -1;
    self->collision = NO_GROUP;
    return finish(self, name);
}
int __fastcall size(Factory*, void*) { return sizeof(Dullahan); }

// --- Ghost ---

void __fastcall on_ghost_event(Ghost* self, void*, const anim_event::Event* event) {
    if (event->id == on_ghost_fusion) {
        if (Dullahan* owner = as_dullahan(rope::from_handle(self->owner))) fuse(owner);
    } else if (event->id == on_ghost_move) {
        set(self, COND_NEW_SCHEDULE);
        self->returns = true;
    } else {
        server_403d7a90(self, nullptr, event);
    }
}

int __fastcall select_ghost_schedule(Ghost* self, void*) {
    return server_4002e740(self, nullptr, COND_GHOST_FUSION) ? GHOST_FUSION : server_403da840(self, nullptr);
}

void __fastcall start_ghost_task(Ghost* self, void*, const int* task) {
    if (*task == DO_GHOST_FUSION) {
        server_4002e820(self, nullptr, COND_GHOST_FUSION);
        act(self, act_ghost_fusion);
    } else if (*task == GHOST_DISAPPEAR) {  // The players look at the Dullahan again.
        char text[96];
        void* owner = rope::from_handle(self->owner);
        server_408b88c0(text, sizeof(text), "cc_redirect_command cc_player_set_init_targeting_boss %d;", owner ? self->owner & ENTITY : 0);
        ask(data_40d6ee50, SERVER_COMMAND, static_cast<const char*>(text));
        complete_task(self);
    } else {
        server_403cc780(self, nullptr, task);
    }
}

void __fastcall run_ghost_task(Ghost* self, void*, const int* task) {
    if (*task != DO_GHOST_FUSION) return server_403d43c0(self, nullptr, task);
    if (ask<bool>(self, IS_ACTIVITY_FINISHED)) complete_task(self);
}

// The player who took more of its life is its enemy.
void __fastcall ghost_hurt(Ghost* self, void*, void* damage) {
    void* attacker = rope::from_handle(field<unsigned>(damage, ATTACKER));
    const unsigned number = attacker && rope::is_player(attacker) ? field<unsigned>(damage, ATTACKER) & ENTITY : 0;
    if (number && number < Ghost::PLAYERS) {
        const float total = self->damage[number] += field<float>(damage, AMOUNT);
        if (total > self->most_damage) {
            self->returns = false;
            self->most_damage = total;
            ask(self, SET_ENEMY, attacker, true);
        }
    }
    server_403b2b80(self, nullptr, damage);
}

void __fastcall set_ghost_enemy(Ghost* self, void*, void* enemy, bool remember) {
    if (self->returns) server_40039c80(self, nullptr, rope::from_handle(self->owner), true);
    else server_403c6680(self, nullptr, enemy, remember);
}

void forget_damage(Ghost* self) {
    for (float& damage : self->damage) damage = 0.0f;
    self->most_damage = 0.0f;
}

void __fastcall teleport_ghost(Ghost* self, void*, const Vector* at, const Vector* angles, const Vector* speed) {
    forget_damage(self);
    server_400332b0(self, nullptr, at, angles, speed);
}

void __fastcall spawn_ghost(Ghost* self, void*) {
    server_403e1db0(self, nullptr);
    server_4010d900(self, nullptr, false);
    ask(self, 449);
}

const char* __cdecl ghost_class_name() { return GHOST; }

void* __fastcall create_ghost(Factory*, void*, const char* name) {
    auto* self = static_cast<Ghost*>(begin(sizeof(Ghost), ghost_table));
    if (!self) return nullptr;
    ghost_mind.learn(GHOST_SCHEDULES, GHOST_TASKS, GHOST_CONDITIONS, GHOST_ACTIVITIES, GHOST_EVENTS, GHOST_TEXTS);
    self->owner = NOBODY;
    self->returns = false;
    forget_damage(self);
    return finish(self, name);
}
int __fastcall ghost_size(Factory*, void*) { return sizeof(Ghost); }

void* const factory_table[] = {reinterpret_cast<void*>(create), reinterpret_cast<void*>(server_40271a10), reinterpret_cast<void*>(size)};
void* const ghost_factory_table[] = {reinterpret_cast<void*>(create_ghost), reinterpret_cast<void*>(server_40271a10), reinterpret_cast<void*>(ghost_size)};
Factory factory = {factory_table}, ghost_factory = {ghost_factory_table};
}  // namespace

bool dullahan::is_dullahan(void* entity) { return entity && *static_cast<void**>(entity) == table.pointer(); }

void dullahan::bomb_hit(Dullahan* self, void* player) {  // 180d57660
    if (!in_mode(self, ICE) || self->split || server_403caeb0(self, nullptr) || server_40654540(self->base + WEAK_POINTS, nullptr) || self->bombs >= BOMBS) return;
    if (player) server_4035faa0(server_40537ed0(player, nullptr), "spiritbomb_blast");
    char words[32];
    server_408b88c0(words, sizeof(words), "%d %d", ++self->bombs, BOMBS);
    server_4038c130("GameUI_Heroes_dullahan_bomb_count", words, 0, 0);
    if (self->bombs < BOMBS) return;
    interrupt(self);
    set(self, COND_BATTLE_START);
    self->bombs = 0;
}

// The first entry of the global constructors after the ones that lend npc_normal_monster to the names of the NA.
SERVER(40a04eb0, void, __cdecl, (void));
SLOT(40a3a33c, void, __cdecl, (void)) {
    server_40a04eb0();
    table.copy(&data_40b63e7c);
    table.set(CLASS_NAME, class_name);
    table.set(SPAWN, spawn);
    table.set(ANIM_EVENT, on_event);
    table.set(THINK, think);
    table.set(SELECT_SCHEDULE, select_schedule);
    table.set(START_TASK, start_task);
    table.set(RUN_TASK, run_task);
    table.set(TASK_FAILED, task_failed);
    table.set(INTERRUPTS, choose_interrupts);
    table.set(SET_ENEMY, set_enemy);
    Loss::put(table);
    MindSlots<mind>::put(table);
    take_factory(&factory, "npc_dullahan");

    ghost_table.copy(&data_40b63e7c);
    ghost_table.set(CLASS_NAME, ghost_class_name);
    ghost_table.set(SPAWN, spawn_ghost);
    ghost_table.set(HURT, ghost_hurt);
    ghost_table.set(TELEPORT, teleport_ghost);
    ghost_table.set(ANIM_EVENT, on_ghost_event);
    ghost_table.set(SELECT_SCHEDULE, select_ghost_schedule);
    ghost_table.set(START_TASK, start_ghost_task);
    ghost_table.set(RUN_TASK, run_ghost_task);
    ghost_table.set(SET_ENEMY, set_ghost_enemy);
    MindSlots<ghost_mind>::put(ghost_table);
    take_factory(&ghost_factory, "npc_ghost");
}
