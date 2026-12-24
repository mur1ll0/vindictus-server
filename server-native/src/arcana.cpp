// CNPC_Arcana of the NA server (180817050 to 18081b0f0). It guards its front, slows down with each blow that lands, takes a
// player into itself behind a wall (npc_soul_absorb) and shoots from afar at players who can only kick.
#include "../include/arcana.h"
#include "../include/duel_loss.h"
#include "../../client-native/include/anim_events.h"

namespace {
using namespace entity;
using namespace npc;
using namespace arcana;

SERVER(4010ceb0, void, __fastcall, (void* entity, void*, const Vector* position));
SERVER(4010cfe0, void, __fastcall, (void* entity, void*, const Vector* angles));
SERVER(400d44a0, int, __fastcall, (void* entity, void*, const char* attachment));
SERVER(400cfce0, bool, __fastcall, (void* entity, void*, int attachment, Vector* position, Vector* angles));
SERVER(400d3430, int, __fastcall, (void* entity, void*, const char* sequence));
SERVER(400e2440, void, __fastcall, (void* entity, void*, int group, int value));  // Part of the body it shows
SERVER(408efad0, void, __cdecl, (const Vector* direction, Vector* angles));
SERVER(408ef820, void, __cdecl, (const Vector* angles, Vector* forward, Vector* right, Vector* up));
SERVER(408efc00, void, __cdecl, (const Vector* forward, const Vector* up, Vector* angles));
SERVER(4002ba90, void, __fastcall, (void* rate, void*, const float* value));      // Networked playback rate
SERVER(40654540, bool, __fastcall, (void* weak_points, void*));                   // Breaking one of them
SERVER(4035faa0, void, __cdecl, (int player, const char* what));                  // Tells the mission something was done
SERVER(40537ed0, int, __fastcall, (void* player, void*));                         // Number of the player in the battle
SERVER(405380a0, void*, __fastcall, (void* player, void*));                       // State of the actions
SERVER(407ec1d0, int, __fastcall, (void* state, void*, const char* action));
SERVER(405511d0, void, __fastcall, (void* player, void*, bool on));               // The player does not answer to the keys
SERVER(400fd1b0, void*, __fastcall, (void* player, void*));                       // Weapon
SERVER(4053a1d0, void*, __fastcall, (void* player, void*));                       // Secondary weapon
SERVER(4059d600, void, __fastcall, (void* weapon, void*, bool on));
SERVER(407fc380, void*, __cdecl, (void* player, const char* action));
SERVER(407f9380, const char*, __fastcall, (void* action, void*));
SERVER(407fa670, void*, __fastcall, (void* action, void*, int index));
SERVER(408bcca0, const char*, __fastcall, (void* text, void*));
SERVER(402cabd0, void*, __fastcall, (void* damage, void*));
SERVER(402cac40, void*, __fastcall, (void* damage, void*, void* by, void* from, float amount, int type));
SERVER(400383c0, void*, __fastcall, (void* damage, void*, const void* other));
SERVER(402c98b0, void, __fastcall, (void* damage, void*, const char* attack));
SERVER(4003d580, void, __fastcall, (void* damage, void*));
SERVER(4010ff30, void, __fastcall, (void* target, void*, void* damage));
SERVER(403deb40, int, __fastcall, (void* self, void*, void* damage));             // CHeroes_AI_BaseActor: alive, takes damage
SERVER(403b8f50, void, __fastcall, (void* self, void*, bool on));                 // Hides
SERVER(403baa10, void, __fastcall, (void* self, void*));                          // Took a player
SERVER(403ba0d0, void, __fastcall, (void* self, void*));                          // A weak point broke
SERVER(403b98d0, void, __fastcall, (void* self, void*, void* effects, int index));
SERVER(405334c0, void, __fastcall, (void* player, void*, int what, void* by, void* target, int));
SERVER(403ad4f0, bool, __fastcall, (void* self, void*));                          // Something stands on its place
SERVER(40152b00, void*, __fastcall, (void* list, void*, void* after, const char* name, void*, void*, void*));  // By class name
SERVER(401d3890, void*, __cdecl, (unsigned bytes));
SERVER(4065d8b0, void*, __fastcall, (void* self, void*, void* owner, bool, bool));  // SnatchControllerNPC: constructor
SERVER_DATA(40bd92ac, void*);           // Its virtual table
SERVER_DATA(40cb3740, unsigned char*);  // List of entities
SERVER_DATA(40f85c68, Vector);          // Zero
SERVER_DATA(40f85c74, Vector);          // No turn
// Projectiles
SERVER(405e8920, void*, __fastcall, (void* pool, void*, const char* name, void* from, const Vector* place, const Vector* angles, int, int));  // One not in use
SERVER(405e82d0, void*, __cdecl, (const char* name, const Vector* place, const Vector* angles, void* from, const char* action, int, int, int, int, int));
SERVER(405dcad0, int, __fastcall, (void* pool, void*, void* projectile));
SERVER(405cdc50, void, __cdecl, (void* projectile, Vector way, Vector turn));     // Throws it
SERVER(4071ab80, const char*, __fastcall, (void* self, void*));                   // Action running

constexpr const char* CLASS = "CNPC_Arcana";
constexpr const char* NAME = "npc_arcana";
constexpr const char* HOLD = "absorb_player";
constexpr const char* INFIGHTER = "infighter_player";
constexpr int CLASS_ID = 0x79, SNATCH_SLOTS = 26, SNATCH_NAME = 0, SNATCH_DELETE = 1, SNATCH_TAKE = 2, SNATCH_END = 17, SNATCH_ACTION = 18, SNATCH_SIZE = 100;
constexpr int ID = 58, HIT_SOMEONE = 70, FORWARD = 156, PRECACHE_STATUS = 230, PROJECTILE_EVENT = 240, FOLLOW = 315, AIM_AT = 317, TARGET_OF = 318, WEAPON_VISIBLE = 340,
              DAMAGE_ALIVE = 347, TAKEN = 437, LET_GO = 438, PLAY_SEQUENCE = 770, PLACE_TAKEN = 821, WEAK_POINT_BROKEN = 828, ENEMY = 115;
constexpr unsigned PLAYBACK_RATE = 0x434, WEAK_POINTS = 0x1e18, PROJECTILES = 0xc0c, FLAGS = 0xb4;
constexpr int NO_SEQUENCE = 0x13, NO_TARGET = 1;  // Why a task fails
constexpr Vector SHOOTING_PLACE = {-10.0f, 1.8125f, -31.96875f}, SHOOTING_ANGLES = {0, 172, 0}, ABSORB_PLACE = {90, 90, 0};

constexpr Named SCHEDULES[] = {{"SCHED_ARCANA_ABSORB_MODE", ABSORB_MODE}, {"SCHED_ARCANA_DUEL_LOSE_DAMAGE", DUEL_LOSS}};
constexpr Named TASKS[] = {{"TASK_ARCANA_ABSORB_BEGIN", ABSORB_BEGIN}, {"TASK_ARCANA_ABSORB_DURING", ABSORB_DURING}, {"TASK_ARCANA_ABSORB_END", ABSORB_END},
                           {"TASK_ARCANA_DUEL_LOSE_DAMAGE", DO_DUEL_LOSS}};
constexpr Named CONDITIONS[] = {{"COND_ARCANA_ABSORB_MODE", COND_ABSORB_MODE}, {"COND_ARCANA_DUEL_LOSE_DAMAGE", COND_DUEL_LOSS}};

int act_begin, act_during, act_end, act_end_fail, act_weak_broken, act_shooting_clear;
constexpr Number ACTIVITIES[] = {
    {"ACT_ARCANA_ABSORB_BEGIN", &act_begin}, {"ACT_ARCANA_ABSORB_DURING", &act_during}, {"ACT_ARCANA_ABSORB_END", &act_end},
    {"ACT_ARCANA_ABSORB_END_FAIL", &act_end_fail}, {"ACT_ARCANA_WEAK_BROKEN", &act_weak_broken}, {"ACT_ARCANA_SHOOTING_CLEAR", &act_shooting_clear},
};

int on_hitslow_start, on_hitslow_end, on_shooting_start, on_shooting_begin, on_shooting_end, on_guard_start, on_guard_end, on_camera_move, on_camera_end,
    on_absorb_mode, on_minigame_fail, on_look, on_stop_look, on_motion, on_minigame_start, on_wall_info, on_wall_create, on_kick_info, on_target_change,
    on_infighter_info, on_break_start, on_break_end;
constexpr Number EVENTS[] = {
    {"AE_ARCANA_HITSLOW_START", &on_hitslow_start}, {"AE_ARCANA_HITSLOW_END", &on_hitslow_end}, {"AE_ARCANA_SHOOTING_START", &on_shooting_start},
    {"AE_ARCANA_SHOOTING_BEGIN", &on_shooting_begin}, {"AE_ARCANA_SHOOTING_END", &on_shooting_end}, {"AE_ARCANA_GUARD_START", &on_guard_start},
    {"AE_ARCANA_GUARD_END", &on_guard_end}, {"AE_ARCANA_SHOOTING_CAMERA_MOVE", &on_camera_move}, {"AE_ARCANA_SHOOTING_CAMERA_END", &on_camera_end},
    {"AE_ARCANA_ABSORB_MODE", &on_absorb_mode}, {"AE_ARCANA_MINIGAME_FAIL", &on_minigame_fail}, {"AE_ARCANA_START_LOOKAT_TARGET", &on_look},
    {"AE_ARCANA_STOP_LOOKAT_TARGET", &on_stop_look}, {"AE_ARCANA_ABSORB_TARGET_SNATCH_MOTION", &on_motion}, {"AE_ARCANA_ABSORB_MINIGAME_START", &on_minigame_start},
    {"AE_ARCANA_ABSORB_WALL_INFO", &on_wall_info}, {"AE_ARCANA_ABSORB_WALL_CREATE", &on_wall_create}, {"AE_ARCANA_SHOOTING_KICK_INFO", &on_kick_info},
    {"AE_ARCANA_SHOOTING_TARGET_CHANGE", &on_target_change}, {"AE_ARCANA_INFIGHTER_INFO", &on_infighter_info}, {"AE_ARCANA_INFIGHTER_BREAK_START", &on_break_start},
    {"AE_ARCANA_INFIGHTER_BREAK_END", &on_break_end},
};

constexpr const char* TEXTS[] = {
    "\n\tSchedule\n\t\tSCHED_ARCANA_ABSORB_MODE\tTasks\t\tTASK_ARCANA_ABSORB_BEGIN\t\t\t0\t\tTASK_ARCANA_ABSORB_DURING\t\t\t0\t\tTASK_ARCANA_ABSORB_END\t\t\t\t0\tInterrupts\n",
    "\n\tSchedule\n\t\tSCHED_ARCANA_DUEL_LOSE_DAMAGE\tTasks\t\tTASK_ARCANA_DUEL_LOSE_DAMAGE\t\t0\tInterrupts\t\tCOND_HEROES_FORCE_FLINCH\n",
};

using Loss = npc::DuelLoss<COND_DUEL_LOSS, DUEL_LOSS, DO_DUEL_LOSS>;
Mind mind(CLASS);
Table<SLOTS> table;
Table<SNATCH_SLOTS> capture_table;
NetworkClass network;

void* held(Arcana* self) { return rope::from_handle(self->held); }
Wall* wall(Arcana* self) { return static_cast<Wall*>(rope::from_handle(self->wall)); }
void order_server(const char* text) { ask(data_40d6ee50, SERVER_COMMAND, text); }
int engine_index(void* entity) { return ask<int>(data_40d6ee50, INDEX_OF_EDICT, field<void*>(entity, EDICT)); }
bool contains(const char* text, const char* part) {
    for (; *text; ++text) {
        int i = 0;
        while (part[i] && text[i] == part[i]) ++i;
        if (!part[i]) return true;
    }
    return false;
}

int players() {  // 180817e00
    int count = 0;
    for (int i = 1; i <= most_players(); ++i) count += player_at(i) != nullptr;
    return count;
}

// The number of the list for as many players as there are, or that many times `each`.
int by_players(const anim_event::Words& words, int first, int each) {
    const int count = players();
    return count >= 1 && count <= 4 ? words.integer(first + count - 1) : count * each;
}

void set_rate(Arcana* self, float rate);

// --- Capture ---

const char* __cdecl capture_name() { return "SnatchControllerArcana"; }
const char* __cdecl capture_action() { return "TakeSnatchArcana"; }

void end_capture(Arcana* self) {
    if (void* capture = field<void*>(self, SNATCH)) ask(capture, SNATCH_END);
}

bool hold_place(Arcana* self, Vector* at) {
    Vector angles;
    const int attachment = server_400d44a0(self, nullptr, HOLD);
    return attachment > 0 && server_400cfce0(self, nullptr, attachment, at, &angles);
}

void start_minigame(Arcana* self) {  // 1808194b0
    void* player = held(self);
    if (!player) return;
    if (Wall* w = wall(self)) w->vulnerable = true;
    self->minigame = true;
    server_405511d0(player, nullptr, true);
    rope::command(player, "cc_arcana_minigame_start; cc_pestis_minigame_ui 1;");
}

void end_minigame(Arcana* self) {  // 180819360
    self->minigame = false;
    if (Wall* w = wall(self)) w->vulnerable = false;
    void* player = held(self);
    if (!player) return;
    server_405511d0(player, nullptr, false);
    rope::command(player, "cc_arcana_minigame_end; cc_pestis_minigame_ui 0;");
}

void destroy_wall(Arcana* self) {  // 180817c60
    if (Wall* w = wall(self)) {
        alignas(8) unsigned char damage[DAMAGE_SIZE];
        server_402cabd0(damage, nullptr);
        ask(w, KILLED, static_cast<void*>(damage));
        server_4003d580(damage, nullptr);
    }
    self->wall = NOBODY;
}

void __fastcall taken(Arcana* self, void*) {  // 1808197b0
    constexpr unsigned HELD = 8, HELD_COUNT = 0x14;
    server_403baa10(self, nullptr);
    auto* capture = field<unsigned char*>(self, SNATCH);
    if (!capture || field<int>(capture, HELD_COUNT) < 1) return;
    void* player = rope::from_handle(*field<unsigned*>(capture, HELD));
    if (player && !rope::is_player(player)) player = nullptr;
    self->held = player ? rope::handle_of(player) : NOBODY;
    Vector at;
    if (!player || !hold_place(self, &at)) return;
    server_4010ceb0(player, nullptr, &at);
    if (void* weapon = server_400fd1b0(player, nullptr)) ask(weapon, WEAPON_VISIBLE, 0);
    if (void* weapon = server_4053a1d0(player, nullptr)) server_4059d600(weapon, nullptr, false);
}

void __fastcall let_go(Arcana* self, void*, bool) {  // 180819af0
    if (void* player = held(self)) {
        Vector at;
        if (!hold_place(self, &at)) return;
        server_4010ceb0(player, nullptr, &at);
        rope::command(player, "cc_camera_to_entity_attachment_off;");
        end_minigame(self);
        self->held = NOBODY;
    }
    destroy_wall(self);
}

void fail_minigame(Arcana* self) {
    void* player = held(self);
    if (!self->escaped && player) {
        alignas(8) unsigned char damage[DAMAGE_SIZE];
        server_402cabd0(damage, nullptr);
        field<unsigned>(damage, ATTACKER) = rope::handle_of(self);
        server_402c98b0(damage, nullptr, "Arcana_AbsorbMinigameFail");
        ask(player, KILLED, static_cast<void*>(damage));
        server_4003d580(damage, nullptr);
    }
    end_capture(self);
}

// --- Events of the animation ---

void look_at_boss(Arcana* self, const anim_event::Words& words) {
    void* player = held(self);
    if (words.count() < 3 || !player) return;
    tell(player, "cc_camera_to_entity_attachment_on %d %s %s;", engine_index(self), words.text(0), words.text(1));
    tell(player, "cc_camera_to_entity_attachment_fov %f;", static_cast<double>(words.number(2)));
}

void change_target(Arcana* self) {
    void* others[64];
    int count = 0;
    void* enemy = ask<void*>(self, ENEMY);
    for (int i = 1; i <= most_players() && count < 64; ++i) {
        void* player = player_at(i);
        if (player && !is_dead(player) && player != enemy) others[count++] = player;
    }
    if (count) ask(self, SET_ENEMY, others[any_of(count)], true);
}

void __fastcall on_event(Arcana* self, void*, const anim_event::Event* event) {  // 180817ea0
    const int id = event->id;
    const anim_event::Words words(event->options);
    if (id == on_hitslow_start) {
        if (words.count() == 2) self->hit_slow = true, self->slow_rate = words.number(0), self->slow_length = words.number(1);
    } else if (id == on_hitslow_end) {
        self->hit_slow = false, self->slow_rate = 0, self->slow_length = -1;
    } else if (id == on_shooting_start) {
        self->shooting = true;
        tell_all("cc_camera_to_entity_attachment_fov %f;", 75.0);
    } else if (id == on_shooting_begin) {
        order_server("arcana_shooting_mode 1;");
        self->kicks = 0;
        ask(self, TELEPORT, &SHOOTING_PLACE, &SHOOTING_ANGLES, static_cast<const Vector*>(nullptr));
    } else if (id == on_shooting_end) {
        order_server("arcana_shooting_mode 0;");
        self->shooting = false;
    } else if (id == on_guard_start) {
        self->guard = true;
        if (words.count() == 2) self->guard_angle = words.number(0), self->guard_sequence = server_400d3430(self, nullptr, words.text(1));
    } else if (id == on_guard_end) {
        self->guard = false;
    } else if (id == on_camera_move) {
        if (words.count() != 7) return;
        const auto n = [&words](int i) { return static_cast<double>(words.number(i)); };
        tell_all("move_point_fix_view_cam_on %f %f %f %f %f %f %f", n(0), n(1), n(2), n(3), n(4), n(5), n(6));
    } else if (id == on_camera_end) {
        tell_all("move_point_fix_view_cam_off 1");
    } else if (id == on_absorb_mode) {
        server_4002e6e0(self, nullptr, COND_ABSORB_MODE);
    } else if (id == on_minigame_fail) {
        fail_minigame(self);
    } else if (id == on_look) {
        look_at_boss(self, words);
    } else if (id == on_stop_look) {
        if (void* player = held(self)) rope::command(player, "cc_camera_to_entity_attachment_off;");
    } else if (id == on_motion) {
        void* player = words.count() ? held(self) : nullptr;
        void* state = player ? server_405380a0(player, nullptr) : nullptr;
        if (state) server_407ec1d0(state, nullptr, words.text(0));
    } else if (id == on_minigame_start) {
        start_minigame(self);
    } else if (id == on_wall_info) {
        if (words.count() < 5) return;
        self->others_for_one = words.integer(0);
        self->hits_needed = by_players(words, 1, 10);
    } else if (id == on_wall_create) {
        if (!wall(self) && self->hits_needed) {
            Wall* made = create_wall(self);
            self->wall = made ? rope::handle_of(made) : NOBODY;
        }
    } else if (id == on_kick_info) {
        if (words.count() >= 4) self->kicks_needed = by_players(words, 0, 5);
    } else if (id == on_target_change) {
        change_target(self);
    } else if (id == on_infighter_info) {
        const int count = players();
        if (words.count() == 8 && count >= 1 && count <= 4) self->first_break = words.integer(2 * count - 2), self->second_break = words.integer(2 * count - 1);
    } else if (id == on_break_start || id == on_break_end) {
        self->infighter_break = id == on_break_start;
    } else {
        server_403d7a90(self, nullptr, event);
    }
}

// --- Blows ---

void guard_front(Arcana* self, void* attacker, unsigned char* damage) {
    constexpr float DEGREES = 57.295776f;
    Vector forward;
    ask(self, FORWARD, &forward, static_cast<Vector*>(nullptr), static_cast<Vector*>(nullptr));
    const float cosine = rope::dot(forward, rope::unit(rope::origin(attacker) - rope::origin(self)));
    if (self->guard_angle <= 0 || (self->guard_angle < 180.0f && cosine <= rope::cosine(self->guard_angle / DEGREES))) return;
    self->guard = false;
    field<float>(damage, AMOUNT) = 1.0f;
    field<float>(damage, FORCE) = 0;
    ask(self, PLAY_SEQUENCE, self->guard_sequence, true);
}

void count_kick(Arcana* self, void* player, void* damage) {
    const char* action = action_of(player, damage);
    if (!action || !contains(action, "kick") || !attack_of(player, damage) || ++self->kicks < self->kicks_needed) return;
    self->kicks = 0;
    self->shooting = false;
    ask(self, PLAY_ACTIVITY, act_shooting_clear, true);
    tell_all("move_point_fix_view_cam_off 1");
    server_4035faa0(-1, "arcana_kick_success");
}

int __fastcall take_damage(Arcana* self, void*, void* damage) {  // 18081a270
    alignas(8) unsigned char mine[DAMAGE_SIZE];
    server_400383c0(mine, nullptr, damage);
    void* attacker = rope::from_handle(field<unsigned>(damage, ATTACKER));
    if (self->guard && self->guard_sequence != -1 && attacker) guard_front(self, attacker, mine);
    if (self->shooting && attacker && rope::is_player(attacker)) count_kick(self, attacker, damage);
    const int taken = server_403deb40(self, nullptr, mine);
    server_4003d580(mine, nullptr);
    return taken;
}

void __fastcall hit_someone(Arcana* self, void*, void* damage, void* victim) {  // 180819660
    constexpr int CANNOT_TAKE = 0x8000000;
    if (self->hit_slow) {
        self->slow_since = now();
        set_rate(self, self->slow_rate);
    }
    if (!victim || !self->can_take || field<int>(damage, TYPE) & CANNOT_TAKE || held(self) || !rope::is_player(victim)) return;
    void* capture = field<void*>(self, SNATCH);
    if (!capture || !ask<bool>(capture, SNATCH_TAKE, victim, "ValveBiped.Bip01", HOLD)) return;
    self->can_take = false;
    field<float>(damage, AMOUNT) = 0;
}

void __fastcall think(Arcana* self, void*) {  // 180819600
    server_403c1040(self, nullptr);
    if (!self->hit_slow || self->slow_since <= 0 || self->slow_since + self->slow_length >= now()) return;
    self->slow_since = -1;
    set_rate(self, -1);
}

void __fastcall weak_point_broken(Arcana* self, void*) {  // 1808199c0: the second one does not count for the mission
    constexpr unsigned INDEX = 0x1bd4, EFFECT_COUNT = 0x1bc4, EFFECTS = 0x1be0, BREAKER = 0x1c0c, NO_BREAK = 1 << 17;
    constexpr struct { unsigned at; int stop; } HOLDS[] = {{0xbd8, 12}, {0xbdc, 14}, {0xbe0, 14}};
    const int index = field<int>(self, INDEX);
    if (index != 1) return server_403ba0d0(self, nullptr);
    if (field<unsigned>(self, FLAGS) & NO_BREAK) return;
    for (const auto& hold : HOLDS)
        if (void* controller = field<void*>(self, hold.at)) ask(controller, hold.stop);
    void* player = rope::from_handle(field<unsigned>(self, BREAKER));
    if (player && rope::is_player(player)) server_405334c0(player, nullptr, 0xe, player, self, 0);
    if (index < field<int>(self, EFFECT_COUNT)) server_403b98d0(self, nullptr, self->base + EFFECTS, index);
}

// --- Projectiles: one that ends tells it "name count cosine", and it throws others from there (180819c20) ---

void* new_projectile(Arcana* self, const char* name) {
    void* pool = self->base + PROJECTILES;
    if (void* idle = server_405e8920(pool, nullptr, name, self, &data_40f85c68, &data_40f85c74, 1, 0)) return idle;
    void* made = server_405e82d0(name, &data_40f85c68, &data_40f85c74, self, server_4071ab80(self, nullptr), 0, 0, 1, 0, 0);
    if (made) server_405dcad0(pool, nullptr, made);
    return made;
}

void __fastcall projectile_event(Arcana* self, void*, void* projectile, void* text, void*, void*, const Vector*) {
    constexpr int ANGLES = 19;
    constexpr float AWAY = 30.0f, HIGH = 80.0f;
    constexpr Vector UP = {0, 0, 1};
    if (!projectile) return;
    const anim_event::Words words(server_408bcca0(text, nullptr));
    if (words.count() < 3) return;
    const int count = words.integer(1);
    const auto shake = [] { return static_cast<float>(any_of(2001) - 1000) / 100.0f; };  // -10 to 10
    for (int i = 0; i < count; ++i) {
        void* thrown = new_projectile(self, words.text(0));
        if (!thrown) return;
        const Vector from = rope::origin(projectile);
        void* target = ask<void*>(projectile, TARGET_OF);
        Vector way, aim;
        if (i == count - 1) {  // The last one goes on, or to its target if it is in front.
            server_408ef820(ask<const Vector*>(projectile, ANGLES), &way, nullptr, nullptr);
            const Vector to_target = target ? rope::unit(rope::origin(target) - from) : way;
            if (rope::dot(way, to_target) >= words.number(2)) way = to_target;
            aim = from + way * AWAY;
            aim.z = from.z + HIGH;
        } else {
            const int spare = 360 % count;
            const Vector angles = {0, static_cast<float>(spare ? any_of(spare * 100 + 1) : 0) / 100.0f + static_cast<float>(i * (360 / count - 1)), 0};
            server_408ef820(&angles, &way, nullptr, nullptr);
            aim = from + way * (shake() + AWAY);
            aim.z = from.z + HIGH + shake();
        }
        ask(thrown, AIM_AT, aim);
        const Vector start = from + Vector{0, 0, AWAY};
        Vector angles;
        server_408efc00(&way, &UP, &angles);
        server_4010ceb0(thrown, nullptr, &start);
        server_4010cfe0(thrown, nullptr, &angles);
        server_405cdc50(thrown, Vector{}, Vector{});
        if (target) ask(thrown, FOLLOW, target, 0, Vector{});
    }
}

// --- Behaviour ---

int __fastcall select_schedule(Arcana* self, void*) {  // 18081a920
    if (!server_4002e740(self, nullptr, COND_ABSORB_MODE)) return Loss::select(self);
    server_4002e820(self, nullptr, COND_ABSORB_MODE);
    return ABSORB_MODE;
}

bool play(Arcana* self, int activity) {
    if (ask<int>(self, SELECT_SEQUENCE, activity) == -1) {
        ask(self, TASK_FAILED, NO_SEQUENCE);
        return false;
    }
    server_40029f70(self, nullptr, activity);
    return true;
}

void __fastcall start_task(Arcana* self, void*, const int* task) {  // 18081aee0
    if (*task == ABSORB_BEGIN) {
        self->held = self->wall = NOBODY;
        self->can_take = self->escaped = false;
        if (play(self, act_begin)) self->can_take = true;
    } else if (*task == ABSORB_DURING) {
        void* player = held(self);
        if (!player || is_dead(player)) return ask(self, TASK_FAILED, NO_TARGET);
        if (!play(self, act_during)) return;
        const Vector way = rope::unit(rope::flat(SHOOTING_PLACE - ABSORB_PLACE));
        Vector angles;
        server_408efad0(&way, &angles);
        ask(self, TELEPORT, &ABSORB_PLACE, static_cast<const Vector*>(&angles), static_cast<const Vector*>(nullptr));
    } else if (*task == ABSORB_END) {
        play(self, self->escaped ? act_end_fail : act_end);
    } else {
        server_403cc780(self, nullptr, task);
    }
}

void __fastcall run_task(Arcana* self, void*, const int* task) {  // 18081a700
    if (*task < ABSORB_BEGIN || *task > ABSORB_END) return server_403d43c0(self, nullptr, task);
    ask(self, AUTO_MOVEMENT, 0, 0);
    void* player = held(self);
    if (*task == ABSORB_BEGIN) {
        if (player && !is_dead(player)) return complete_task(self);
        if (!ask<bool>(self, IS_ACTIVITY_FINISHED)) return;
        self->can_take = false;
        return ask(self, TASK_FAILED, NO_TARGET);
    }
    if (*task == ABSORB_DURING) {
        if (!player) return ask(self, TASK_FAILED, NO_TARGET);
        Wall* w = wall(self);
        if (w && is_dead(w)) {
            server_4035faa0(server_40537ed0(player, nullptr), "arcana_escape_success");
            server_4035faa0(-1, "arcana_prison_success");
            self->escaped = true;
            end_capture(self);
            return complete_task(self);
        }
        if (!ask<bool>(self, IS_ACTIVITY_FINISHED)) return;
        end_minigame(self);
        return complete_task(self);
    }
    if (!ask<bool>(self, IS_ACTIVITY_FINISHED)) return;
    complete_task(self);
    end_minigame(self);
    destroy_wall(self);
    self->held = NOBODY;
}

void __fastcall task_failed(Arcana* self, void*, int why) {  // 18081b0f0
    if (server_4006fa50(self, nullptr, ABSORB_MODE, false)) {
        end_capture(self);
        server_403b8f50(self, nullptr, false);
    }
    server_403ac650(self, nullptr, why);
}

bool __fastcall place_taken(Arcana* self, void*) {  // 180817c20
    return !server_4006fa50(self, nullptr, ABSORB_MODE, false) && server_403ad4f0(self, nullptr);
}

const char* __cdecl class_name() { return CLASS; }
int __cdecl class_id() { return CLASS_ID; }
ServerClass* __cdecl server_class() { return &network.server; }  // 180817e80
DataMap* __cdecl data_map() { return &network.saved; }

void __fastcall spawn(Arcana* self, void*) {  // 18081a9a0
    server_403e1db0(self, nullptr);
    ask(self, 449);
    void* capture = server_401d3890(SNATCH_SIZE);
    if (capture) {
        server_4065d8b0(capture, nullptr, self, true, false);
        *static_cast<void**>(capture) = capture_table.pointer();
    }
    field<void*>(self, SNATCH) = capture;
    ask(self, PRECACHE_STATUS, INFIGHTER);
}

void* __fastcall destroy(Arcana* self, void*, int flags) {  // 1808177d0
    if (void* capture = field<void*>(self, SNATCH)) {
        ask(capture, SNATCH_DELETE, 1);
        field<void*>(self, SNATCH) = nullptr;
    }
    destroy_wall(self);
    return server_403e1200(self, nullptr, flags);
}

void* __fastcall create(Factory*, void*, const char* name) {
    auto* self = static_cast<Arcana*>(server_400ffe30(sizeof(Arcana)));
    if (!self) return nullptr;
    server_403dc340(self, nullptr);
    server_403cfb70();
    *reinterpret_cast<void**>(self) = table.pointer();
    mind.learn(SCHEDULES, TASKS, CONDITIONS, ACTIVITIES, EVENTS, TEXTS);
    self->hit_slow = self->guard = self->shooting = self->infighter_break = self->first_broken = self->second_broken = false;
    self->can_take = self->minigame = self->escaped = false;
    self->slow_rate = 0;
    self->slow_since = self->slow_length = -1;
    self->guard_angle = 90;
    self->guard_sequence = -1;
    self->first_break = self->second_break = self->breaks = self->kicks = 0;
    self->hits_needed = self->kicks_needed = 10;
    self->others_for_one = 1000;
    self->held = self->wall = NOBODY;
    self->rate = -1;
    return finish(self, name);
}
int __fastcall size(Factory*, void*) { return sizeof(Arcana); }

void* const factory_table[] = {reinterpret_cast<void*>(create), reinterpret_cast<void*>(server_40271a10), reinterpret_cast<void*>(size)};
Factory factory = {factory_table};
}  // namespace

