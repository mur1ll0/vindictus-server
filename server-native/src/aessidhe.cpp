// CNPC_Aessidhe of the NA server (180bd9140 to 180bdf9a0): the last boss of S3 EP8. She strikes with spears out of portals and
// with lasers, calls monsters through the portals of the arena and drags the players into the void: one of them has to reach
// the marked portal in time.
#include "../include/aessidhe.h"
#include "../include/duel_loss.h"

namespace {
using namespace entity;
using namespace npc;
using namespace aessidhe;

SERVER(400380e0, void, __fastcall, (void* entity, void*, unsigned flag));         // Adds a spawn flag
SERVER(40038130, void, __fastcall, (void* entity, void*, unsigned flag));         // Removes it
SERVER(4010d170, void, __fastcall, (void* entity, void*, const Vector* position));  // From its parent
SERVER(4010d210, void, __fastcall, (void* entity, void*, const Vector* angles));
SERVER(401034f0, int, __fastcall, (void* entity, void*));                         // Team
SERVER(400d44a0, int, __fastcall, (void* entity, void*, const char* attachment));
SERVER(400d3430, int, __fastcall, (void* entity, void*, const char* sequence));
SERVER(40275c80, void, __fastcall, (void* prop, void*, int sequence));
SERVER(406a5920, void*, __cdecl, (const char* entity, int index));                // Creates one of the map
SERVER(402fac60, int, __cdecl, (void* entity));                                   // Spawns it
SERVER(402f9b60, void, __cdecl, (void* entity));                                  // Removes it
SERVER(40114940, int, __cdecl, (const char* model, bool));
SERVER(401523e0, void*, __fastcall, (void* list, void*, void* after, const char* name, void*, void*, void*, void*));
SERVER(40151b20, void*, __fastcall, (void* list, void*, void* after, const char* class_name));
SERVER(401d87e0, void, __fastcall, (void* maker, void*, void* input));            // CBaseNPCMaker: input Spawn
SERVER(403a4440, void, __fastcall, (void* self, void*, void* action, void* victim));  // Hit someone
SERVER(403a5860, void*, __fastcall, (void* self, void*));                         // Mode now
SERVER(403cebc0, void*, __fastcall, (void* self, void*, const char* mode));
SERVER(403cee00, void, __fastcall, (void* self, void*, const char* mode));        // Changes it
SERVER(403c6680, void, __fastcall, (void* self, void*, void* enemy, bool));
SERVER(403e0680, void, __fastcall, (void* self, void*, void* damage));            // Killed
SERVER(403baae0, void, __fastcall, (void* self, void*));                          // A duel of keys begins
SERVER(403bab10, void, __fastcall, (void* self, void*, bool));                    // and ends
SERVER(40842200, void, __fastcall, (void* self, void*, void*));
SERVER(403a6830, Vector*, __fastcall, (void* self, void*, Vector* floor));
SERVER(403d4170, void, __fastcall, (void* self, void*, const Vector* to, bool, bool));
SERVER(402fb650, int, __cdecl, (void* entity, unsigned mask));                    // Drops it to the floor
SERVER(40654540, bool, __fastcall, (void* weak_points, void*));                   // One of them is breaking
SERVER(40654120, Vector*, __fastcall, (void* weak_points, void*, Vector* offset));  // Where the player of a duel stands
SERVER(408ef790, void, __cdecl, (const Vector* angles, Vector* forward));
SERVER(408efad0, void, __cdecl, (const Vector* direction, Vector* angles));
SERVER(4035faa0, void, __cdecl, (int player, const char* what));                  // Tells the mission something was done
SERVER(40537ed0, int, __fastcall, (void* player, void*));                         // Number of the player in the battle
SERVER(408bcca0, const char*, __fastcall, (void* text, void*));
SERVER(40994755, int, __cdecl, (const char* a, const char* b));
SERVER(401d3890, void*, __cdecl, (unsigned bytes));
SERVER(408bc430, void*, __fastcall, (void* self, void*, const char* name, void* run, const char* help, int flags, void* complete));
SERVER(405f95c0, unsigned short, __fastcall, (void* actions, void*));             // First and next wide area attack
SERVER(405f96a0, unsigned short, __fastcall, (void* actions, void*, unsigned at));
SERVER_DATA(40cb3740, unsigned char*);  // List of entities
SERVER_DATA(40e061e8, int);             // ACT_HEROES_DUEL_WIN

// Capture of players
SERVER(4065d8b0, void*, __fastcall, (void* self, void*, void* owner, bool, bool));  // SnatchControllerNPC: constructor
SERVER(4065c420, void, __fastcall, (void* self, void*, const char* action));        // An action that captures
SERVER(4065c440, bool, __fastcall, (void* self, void*, const char* action));
SERVER(4065c4a0, bool, __fastcall, (void* self, void*, void* player, const char* bone, const char* attachment));
SERVER(400fd1b0, void*, __fastcall, (void* entity, void*));                         // The model that moves it
SERVER(400cfce0, bool, __fastcall, (void* entity, void*, int attachment, Vector* position, Vector* angles));
SERVER(400d3ca0, int, __fastcall, (void* entity, void*, const char* bone));
SERVER(400d3cc0, void, __fastcall, (void* entity, void*, int bone, Vector* position, Vector* angles));
SERVER_DATA(40bd92ac, void*);  // Virtual table of SnatchControllerNPC
constexpr int SNATCH_SLOTS = 26, SNATCH_TAKE = 2, SNATCH_HOLD = 20, SNATCH_SIZE = 100;

constexpr const char* CLASS = "CNPC_Aessidhe";
constexpr const char* NAME_OF_NPC = "npc_aessidhe";
constexpr const char *VACUUM_MODE = "mode_vaccum", *MODE_1 = "mode_attack_1", *MODE_2 = "mode_attack_2", *TARGET_PORTAL = "target_portal";
constexpr const char* CHASED_EFFECT = "effects/player/arisha/drain_success_01.efx";
constexpr const char* MAKER = "summon_npc_template_maker_";
constexpr const char* SNATCHES = "aessidhe_attack_float_dash_front";
constexpr float LAST_LIFE = 0.3f, FELL = 30.0f, DUEL_DISTANCE = 30.0f;
constexpr unsigned WEAK_POINTS = 0x1e18, WIDE_ATTACKS = 0xbf8, OWNER = 0x210, LAST_POSITION = 0x167c, SPAWN_FLAG = 0x40000, BLOCKS_SLIDE = 0x400000,
                   FLOOR_MASK = 0x202440b, DAMAGE_ACTION = 0x60, PROP_IS_OFF = 0x990;
constexpr int PRECACHE = 27;
constexpr int HIT_SOMEONE = 70, KILLED = 75, CLASS_ID = 58, BEFORE_CHASE = 293, SET_MODEL = 28, SET_OWNER = 21, ACTIVATE = 35, SET_TEAM = 110, PROP_OFF = 321,
              PROP_ON = 322, TRIGGER_ENABLE = 244, TRIGGER_DISABLE = 245, DUEL_PLACE = 839, DUEL_BEGIN = 840, DUEL_END = 841, WIDE_END = 1;
constexpr int COND_DUEL = 0x7e, FORCE_FLINCH = 0xde, PLAY_CUSTOM_ACTIVITY = 0xd2;
constexpr const char* MODELS[] = {
    "models/weapon/_monster/spear/spear_aessidhe_portal.mdl", "models/weapon/_monster/spear/spear_aessidhe_portal_big.mdl",
    "models/weapon/_monster/etc/beam_laser_aessidhe_01.mdl", "models/weapon/_monster/etc/beam_laser_aessidhe_02.mdl",
    "models/weapon/_monster/etc/beam_laser_aessidhe_03.mdl", "models/weapon/_monster/etc/beam_laser_aessidhe_04.mdl",
    "models/monster/aessidhe/aessidhe_braha_young.mdl", "models/monster/aessidhe/aessidhe_braha_old.mdl", "models/monster/aessidhe/aessidhe_big.mdl",
    "models/monster/kraken/aessidhe_kraken_legs_short_spike.mdl",
};

constexpr Named SCHEDULES[] = {{"SCHED_AESSIDHE_VACUUM_SUCCESS", VACUUM_SUCCESS}, {"SCHED_AESSIDHE_VACUUM_FAIL", VACUUM_FAIL},
                               {"SCHED_AESSIDHE_DUEL_LOSE_DAMAGE", DUEL_LOSS}};
constexpr Named TASKS[] = {{"TASK_AESSIDHE_VACUUM_SUCCESS", DO_SUCCESS}, {"TASK_AESSIDHE_VACUUM_FAIL", DO_FAIL}, {"TASK_AESSIDHE_VACUUM_FAIL_EMPTY", DO_FAIL_EMPTY},
                           {"TASK_AESSIDHE_ATTACK_TELEPORT_1", DO_TELEPORT}, {"TASK_AESSIDHE_DUEL_LOSE_DAMAGE", DO_DUEL_LOSS}};
constexpr Named CONDITIONS[] = {{"COND_AESSIDHE_VACUUM_SUCCESS", COND_SUCCESS}, {"COND_AESSIDHE_VACUUM_FAIL", COND_FAIL},
                                {"COND_AESSIDHE_DUEL_LOSE_DAMAGE", COND_DUEL_LOSS}};
int act_success, act_fail, act_fail_empty, act_teleport;
constexpr Number ACTIVITIES[] = {{"ACT_AESSIDHE_VACUUM_SUCCESS", &act_success}, {"ACT_AESSIDHE_VACUUM_FAIL", &act_fail}, {"ACT_AESSIDHE_VACUUM_FAIL_EMPTY", &act_fail_empty},
                                 {"ACT_AESSIDHE_ATTACK_TELEPORT_1", &act_teleport}};
int on_create, on_attack, on_attack_all, on_remove, on_remove_all, on_fire, on_fire_end, on_summon, on_storm, on_storm_end, on_warning, on_normal, on_find, on_show,
    on_fail, on_vacuum, on_plane, on_hooks, on_hooks_end, on_clips, on_clips_end, on_block, on_block_end, on_portal, on_portal_all, on_portal_end, on_portal_all_end;
constexpr Number EVENTS[] = {
    {"AE_AESSIDHE_CREATE_SPEAR", &on_create}, {"AE_AESSIDHE_ATTACK_SPEAR", &on_attack}, {"AE_AESSIDHE_ATTACK_ALL_SPEARS", &on_attack_all},
    {"AE_AESSIDHE_REMOVE_SPEAR", &on_remove}, {"AE_AESSIDHE_REMOVE_ALL_SPEARS", &on_remove_all}, {"AE_AESSIDHE_LAZER_FIRE", &on_fire},
    {"AE_AESSIDHE_LAZER_END", &on_fire_end}, {"AE_AESSIDHE_SUMMON", &on_summon}, {"AE_AESSIDHE_ACTIVATE_STORM", &on_storm},
    {"AE_AESSIDHE_DEACTIVATE_STORM", &on_storm_end}, {"AE_AESSIDHE_PORTAL_WARNING_EFFECT", &on_warning}, {"AE_AESSIDHE_PORTAL_NORMAL_EFFECT", &on_normal},
    {"AE_AESSIDHE_FIND_CHASING_TARGET", &on_find}, {"AE_AESSIDHE_SHOW_CHASING_TARGET_EFFECT", &on_show}, {"AE_AESSIDHE_SET_VACUUM_FAIL_CONDITION", &on_fail},
    {"AE_AESSIDHE_ACTIVATE_VACUUM", &on_vacuum}, {"AE_AESSIDHE_ACTIVATE_PORTAL_PLANE", &on_plane}, {"AE_AESSIDHE_ACTIVATE_ANCHORS", &on_hooks},
    {"AE_AESSIDHE_DEACTIVATE_ANCHORS", &on_hooks_end}, {"AE_AESSIDHE_ACTIVATE_CLIPS", &on_clips}, {"AE_AESSIDHE_DEACTIVATE_CLIPS", &on_clips_end},
    {"AE_AESSIDHE_ACTIVATE_BLOCK_SLIDE", &on_block}, {"AE_AESSIDHE_DEACTIVATE_BLOCK_SLIDE", &on_block_end},
    // Of the four ent_aessidhe_portal the class makes: no animation of the NA turns them on, the portals seen are of the map.
    {"AE_AESSIDHE_ENABLE_PORTAL", &on_portal}, {"AE_AESSIDHE_ENABLE_PORTAL_ALL", &on_portal_all}, {"AE_AESSIDHE_DISABLE_PORTAL", &on_portal_end},
    {"AE_AESSIDHE_DISABLE_PORTAL_ALL", &on_portal_all_end},
};
constexpr const char* TEXTS[] = {
    "\n\tSchedule\n\t\tSCHED_AESSIDHE_VACUUM_SUCCESS\tTasks\t\tTASK_AESSIDHE_VACUUM_SUCCESS\t\t0\tInterrupts\n",
    "\n\tSchedule\n\t\tSCHED_AESSIDHE_VACUUM_FAIL\tTasks\t\tTASK_AESSIDHE_VACUUM_FAIL\t\t0\t\tTASK_AESSIDHE_VACUUM_FAIL_EMPTY\t0"
    "\t\tTASK_AESSIDHE_ATTACK_TELEPORT_1\t0\tInterrupts\n",
    "\n\tSchedule\n\t\tSCHED_AESSIDHE_DUEL_LOSE_DAMAGE\tTasks\t\tTASK_AESSIDHE_DUEL_LOSE_DAMAGE\t\t0\tInterrupts\t\tCOND_HEROES_FORCE_FLINCH\n",
};

using Loss = npc::DuelLoss<COND_DUEL_LOSS, DUEL_LOSS, DO_DUEL_LOSS>;
Mind mind(CLASS);
Table<SLOTS> table;
Table<SNATCH_SLOTS> capture_table;
struct Command { unsigned char raw[0x40]; } command;

void* named(const char* name) { return server_401523e0(data_40cb3740, nullptr, nullptr, name, nullptr, nullptr, nullptr, nullptr); }
unsigned handle_named(const char* name) {
    void* found = named(name);
    return found ? rope::handle_of(found) : NOBODY;
}
void touch(Boss* self, unsigned trigger) {
    if (void* found = rope::from_handle(trigger)) ask(found, TOUCH, static_cast<void*>(self));
}
void close_runs(Boss* self) {
    for (unsigned run : self->run)
        if (void* trigger = rope::from_handle(run)) ask(trigger, TRIGGER_DISABLE);
}

// --- Spears ---

Spear* spear_of(Boss* self, const char* id) {
    for (int i = 0; i < self->spear_count; ++i)
        if (!server_40994755(self->spears[i].id, id)) return &self->spears[i];
    return nullptr;
}
void move_spear(const Spear& spear, const char* sequence) {
    void* prop = rope::from_handle(spear.prop);
    if (prop && !field<bool>(prop, PROP_IS_OFF)) server_40275c80(prop, nullptr, server_400d3430(prop, nullptr, sequence));
}
void create_spear(Boss* self, const anim_event::Words& words) {  // 180bda4e0
    if (words.count() < 4) return;
    Vector angles{}, position{};
    if (words.count() > 6) angles = {words.number(4), words.number(5), words.number(6)};
    if (words.count() > 9) position = {words.number(7), words.number(8), words.number(9)};
    Spear* spear = spear_of(self, words.text(0));
    void* prop = spear ? rope::from_handle(spear->prop) : nullptr;
    const bool made = !prop;
    if (!prop) prop = server_406a5920("prop_aessidhe_spear", -1);
    if (!prop) return;
    if (!spear) {
        if (self->spear_count == SPEARS) return server_402f9b60(prop);
        spear = &self->spears[self->spear_count++];
        *spear = {};
        const char* id = words.text(0);
        for (int i = 0; id[i] && i + 1 < NAME; ++i) spear->id[i] = id[i];
    }
    spear->prop = rope::handle_of(prop);
    server_40114940(words.text(1), false);
    ask(prop, SET_MODEL, words.text(1));
    if (made) {
        server_402fac60(prop);
        ask(prop, ACTIVATE);
    }
    ask(prop, SET_OWNER, static_cast<void*>(self));
    ask(prop, SET_PARENT, static_cast<void*>(self), server_400d44a0(self, nullptr, words.text(2)), -1);
    server_4010d170(prop, nullptr, &position);
    server_4010d210(prop, nullptr, &angles);
    ask(prop, SET_TEAM, server_401034f0(self, nullptr));
    server_40275c80(prop, nullptr, server_400d3430(prop, nullptr, "idle"));
    if (words.integer(3)) ask(prop, SET_PARENT, static_cast<void*>(nullptr), -1, -1);  // Stays where she was
    InputData none{};
    ask(prop, PROP_ON, &none);
}
void put_away(const Spear& spear) {
    void* prop = rope::from_handle(spear.prop);
    if (!prop) return;
    InputData none{};
    ask(prop, PROP_OFF, &none);
    ask(prop, SET_PARENT, static_cast<void*>(nullptr), -1, -1);
}

// --- The void: a player runs to the marked portal while the rest is dragged ---

const char* best_mode(void* self) {  // 180bdb200
    const int life = hidden(self, HEALTH), most = hidden(self, MAX_HEALTH);
    return life > 0 && most > 0 && static_cast<float>(life) / static_cast<float>(most) >= LAST_LIFE ? MODE_1 : MODE_2;
}
void show_normal(Boss* self, int portal) { touch(self, self->normal[portal & 3]); }
void forget_portal(Boss* self) {
    if (self->portal == -1) return;
    show_normal(self, self->portal);
    self->portal = -1;
}
void end_vacuum(Boss* self) {  // 180bdd890
    forget_portal(self);
    close_runs(self);
    touch(self, self->plane_off);
    self->vacuum = false;
    self->chased = NOBODY;
}
void reached(Boss* self) {  // 180bdd5c0
    if (server_4002e740(self, nullptr, COND_FAIL) && !server_4002e740(self, nullptr, COND_SUCCESS)) {
        server_4002e6e0(self, nullptr, COND_SUCCESS);
        server_4002e820(self, nullptr, COND_FAIL);
        complete_task(self);
        server_4035faa0(-1, "vacuum_success");
        if (void* player = rope::from_handle(self->chased)) {
            server_4035faa0(server_40537ed0(player, nullptr), "vacuum_success_individual");
            self->chased = NOBODY;
        }
    }
    forget_portal(self);
    close_runs(self);
}
void watch_mode(Boss* self) {  // 180bdd550: the NA is told of each change
    void* mode = server_403a5860(self, nullptr);
    if (mode == self->mode) return;
    self->mode = mode;
    if (mode && mode == server_403cebc0(self, nullptr, VACUUM_MODE)) self->vacuum = true;
    else if (self->vacuum) end_vacuum(self);
}
void leave_vacuum(Boss* self) {
    ask(self, CHANGE_MODE, best_mode(self));
    end_vacuum(self);
}
void find_chased(Boss* self) {
    void* portal = self->portal == -1 ? nullptr : rope::from_handle(self->run[self->portal]);
    if (!portal) return;
    const Vector to = rope::origin(portal);
    void* nearest = nullptr;
    float best = 0;
    for (int i = 1; i <= most_players(); ++i) {
        void* player = player_at(i);
        if (!player || is_dead(player)) continue;
        const float distance = rope::length(rope::flat(rope::origin(player) - to));
        if (!nearest || distance < best) nearest = player, best = distance;
    }
    if (!nearest) return;
    self->chased = rope::handle_of(nearest);
    ask(self, SET_ENEMY, nearest, true);
}
void show_chased(Boss* self, const anim_event::Words& words) {
    void* player = rope::from_handle(self->chased);
    if (!player || is_dead(player)) {
        self->chased = NOBODY;
        return;
    }
    server_400d26d0(player, 1, words.count() == 1 ? words.text(0) : CHASED_EFFECT, "", "");
}

// --- What she calls ---

int number_after(const char* text, const char* start) {
    while (*start && *text == *start) ++text, ++start;
    if (*start || *text < '0' || *text > '9') return -1;
    int number = 0;
    for (; *text >= '0' && *text <= '9'; ++text) number = number * 10 + (*text - '0');
    return number;
}
// 180bddb30: the makers of the battle give the thirteen monsters once, hidden until she calls each.
void make_summons(Boss* self) {
    constexpr unsigned NAME_OF_ENTITY = 0xc0;
    for (unsigned& summon : self->summons) summon = NOBODY;
    for (void* maker = nullptr; (maker = server_40151b20(data_40cb3740, nullptr, maker, "npc_template_maker")) != nullptr;) {
        const char* name = field<const char*>(maker, NAME_OF_ENTITY);
        const int which = name ? number_after(name, MAKER) : -1;
        if (which < 0 || which >= SUMMONS) continue;
        InputData none{};
        server_401d87e0(maker, nullptr, &none);
        for (void* made = nullptr; (made = server_40151b20(data_40cb3740, nullptr, made, "npc_aessidhe_summon")) != nullptr;) {
            if (rope::from_handle(field<unsigned>(made, OWNER)) != maker) continue;  // A maker owns what it makes
            self->summons[which] = rope::handle_of(made);
            remember_place(static_cast<Summon*>(made));
            break;
        }
    }
}

// --- Behaviour ---

void __fastcall on_event(Boss* self, void*, const anim_event::Event* event) {  // 180bdb330
    const int id = event->id;
    bool ours = false;
    for (const Number& known : EVENTS) ours = ours || *known.id == id;
    if (!ours) return server_403d7a90(self, nullptr, event);
    const anim_event::Words words(event->options);
    if (id == on_create) {
        create_spear(self, words);
    } else if (id == on_attack) {
        const Spear* spear = words.count() == 2 ? spear_of(self, words.text(0)) : nullptr;
        if (spear) move_spear(*spear, words.text(1));
    } else if (id == on_attack_all) {
        for (int i = 0; words.count() && i < self->spear_count; ++i) move_spear(self->spears[i], words.text(0));
    } else if (id == on_remove) {
        const Spear* spear = words.count() == 1 ? spear_of(self, words.text(0)) : nullptr;
        if (spear) put_away(*spear);
    } else if (id == on_remove_all) {
        for (int i = 0; i < self->spear_count; ++i) put_away(self->spears[i]);
    } else if (id == on_fire) {
        fire(&self->beams, words);
    } else if (id == on_fire_end) {
        stop(&self->beams);
    } else if (id == on_summon) {
        if (!words.count()) return;
        const int which = words.integer(0);
        auto* summon = static_cast<Summon*>(rope::from_handle(self->summons[which < 0 ? 0 : which >= SUMMONS ? SUMMONS - 1 : which]));
        if (summon) appear(summon);
    } else if (id == on_storm) {
        start(&self->storm, self, words);
    } else if (id == on_storm_end) {
        stop(&self->storm);
    } else if (id == on_warning || id == on_normal) {
        if (words.count() != 1) return;
        const bool marked = !server_40994755(words.text(0), TARGET_PORTAL);
        if (marked && self->portal == -1) return;
        const int portal = (marked ? self->portal : words.integer(0)) & 3;
        if (id == on_warning) return touch(self, self->warning[portal]);
        show_normal(self, portal);
        if (marked) self->portal = -1;
    } else if (id == on_find) {
        find_chased(self);
    } else if (id == on_show) {
        show_chased(self, words);
    } else if (id == on_fail) {
        server_4002e6e0(self, nullptr, COND_FAIL);
    } else if (id == on_vacuum) {
        self->portal = any_of(PORTALS);
        if (void* trigger = rope::from_handle(self->run[self->portal])) ask(trigger, TRIGGER_ENABLE);
    } else if (id == on_plane) {
        touch(self, self->plane_on);
    } else if (id == on_hooks) {
        touch(self, self->hook_up);
    } else if (id == on_hooks_end) {
        touch(self, self->hook_down);
    } else if (id == on_clips) {
        touch(self, self->wall_on);
    } else if (id == on_clips_end) {
        touch(self, self->wall_off);
    } else if (id == on_block) {
        server_400380e0(self, nullptr, BLOCKS_SLIDE);
    } else if (id == on_block_end) {
        server_40038130(self, nullptr, BLOCKS_SLIDE);
    }
}

void __fastcall think(Boss* self, void*) {  // 180bdd300
    server_403c1040(self, nullptr);
    watch_mode(self);
    pull(&self->storm);
    trace(&self->beams);
    Vector floor;
    if (server_403a6830(self, nullptr, &floor)->z - rope::origin(self).z <= FELL) return;
    server_403d4170(self, nullptr, &floor, false, true);
    server_402fb650(self, FLOOR_MASK);
    server_403a6830(self, nullptr, &floor);
    floor.z = rope::origin(self).z;
    field<Vector>(self, LAST_POSITION) = floor;
}

int __fastcall select_schedule(Boss* self, void*) {  // 180bde560
    for (int i = 0; i < 2; ++i) {
        if (!server_4002e740(self, nullptr, COND_SUCCESS + i)) continue;
        server_4002e820(self, nullptr, COND_SUCCESS + i);
        const bool struck = server_40654540(self->base + WEAK_POINTS, nullptr) || server_4002e740(self, nullptr, COND_DUEL) || server_4002e740(self, nullptr, COND_DUEL_LOSS);
        if (!struck) return VACUUM_SUCCESS + i;
    }
    return Loss::select(self);
}

void play_or_fail(void* self, int activity, const char* why) {
    if (ask<int>(self, SELECT_SEQUENCE, activity) != -1) server_40029f70(self, nullptr, activity);
    else ask(self, TASK_FAILED, why);
}
void __fastcall start_task(Boss* self, void*, const int* task) {  // 180bdec70
    switch (*task) {
        case FORCE_FLINCH:
            server_403cc780(self, nullptr, task);
            if (self->vacuum) leave_vacuum(self);
            return;
        case DO_SUCCESS:
        case DO_FAIL:
            ask(self, CHANGE_MODE, best_mode(self));
            self->chased = NOBODY;
            return *task == DO_SUCCESS ? play_or_fail(self, act_success, "could not found ACT_AESSIDHE_VACUUM_SUCCESS\n!")
                                       : play_or_fail(self, act_fail, "could not found ACT_AESSIDHE_VACUUM_FAIL\n!");
        case DO_FAIL_EMPTY:
            return play_or_fail(self, act_fail_empty, "could not found ACT_AESSIDHE_VACUUM_FAIL_EMPTY\n!");
        case DO_TELEPORT:
            touch(self, self->plane_off);
            return play_or_fail(self, act_teleport, "could not found ACT_AESSIDHE_ATTACK_TELEPORT_1\n!");
        default:
            return server_403cc780(self, nullptr, task);
    }
}

void __fastcall run_task(Boss* self, void*, const int* task) {  // 180bde3d0
    switch (*task) {
        case PLAY_CUSTOM_ACTIVITY:
            server_403d43c0(self, nullptr, task);
            // She wins the duel: the void takes the players.
            if (ask<bool>(self, IS_ACTIVITY_FINISHED) && field<int>(self, ACTIVITY) == data_40e061e8) server_4002e6e0(self, nullptr, COND_FAIL);
            return;
        case DO_SUCCESS:
        case DO_TELEPORT:
            ask(self, AUTO_MOVEMENT, 0, 0);
            if (!ask<bool>(self, IS_ACTIVITY_FINISHED)) return;
            complete_task(self);
            return leave_vacuum(self);
        case DO_FAIL:
        case DO_FAIL_EMPTY:
            ask(self, AUTO_MOVEMENT, 0, 0);
            if (ask<bool>(self, IS_ACTIVITY_FINISHED)) complete_task(self);
            return;
        default:
            return server_403d43c0(self, nullptr, task);
    }
}

void __fastcall change_mode(Boss* self, void*, const char* mode) {
    server_403cee00(self, nullptr, mode);
    watch_mode(self);
}

void __fastcall set_enemy(Boss* self, void*, void* enemy, bool remember) {  // The one who runs to the portal, while there is one
    void* chased = self->vacuum ? rope::from_handle(self->chased) : nullptr;
    if (chased && !is_dead(chased)) enemy = chased;
    server_403c6680(self, nullptr, enemy, remember);
}

void __fastcall hit_someone(Boss* self, void*, void* action, void* victim) {  // 180bdd4c0
    server_403a4440(self, nullptr, action, victim);
    void* capture = field<void*>(self, SNATCH);
    if (!victim || !rope::is_player(victim) || !capture) return;
    const char* name = server_408bcca0(static_cast<unsigned char*>(action) + DAMAGE_ACTION, nullptr);
    if (server_4065c440(capture, nullptr, name)) ask<bool>(capture, SNATCH_TAKE, victim, "ValveBiped.Bip01", "snatch");
}

void __fastcall before_chase(Boss* self, void*, void* what) {
    server_40842200(self, nullptr, what);
    server_4002e820(self, nullptr, COND_FAIL);
}

void remove_spears(Boss* self) {
    for (int i = 0; i < self->spear_count; ++i)
        if (void* prop = rope::from_handle(self->spears[i].prop)) server_402f9b60(prop);
    self->spear_count = 0;
}
void __fastcall killed(Boss* self, void*, void* damage) {  // 180bdab90
    stop(&self->beams);
    remove_spears(self);
    server_403e0680(self, nullptr, damage);
}

void end_wide_attacks(void* self) {
    constexpr unsigned ENTRIES = 4, ENTRY = 0x1c, ATTACK = 0x18;
    void* attacks = field<void*>(self, WIDE_ATTACKS);
    if (!attacks) return;
    for (unsigned short at = server_405f95c0(attacks, nullptr); at != 0xffff; at = server_405f96a0(attacks, nullptr, at))
        if (void* attack = field<void*>(field<void*>(attacks, ENTRIES), at * ENTRY + ATTACK)) ask(attack, WIDE_END, -1);
}
void __fastcall duel_place(Boss* self, void*, Vector* position, Vector* angles, const Vector* player) {  // 180bdaf20
    const Vector way = rope::unit(rope::flat(*player));  // Seen from the middle of the arena
    const Vector right = rope::unit(Vector{way.y, -way.x, 0}), still{};
    Vector offset, turned;
    server_40654120(self->base + WEAK_POINTS, nullptr, &offset);
    server_408efad0(&way, &turned);
    const Vector to = *player - way * (offset.x + DUEL_DISTANCE);
    ask(self, TELEPORT, &to, static_cast<const Vector*>(&turned), &still);
    *position = rope::origin(self) + way * offset.x + right * offset.y + Vector{0, 0, offset.z};
    const Vector back = way * -1.0f;
    server_408efad0(&back, angles);
    angles->x = angles->z = 0;
}
void __fastcall duel_begin(Boss* self, void*) {
    server_4002e820(self, nullptr, COND_FAIL);
    server_4002e820(self, nullptr, COND_SUCCESS);
    touch(self, self->plane_off);
    server_403baae0(self, nullptr);
}
void __fastcall duel_end(Boss* self, void*, bool won) {  // 180bdaad0
    if (server_40654540(self->base + WEAK_POINTS, nullptr) && self->vacuum) {
        end_wide_attacks(self);
        leave_vacuum(self);
        touch(self, self->hook_down);
    }
    server_403bab10(self, nullptr, won);
}

// --- Capture ---

bool __fastcall take(void* self, void*, void* player, const char* bone, const char* attachment) {  // 180bdeea0
    void* owner = rope::from_handle(field<unsigned>(self, 4));
    if (owner && !server_400fd1b0(owner, nullptr)) return false;
    return server_4065c4a0(self, nullptr, player, bone, attachment);
}
bool __fastcall hold(void* self, void*, void* player, const char* bone, const char* attachment) {  // 180bda030: by a bone of the player
    void* owner = rope::from_handle(field<unsigned>(self, 4));
    if (!owner || !player || !field<void*>(player, SNATCH) || !attachment) return false;
    const int at = server_400d44a0(owner, nullptr, attachment);
    if (at <= 0) return false;
    Vector held{}, angles{}, position, unused;
    if (bone && *bone) server_400d3cc0(player, nullptr, server_400d3ca0(player, nullptr, bone), &held, &angles);
    server_400cfce0(owner, nullptr, at, &position, &unused);
    if (held.x != 0 || held.y != 0 || held.z != 0) position = position + (rope::origin(player) - held);
    server_4010d170(player, nullptr, &position);
    server_4010d210(player, nullptr, &angles);
    ask(player, SET_PARENT, owner, at, -1);
    return true;
}

// --- The object ---

const char* __cdecl class_name() { return CLASS; }
int __cdecl class_id() { return 0x77; }

SERVER(403d2de0, void, __fastcall, (void* self, void*));  // CHeroes_AI_BaseActor: precache
void __fastcall precache(Boss* self, void*) {
    for (const char* model : MODELS) server_40114940(model, false);
    server_403d2de0(self, nullptr);
}

void __fastcall spawn(Boss* self, void*) {  // 180bde710
    server_400380e0(self, nullptr, SPAWN_FLAG);
    server_403e1db0(self, nullptr);
    ask(self, 449);
    make(&self->beams, self, BOSS_BEAMS, 0);
    make_summons(self);
    char names[][28] = {"trig_potal_warning_a_1", "trig_potal_normal_a_1", "trig_vacuum_run_success_a"};
    constexpr int LETTER[] = {19, 18, 24};
    for (int i = 0; i < PORTALS; ++i) {
        for (int n = 0; n < 3; ++n) names[n][LETTER[n]] = static_cast<char>('a' + i);
        self->warning[i] = handle_named(names[0]);
        self->normal[i] = handle_named(names[1]);
        self->run[i] = handle_named(names[2]);
    }
    self->hook_up = handle_named("trig_hook_up"), self->hook_down = handle_named("trig_hook_down");
    self->wall_on = handle_named("trig_npc_wall_on"), self->wall_off = handle_named("trig_npc_wall_off");
    self->plane_on = handle_named("trig_potal_plane_a_on"), self->plane_off = handle_named("trig_potal_plane_a_off");
    clear(&self->storm);
    void* capture = server_401d3890(SNATCH_SIZE);
    if (capture) {
        server_4065d8b0(capture, nullptr, self, true, false);
        *static_cast<void**>(capture) = capture_table.pointer();
        server_4065c420(capture, nullptr, SNATCHES);
    }
    field<void*>(self, SNATCH) = capture;
}

void* __fastcall create(Factory*, void*, const char* name) {
    auto* self = static_cast<Boss*>(server_400ffe30(sizeof(Boss)));
    if (!self) return nullptr;
    server_40489760(self, nullptr);
    *reinterpret_cast<void**>(self) = table.pointer();
    mind.learn(SCHEDULES, TASKS, CONDITIONS, ACTIVITIES, EVENTS, TEXTS);
    self->spear_count = 0;
    self->beams = {};
    clear(&self->storm);
    for (int i = 0; i < PORTALS; ++i) self->warning[i] = self->normal[i] = self->run[i] = NOBODY;
    self->hook_up = self->hook_down = self->wall_on = self->wall_off = self->plane_on = self->plane_off = self->chased = NOBODY;
    self->portal = -1;
    self->vacuum = false;
    self->mode = nullptr;
    for (unsigned& summon : self->summons) summon = NOBODY;
    return finish(self, name);
}
int __fastcall size(Factory*, void*) { return sizeof(Boss); }

SERVER(40489830, void*, __fastcall, (void* self, void*, int flags));  // CNPC_NormalMonster: destructor
void* __fastcall destroy(Boss* self, void*, int flags) {
    stop(&self->storm);
    remove_spears(self);
    free(&self->beams);
    return server_40489830(self, nullptr, flags);
}

void* const factory_table[] = {reinterpret_cast<void*>(create), reinterpret_cast<void*>(server_40271a10), reinterpret_cast<void*>(size)};
Factory factory = {factory_table};

void __cdecl notify_enter_portal() {  // 180bdf3a0: the trigger of the marked portal says someone arrived
    for (void* one = nullptr; (one = server_40151b20(data_40cb3740, nullptr, one, NAME_OF_NPC)) != nullptr;)
        if (*static_cast<void**>(one) == table.pointer()) return reached(static_cast<Boss*>(one));
}
}  // namespace