bool arcana::is_arcana(void* entity) { return entity && *static_cast<void**>(entity) == table.pointer(); }

Arcana* arcana::first() {
    void* found = server_40152b00(data_40cb3740, nullptr, nullptr, NAME, nullptr, nullptr, nullptr);
    return is_arcana(found) ? static_cast<Arcana*>(found) : nullptr;
}

void arcana::target_bar(void* boss) { tell_all("cc_player_set_cur_targeting_boss %d", engine_index(boss)); }

void arcana::input(Arcana* self) {
    Wall* w = self->minigame ? wall(self) : nullptr;
    if (!w) return;
    void* player = held(self);
    alignas(8) unsigned char damage[DAMAGE_SIZE];
    server_402cac40(damage, nullptr, player, player, 1.0f, 0);
    server_4010ff30(w, nullptr, damage);
    server_4003d580(damage, nullptr);
}

void arcana::add_breaks(Arcana* self, int count) {
    constexpr int GROUP = 1;
    self->breaks += count;
    if (!self->first_broken && self->first_break <= self->breaks && self->breaks < self->second_break) {
        self->first_broken = true;
        server_400e2440(self, nullptr, GROUP, 1);
        ask(self, PLAY_ACTIVITY, act_weak_broken, true);
    } else if (!self->second_broken && self->second_break <= self->breaks) {
        self->second_broken = true;
        server_400e2440(self, nullptr, GROUP, 2);
        ask(self, PLAY_ACTIVITY, act_weak_broken, true);
        server_4035faa0(-1, "arcana_broken_success");
    }
}

const char* arcana::action_of(void* player, void* damage) {
    void* action = server_407fc380(player, server_408bcca0(static_cast<unsigned char*>(damage) + ACTION, nullptr));
    return action ? server_407f9380(action, nullptr) : nullptr;
}

void* arcana::attack_of(void* player, void* damage) {
    void* action = server_407fc380(player, server_408bcca0(static_cast<unsigned char*>(damage) + ACTION, nullptr));
    return action ? server_407fa670(action, nullptr, field<int>(damage, ATTACK)) : nullptr;
}

// The rate a boss asks for holds until it takes it back, except while a weak point breaks (NA 180598f30).
ORIGINAL(403b7e20, void, __fastcall, (void* self, void*));
REPLACE(403b7e20, void, __fastcall, (void* self, void*)) {
    if (!arcana::is_arcana(self) || static_cast<Arcana*>(self)->rate <= 0 || server_40654540(static_cast<unsigned char*>(self) + WEAK_POINTS, nullptr))
        return original_403b7e20(self, nullptr);
    server_4002ba90(static_cast<unsigned char*>(self) + PLAYBACK_RATE, nullptr, &static_cast<Arcana*>(self)->rate);
}
SERVER(403b7e20, void, __fastcall, (void* self, void*));
namespace {
void set_rate(Arcana* self, float rate) {  // 1805b2c30
    self->rate = rate;
    server_403b7e20(self, nullptr);
}
}  // namespace