SERVER(40a04fe0, void, __cdecl, (void));
SLOT(40a3a364, void, __cdecl, (void)) {
    server_40a04fe0();
    table.copy(&data_40b63e7c);
    table.set(DESTRUCTOR, destroy);
    table.set(CLASS_NAME, class_name);
    table.set(SPAWN, spawn);
    table.set(PRECACHE, precache);
    table.set(CLASS_ID, class_id);
    table.set(HIT_SOMEONE, hit_someone);
    table.set(KILLED, killed);
    table.set(ANIM_EVENT, on_event);
    table.set(BEFORE_CHASE, before_chase);
    table.set(THINK, think);
    table.set(SELECT_SCHEDULE, select_schedule);
    table.set(START_TASK, start_task);
    table.set(RUN_TASK, run_task);
    table.set(SET_ENEMY, set_enemy);
    table.set(CHANGE_MODE, change_mode);
    table.set(DUEL_PLACE, duel_place);
    table.set(DUEL_BEGIN, duel_begin);
    table.set(DUEL_END, duel_end);
    table.set(INTERRUPTS, Loss::interrupts);
    Loss::put(table);
    MindSlots<mind>::put(table);
    capture_table.copy(&data_40bd92ac);
    capture_table.set(SNATCH_TAKE, take);
    capture_table.set(SNATCH_HOLD, hold);
    take_factory(&factory, NAME_OF_NPC);
    server_408bc430(&command, nullptr, "aessidhe_notify_enter_portal", reinterpret_cast<void*>(notify_enter_portal), "", 0, nullptr);
}