// A weapon that breaks a weak point by itself; not this one while it shoots (NA 18081a990).
ORIGINAL(403abf40, void, __fastcall, (void* self, void*, int index));
REPLACE(403abf40, void, __fastcall, (void* self, void*, int index)) {
    if (!arcana::is_arcana(self) || !static_cast<Arcana*>(self)->shooting) original_403abf40(self, nullptr, index);
}

// Entry of the global constructors right after the one that adds npc_normal_monster.
SERVER(40a037f0, void, __cdecl, (void));
SLOT(40a3a0e4, void, __cdecl, (void)) {
    server_40a037f0();
    table.copy(&data_40b20b74);
    network.add(CLASS, "DT_NPC_ARCANA");
    table.set(SERVER_CLASS, server_class);
    table.set(NETWORK_NAME, class_name);
    table.set(DATA_MAP, data_map);
    table.set(DESTRUCTOR, destroy);
    table.set(CLASS_NAME, class_name);
    table.set(SPAWN, spawn);
    table.set(ID, class_id);
    table.set(HIT_SOMEONE, hit_someone);
    table.set(PROJECTILE_EVENT, projectile_event);
    table.set(ANIM_EVENT, on_event);
    table.set(DAMAGE_ALIVE, take_damage);
    table.set(TAKEN, taken);
    table.set(LET_GO, let_go);
    table.set(THINK, think);
    table.set(SELECT_SCHEDULE, select_schedule);
    table.set(START_TASK, start_task);
    table.set(RUN_TASK, run_task);
    table.set(TASK_FAILED, task_failed);
    table.set(PLACE_TAKEN, place_taken);
    table.set(WEAK_POINT_BROKEN, weak_point_broken);
    table.set(INTERRUPTS, Loss::interrupts);
    Loss::put(table);
    MindSlots<mind>::put(table);
    capture_table.copy(&data_40bd92ac);
    capture_table.set(SNATCH_NAME, capture_name);
    capture_table.set(SNATCH_ACTION, capture_action);
    take_factory(&factory, NAME);
    arcana::register_wall();
    arcana::register_effects();
}
