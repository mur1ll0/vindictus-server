// CNPC_Rupacitus of the NA server (180c2a490 to 180c30230): the boss of S3 EP9. On the ground he fights as the others do, and
// in a rage he only stops with javelins in the marked parts of the body; then he dives and swims (rupacitus_swim.cpp), and he
// drags the players into his mouth (rupacitus_pull.cpp).
#include "../include/rupacitus.h"
#include "../include/duel_loss.h"

namespace {
using namespace entity;
using namespace npc;
using namespace rupacitus;

SERVER(400380e0, void, __fastcall, (void* entity, void*, unsigned flag));         // Adds a spawn flag
SERVER(401178b0, void, __fastcall, (void* self, void*, int flags));               // Adds FL_*
SERVER(40117900, void, __fastcall, (void* self, void*, int flags));               // Removes them
SERVER(40026510, void, __fastcall, (void* self, void*, int kind));                // Navigation: on the ground or flying
SERVER(400243a0, void, __fastcall, (void* self, void*, int capability));          // Adds
SERVER(400243c0, void, __fastcall, (void* self, void*, int capability));          // Removes
SERVER(4010cb60, void, __fastcall, (void* self, void*, int type, int collide));   // Movement type
SERVER(40234710, void, __fastcall, (void* self, void*, void* ground));
SERVER(403b9de0, void, __fastcall, (void* self, void*, bool));
SERVER(403b9e50, void, __fastcall, (void* self, void*, bool));
SERVER(403b9d80, void, __fastcall, (void* self, void*, bool));
SERVER(4002ec50, void, __fastcall, (void* self, void*, int condition));           // Does not interrupt the schedule
SERVER(4003df70, void, __fastcall, (void* self, void*));                          // CAI_BaseNPC: gathers what he feels
SERVER(403cc0b0, void, __fastcall, (void* self, void*));                          // CHeroes_AI_BaseActor: the same
SERVER(403abee0, void*, __fastcall, (void* self, void*));                         // What his movement collides with
SERVER(403deb40, int, __fastcall, (void* self, void*, void* damage));             // Takes a blow
SERVER(403a4440, void, __fastcall, (void* self, void*, void* action, void* victim));  // Hit someone
SERVER(403baae0, void, __fastcall, (void* self, void*));                          // A duel of keys begins
SERVER(403a5860, void*, __fastcall, (void* self, void*));                         // Mode now
SERVER(403938c0, void, __fastcall, (void* mode, void*, const char* attack, float));
SERVER(403a5bc0, void, __fastcall, (void* self, void*, const Vector* to));        // Direction he wants
SERVER(40088d00, void, __fastcall, (void* navigator, void*, int activity));       // How he moves
SERVER(40080940, void, __fastcall, (void* motor, void*, float, float));
SERVER(4010a270, void, __fastcall, (void* entity, void*, const Vector* velocity));
SERVER(40118370, void, __fastcall, (void* entity, void*, int group));             // Collision group
SERVER(4065c440, bool, __fastcall, (void* capture, void*, const char* action));
SERVER(408bcca0, const char*, __fastcall, (void* text, void*));
SERVER(4038c130, void, __cdecl, (const char* text, const char* value, const char*, const char*));  // Over the heads of all
SERVER(402f9b60, void, __cdecl, (void* entity));                                  // Removes it
SERVER(402cacc0, void*, __fastcall, (void* damage, void*, void* by, void* from, float amount, int type, const char* attack, int));
SERVER(4003d580, void, __fastcall, (void* damage, void*));                        // Destructor
SERVER(4076de70, void*, __fastcall, (unsigned short* id, void*, const char* name));
SERVER(403ae220, void*, __fastcall, (void* facts, void*));                        // Constructor
SERVER(405334c0, void, __fastcall, (void* player, void*, int what, void* by, void* to, void* facts));  // Something happened to a player
SERVER_DATA(40e07508, unsigned char);                                             // Type: CTakeDamageInfo

// Network class
SERVER(40027e20, void*, __fastcall, (ServerClass* self, void*, const char* name, SendTable* table));
SERVER(40143ed0, void, __fastcall, (SendTable* self, void*, void* props, int count, const char* name));
SERVER(40144440, void, __cdecl, (void* prop, const char* name, int offset, void* table, void* proxy));
SERVER(401440a0, void, __cdecl, (void* prop, const char* name, int offset, int bytes, int bits, int flags, float low, float high, void* proxy));  // Vector
SERVER(401444d0, void, __cdecl, (void* prop, int count, int bytes, const char* name, void* proxy));  // Array of the property before it
SERVER(40143c00, void, __cdecl, (void));                                          // Proxy of "baseclass"
SERVER(40143b70, void, __cdecl, (void));                                          // Of a vector
SERVER_DATA(40e0649c, ServerClass);                                               // Network class of CHeroes_AI_BaseActor
SERVER_DATA(40cf4d1c, DataMap);                                                   // Key table of CNPC_NormalMonster

constexpr const char *CLASS = "CNPC_Rupacitus", *NAME_OF_NPC = "npc_rupacitus", *JAVELIN = "javelin", *LEFT_TO_BREAK = "GameUI_Heroes_Rupacitus_Rage_Block_RemainCount",
                     *REWARD = "rupacitus_minigame_judge_success", *NO_JUMP = "No Enter Water Jump Point!!", *NO_FACING = "No Jump Facing Point!!";
constexpr float LOSES = 0.1f, FACES_CENTER = 2.5f, TURN_DELAY = 0.1f, ARRIVES = 10.0f;
constexpr unsigned SPAWN_FLAG = 0x8000000, COLLISION_GROUP = 0x218, HIT_GROUP = 0x878, SHOWN_DAMAGE = 0x888, CAPTURING = 0x1a8c, INTERRUPTS_OWN = 0xc94, FACING_STOPS = 0x5c,
                   CAN_TURN = 0x70, DAMAGE_ACTION = 0x60, DAMAGE_BY = 0x2c, DAMAGE_AMOUNT = 0x30;
constexpr int SAVED_PATH = 0x29, SCHEDULE_DONE = 0x24, RUN_ACTIVITY = 0x0b, DUEL_GROUP = 0x1a, FEWEST = 2, DAMAGE_SIZE = 0x140, OWN_INTERRUPTS = 8;
constexpr int HIT_SOMEONE = 70, CLASS_ID = 58, COLLIDES_WITH = 193, HURT_BY = 347, SNATCH_BEGIN = 437, SNATCH_END = 438, GATHER = 463, MOVES = 603, NOT_CAPTURING = 766,
              STUCK = 784, DUEL_BEGIN = 840, DUEL_WON = 842, DUEL_LOST = 843, SNATCH_TAKE = 2;

constexpr Named SCHEDULES[] = {
    {"SCHED_RUPACITUS_MOVE_TO_ENTER_WATER_JUMP_POINT", SCHED_JUMP}, {"SCHED_RUPACITUS_ENTER_WATER_GROUND", SCHED_GROUND}, {"SCHED_RUPACITUS_SWIMMING_READY", SCHED_READY},
    {"SCHED_RUPACITUS_SWIMMING_ZONE_PROJECTILE", SCHED_PROJECTILE}, {"SCHED_RUPACITUS_SWIMMING_ZONE_AREA_ATTACK", SCHED_AREA_ATTACK}, {"SCHED_RUPACITUS_ESCAPE_WATER", SCHED_ESCAPE},
    {"SCHED_RUPACITUS_OFF_SWIM_MODE", SCHED_OFF}, {"SCHED_RUPACITUS_SNATCH_SUCCESS", SCHED_SNATCH},
    {"SCHED_RUPACITUS_DUEL_LOSE_DAMAGE", DUEL_LOSS},
};
constexpr Named TASKS[] = {
    {"TASK_RUPACITUS_ACTION", DO_ACTION}, {"TASK_RUPACITUS_MOVE_TO_JUMP_POINT", MOVE_TO_JUMP}, {"TASK_RUPACITUS_JUMP_POINT_FACING", FACE_JUMP},
    {"TASK_RUPACITUS_ENTER_WATER_JUMP", JUMP}, {"TASK_RUPACITUS_ENTER_WATER_GROUND_BEGIN", GROUND_BEGIN}, {"TASK_RUPACITUS_ENTER_WATER_GROUND_END", GROUND_END},
    {"TASK_RUPACITUS_OFF_SWIM_MODE", SWIM_OFF}, {"TASK_RUPACITUS_FACING_CENTER", FACE_CENTER}, {"TASK_RUPACITUS_DUEL_LOSE_DAMAGE", DO_DUEL_LOSS},
};
constexpr Named CONDITIONS[] = {
    {"COND_RUPACITUS_MOVE_TO_ENTER_WATER_JUMP_POINT", COND_JUMP}, {"COND_RUPACITUS_ENTER_WATER_GROUND", COND_GROUND}, {"COND_RUPACITUS_SWIMMING_READY", COND_READY},
    {"COND_RUPACITUS_SWIMMING_ZONE_PROJECTILE", COND_PROJECTILE}, {"COND_RUPACITUS_SWIMMING_ZONE_AREA_ATTACK", COND_AREA_ATTACK}, {"COND_RUPACITUS_ESCAPE_WATER", COND_ESCAPE},
    {"COND_RUPACITUS_ENABLE_BLOCK_RAGE_MODE", COND_BLOCK_RAGE}, {"COND_RUPACITUS_RESERVE_RAGE_MODE", COND_RAGE}, {"COND_RUPACITUS_OFF_SWIM_MODE", COND_OFF},
    {"COND_RUPACITUS_SNATCH_SUCCESS", COND_SNATCH}, {"COND_RUPACITUS_DUEL_LOSE_DAMAGE", COND_DUEL_LOSS},
};
int activities[ACTIVITIES_COUNT];
constexpr Number ACTIVITIES[] = {  // In the order of Activity
    {"ACT_RUPACITUS_ENTER_WATER_LEFT", &activities[ENTER_LEFT]}, {"ACT_RUPACITUS_ENTER_WATER_RIGHT", &activities[ENTER_RIGHT]},
    {"ACT_RUPACITUS_ENTER_WATER_GROUND_BEGIN", &activities[ENTER_GROUND]}, {"ACT_RUPACITUS_ENTER_WATER_GROUND_END_LEFT", &activities[ENTER_GROUND_LEFT]},
    {"ACT_RUPACITUS_ENTER_WATER_GROUND_END_RIGHT", &activities[ENTER_GROUND_RIGHT]}, {"ACT_RUPACITUS_SWIMMING_VERTICAL", &activities[VERTICAL]},
    {"ACT_RUPACITUS_SWIMMING_HORIZONTAL", &activities[HORIZONTAL]}, {"ACT_RUPACITUS_SWIMMING_TAIL_SWING_LEFT", &activities[SWING_LEFT]},
    {"ACT_RUPACITUS_SWIMMING_TAIL_SWING_RIGHT", &activities[SWING_RIGHT]}, {"ACT_RUPACITUS_ESCAPE_WATER_LANDING", &activities[LAND]},
    {"ACT_RUPACITUS_SWIMMING_RUSH_GROUND", &activities[RUSH_IN]}, {"ACT_RUPACITUS_SWIMMING_RUSH_GROUND_END_LEFT", &activities[RUSH_IN_LEFT]},
    {"ACT_RUPACITUS_SWIMMING_RUSH_GROUND_END_RIGHT", &activities[RUSH_IN_RIGHT]},
};
int on_jump, on_ground, on_ground_end, on_center, on_rush_end, on_pull, on_pull_end, on_unlock, on_block, on_block_end, on_rage, on_duel_end;
constexpr Number EVENTS[] = {
    {"AE_RUPACITUS_START_ENTER_WATER_JUMP", &on_jump}, {"AE_RUPACITUS_START_ENTER_WATER_GROUND", &on_ground}, {"AE_RUPACITUS_TELEPORT_TO_ENTER_GROUND_END", &on_ground_end},
    {"AE_RUPACITUS_TELEPORT_TO_GROUND_CENTER", &on_center}, {"AE_RUPACITUS_TELEPORT_TO_RUSH_GROUND_END", &on_rush_end}, {"AE_RUPACITUS_PULLING_ON", &on_pull},
    {"AE_RUPACITUS_PULLING_END", &on_pull_end}, {"AE_RUPACITUS_PULLING_TARGET_UNLOCK", &on_unlock}, {"AE_RUPACITUS_ENABLE_BLOCK_RAGE_MODE", &on_block},
    {"AE_RUPACITUS_DISABLE_BLOCK_RAGE_MODE", &on_block_end}, {"AE_RUPACITUS_RESERVE_RAGE_MODE", &on_rage}, {"AE_RUPACITUS_DUEL_HOLD_END", &on_duel_end},
};
constexpr const char* TEXTS[] = {
    "\n\tSchedule\n\t\tSCHED_RUPACITUS_SWIMMING_READY\tTasks\t\tTASK_RUPACITUS_ACTION\t\t0\t\n",
    "\n\tSchedule\n\t\tSCHED_RUPACITUS_SWIMMING_ZONE_PROJECTILE\tTasks\t\tTASK_RUPACITUS_ACTION\t\t0\t\n",
    "\n\tSchedule\n\t\tSCHED_RUPACITUS_SWIMMING_ZONE_AREA_ATTACK\tTasks\t\tTASK_RUPACITUS_ACTION\t\t0\t\n",
    "\n\tSchedule\n\t\tSCHED_RUPACITUS_ESCAPE_WATER\tTasks\t\tTASK_RUPACITUS_ACTION\t\t0\t\n",
    "\n\tSchedule\n\t\tSCHED_RUPACITUS_MOVE_TO_ENTER_WATER_JUMP_POINT\tTasks\t\tTASK_GET_PATH_TO_SAVEPOSITION\t\t0\t\tTASK_RUPACITUS_MOVE_TO_JUMP_POINT\t\t0"
    "\t\tTASK_WAIT_FOR_MOVEMENT\t\t0\t\tTASK_STOP_MOVING\t\t0\t\tTASK_RUPACITUS_JUMP_POINT_FACING\t\t0\t\tTASK_RUPACITUS_ENTER_WATER_JUMP\t\t0\t\n",
    "\n\tSchedule\n\t\tSCHED_RUPACITUS_ENTER_WATER_GROUND\tTasks\t\tTASK_RUPACITUS_ENTER_WATER_GROUND_BEGIN\t\t0\t\tTASK_RUPACITUS_ENTER_WATER_GROUND_END\t\t0\t\n",
    "\n\tSchedule\n\t\tSCHED_RUPACITUS_OFF_SWIM_MODE\tTasks\t\tTASK_RUPACITUS_OFF_SWIM_MODE\t\t0\t\n",
    "\n\tSchedule\n\t\tSCHED_RUPACITUS_SNATCH_SUCCESS\tTasks\t\tTASK_RUPACITUS_FACING_CENTER\t\t0\t\tTASK_SNATCH_SUCCESS\t\t0\tInterrupts\n",
    "\n\tSchedule\n\t\tSCHED_RUPACITUS_DUEL_LOSE_DAMAGE\tTasks\t\tTASK_RUPACITUS_DUEL_LOSE_DAMAGE\t\t0\tInterrupts\t\tCOND_HEROES_FORCE_FLINCH\n",
};

using Loss = npc::DuelLoss<COND_DUEL_LOSS, DUEL_LOSS, DO_DUEL_LOSS>;
Mind mind(CLASS);
ServerClass network_class;
SendTable network_table;
unsigned char props[3][0x4c];
Field no_fields[1];
DataMap data_map = {no_fields, 1, CLASS, &data_40cf4d1c, {}};
Table<SLOTS> table;

float clock() { return field<float>(data_40d6ee48, 0); }
void* motor_of(void* self) { return field<void*>(self, MOTOR); }
bool nowhere(const Vector& at) { return at.x == 0 && at.y == 0 && at.z == 0; }
void show_remaining(int remaining) {
    char text[12];
    char* at = text + sizeof(text) - 1;
    *at = 0;
    const bool negative = remaining < 0;
    unsigned left = negative ? 0u - static_cast<unsigned>(remaining) : static_cast<unsigned>(remaining);
    do *--at = static_cast<char>('0' + left % 10), left /= 10;
    while (left);
    if (negative) *--at = '-';
    server_4038c130(LEFT_TO_BREAK, at, nullptr, nullptr);
}

// --- Events ---

void __fastcall on_event(Boss* self, void*, const anim_event::Event* event) {  // 180c2b6c0
    const int id = event->id;
    const anim_event::Words words(event->options);
    if (id == on_jump || id == on_ground) {
        if (can_dive(self)) server_4002e6e0(self, nullptr, id == on_jump ? COND_JUMP : COND_GROUND);
    } else if (id == on_ground_end) {
        const Handles points = points_of(self, words.text(0));
        void* point = words.count() == 1 && points.count ? rope::from_handle(points.list[any_of(points.count)]) : nullptr;
        if (!point) return;
        set_state(self, DIVING);
        const Vector to = rope::origin(point), angles = turned_to(words.text(0), name_of(point)), still{};
        ask(self, TELEPORT, &to, &angles, &still);
    } else if (id == on_center) {
        ask(self, TELEPORT, static_cast<const Vector*>(&self->center), static_cast<const Vector*>(nullptr), static_cast<const Vector*>(nullptr));
    } else if (id == on_pull) {
        open_hole(self);
    } else if (id == on_pull_end) {
        close_hole(self);
    } else if (id == on_unlock) {
        let_everybody_go(self);
    } else if (id == on_block) {  // Javelins besides one for each player, two parts of the body, rage and how it stops
        if (words.count() != 5) return;
        const int wanted = words.integer(0) + self->players;
        self->remaining = wanted > FEWEST ? wanted : FEWEST;
        self->hit_group_count = 2;
        for (int i = 0; i < 2; ++i) self->hit_groups[i] = words.integer(1 + i);
        put(self->rage, words.text(3));
        put(self->stopped, words.text(4));
        self->rage_stopped = false;
        server_4002e6e0(self, nullptr, COND_BLOCK_RAGE);
        show_remaining(self->remaining);
    } else if (id == on_block_end) {
        server_4002e820(self, nullptr, COND_BLOCK_RAGE);
    } else if (id == on_rage) {
        if (!self->rage_stopped) server_4002e6e0(self, nullptr, COND_RAGE);
        else self->rage_stopped = false;
    } else if (id == on_duel_end) {
        if (self->solid == -1) return;
        server_40118370(self, nullptr, self->solid);
        self->solid = -1;
    } else if (!on_swim_event(self, event)) {
        server_403d7a90(self, nullptr, event);
    }
}

// --- Behaviour ---

void __fastcall think(Boss* self, void*) {  // 180c2d770
    server_403c1040(self, nullptr);
    if (!server_4002e740(self, nullptr, COND_RAGE) || !ask<bool>(self, IS_ACTIVITY_FINISHED)) return;
    void* mode = server_403a5860(self, nullptr);
    if (!mode) return;
    server_403938c0(mode, nullptr, self->rage, 0);
    server_4002e820(self, nullptr, COND_RAGE);
}

void __fastcall gather(Boss* self, void*) {  // 180c2b210: he feels nothing while he swims
    if (self->state != SWIMMING) return server_403cc0b0(self, nullptr);
    server_4003df70(self, nullptr);
    select(self);
}

void __fastcall interrupts(Boss* self, void*) {  // 180c2ae10
    if (self->state == SWIMMING) {
        for (int i = 0; i < OWN_INTERRUPTS; ++i) field<int>(self, INTERRUPTS_OWN + 4 * i) = 0;
        if (!server_4006fa50(self, nullptr, SCHED_ESCAPE, true)) server_4002ebf0(self, nullptr, COND_ESCAPE);
        return;
    }
    Loss::interrupts(self, nullptr);
    server_4002ec50(self, nullptr, COND_ESCAPE);
    if (!server_4006fa50(self, nullptr, SCHED_OFF, true)) server_4002ebf0(self, nullptr, COND_OFF);
}

int __fastcall select_schedule(Boss* self, void*) {  // 180c2e850
    constexpr struct { int condition, schedule; bool swims; } ANSWERS[] = {
        {COND_READY, SCHED_READY, true}, {COND_PROJECTILE, SCHED_PROJECTILE, true}, {COND_AREA_ATTACK, SCHED_AREA_ATTACK, true}, {COND_ESCAPE, SCHED_ESCAPE, true},
        {COND_JUMP, SCHED_JUMP, false}, {COND_GROUND, SCHED_GROUND, false}, {COND_OFF, SCHED_OFF, false}, {COND_SNATCH, SCHED_SNATCH, false},
    };
    for (const auto& answer : ANSWERS) {
        if (!server_4002e740(self, nullptr, answer.condition)) continue;
        server_4002e820(self, nullptr, answer.condition);
        if (answer.swims) use(self, answer.condition);
        return answer.schedule;
    }
    return Loss::select(self);
}

void __fastcall task_failed(Boss* self, void*, int why) {  // 180c2f540: the ways of not finding a path
    constexpr int PATHS[] = {0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x14, 0x16, 0x19};
    for (int path : PATHS)
        if (why == path && self->state >= SCRIPTED) server_4002e6e0(self, nullptr, COND_ESCAPE);
    server_403ac650(self, nullptr, why);
}

void __fastcall start_task(Boss* self, void*, const int* task) {  // 180c2f040
    switch (*task) {
        case SAVED_PATH:
            if (nowhere(self->jump_point)) return ask(self, TASK_FAILED, NO_JUMP);
            field<Vector>(self, SAVED_POSITION) = self->jump_point;
            go_to(self, self->jump_point, ARRIVES);
            return complete_task(self);
        case DO_ACTION:
            if (self->state >= SCRIPTED && start(self)) complete_task(self);
            return;
        case MOVE_TO_JUMP:
            server_40088d00(field<void*>(self, NAVIGATOR), nullptr, RUN_ACTIVITY);
            return complete_task(self);
        case FACE_JUMP: {
            if (!self->facing_count) return ask(self, TASK_FAILED, NO_FACING);
            field<bool>(motor_of(self), FACING_STOPS) = false;
            field<bool>(motor_of(self), CAN_TURN) = false;
            self->facing = self->facings[any_of(self->facing_count)];
            return;
        }
        case JUMP:
            field<bool>(motor_of(self), CAN_TURN) = true;
            set_state(self, DIVING);
            return play(self, any_of(2) ? ENTER_LEFT : ENTER_RIGHT);
        case GROUND_BEGIN:
            return play(self, ENTER_GROUND);
        case GROUND_END:
            return play(self, any_of(2) ? ENTER_GROUND_LEFT : ENTER_GROUND_RIGHT);
        case SWIM_OFF:
            if (self->state < SCRIPTED) return;
            leave(self);
            return complete_task(self);
        case FACE_CENTER:
            self->faces_until = clock() + FACES_CENTER;
            field<bool>(motor_of(self), CAN_TURN) = false;
            return;
        default:
            return server_403cc780(self, nullptr, task);
    }
}

void __fastcall run_task(Boss* self, void*, const int* task) {  // 180c2e300
    switch (*task) {
        case DO_ACTION:
            if (self->state >= SCRIPTED && run(self)) complete_task(self);
            return;
        case FACE_JUMP:
            if (nowhere(self->facing)) return ask(self, TASK_FAILED, NO_FACING);
            server_403a5bc0(self, nullptr, &self->facing);
            return server_403acbc0(self, nullptr, true);
        case JUMP:
        case GROUND_BEGIN:
        case GROUND_END:
            ask(self, AUTO_MOVEMENT, 0, 0);
            if (!ask<bool>(self, IS_ACTIVITY_FINISHED)) return;
            complete_task(self);
            if (*task != GROUND_BEGIN) dive(self);
            return;
        case FACE_CENTER:
            server_403a5bc0(self, nullptr, &self->center);
            server_403acbc0(self, nullptr, true);
            if (clock() <= self->faces_until) return;
            self->faces_until = 0;
            field<bool>(motor_of(self), CAN_TURN) = true;
            return complete_task(self);
        default:
            return server_403d43c0(self, nullptr, task);
    }
}

bool __fastcall moves(Boss* self, void*, float seconds) {  // 180c2df50
    if (self->state < SCRIPTED) return false;
    move(self, seconds);
    return true;
}

bool __fastcall hits_nothing(void*, void*, void*, int) { return false; }
int __cdecl only_entities() { return 2; }
void* const filter_table[] = {reinterpret_cast<void*>(hits_nothing), reinterpret_cast<void*>(only_entities)};
void* const* filter = filter_table;
void* __fastcall collides_with(Boss* self, void*) { return self->in_water ? &filter : server_403abee0(self, nullptr); }  // 180c2df80

using Plain = void(__fastcall*)(void*, void*);
void of_the_base(void* self, int slot) { reinterpret_cast<Plain>((&data_40b63e7c)[slot])(self, nullptr); }
void __fastcall get_unstuck(Boss* self, void*) {  // 180c2ad70
    if (!self->in_water) of_the_base(self, STUCK);
}

// --- Blows ---

int __fastcall hurt_by(Boss* self, void*, unsigned char* damage) {  // 180c2dc50: in the water only the bubbles suffer
    const bool javelin = same(server_408bcca0(damage + DAMAGE_ACTION, nullptr), JAVELIN);
    if (self->state >= SCRIPTED) {
        if (!self->group || !self->group->bubble || !javelin) return 0;
        void* by = rope::from_handle(field<unsigned>(damage, DAMAGE_BY));
        for (int i = 0; by && i < past_players(); ++i)
            if (player_at(i) == by) ++self->javelins[i];
        burst(self);
        return 0;
    }
    if (javelin && server_4002e740(self, nullptr, COND_BLOCK_RAGE)) {
        const int hit = field<int>(self, HIT_GROUP);
        bool marked = false;
        for (int i = 0; i < self->hit_group_count; ++i) marked = marked || self->hit_groups[i] == hit;
        if (marked) {
            show_remaining(--self->remaining);
            void* mode = self->remaining < 1 ? server_403a5860(self, nullptr) : nullptr;
            if (mode) {
                server_4002e6e0(self, nullptr, SCHEDULE_DONE);
                self->rage_stopped = true;
                server_4002e820(self, nullptr, COND_BLOCK_RAGE);
                server_403938c0(mode, nullptr, self->stopped, 0);
            }
        }
    }
    return server_403deb40(self, nullptr, damage);
}

void __fastcall hit_someone(Boss* self, void*, void* action, void* victim) {  // 180c2d7e0
    void* capture = field<void*>(self, SNATCH);
    const char* name = server_408bcca0(static_cast<unsigned char*>(action) + DAMAGE_ACTION, nullptr);
    if (capture && victim && server_4065c440(capture, nullptr, name) && rope::is_player(victim)) {
        const int place = place_of(self, victim);
        if (place != -1) {
            let_go(victim);
            forget(self, place);
            ask<bool>(capture, SNATCH_TAKE, victim, "ValveBiped.Bip01_Spine2", "absorb_snatch");
        }
    }
    server_403a4440(self, nullptr, action, victim);
}

void __fastcall snatch_begin(Boss* self, void*) {  // 180c2d9b0
    server_403b9d80(self, nullptr, true);
    field<bool>(self, CAPTURING) = true;
    server_4002e6e0(self, nullptr, COND_SNATCH);
}
void __fastcall snatch_end(Boss* self, void*, bool over) {  // 180c2d9f0
    server_403b9d80(self, nullptr, ask<bool>(self, NOT_CAPTURING));
    field<bool>(self, CAPTURING) = false;
    if (!over) return;
    server_4002e820(self, nullptr, COND_SNATCH);
    complete_task(self);
}

void __fastcall duel_begin(Boss* self, void*) {  // 180c2ad80
    complete_task(self);
    if (server_4002e740(self, nullptr, COND_OFF)) server_4002e820(self, nullptr, COND_OFF);
    const Vector still{};
    server_4010a270(self, nullptr, &still);
    self->solid = field<int>(self, COLLISION_GROUP);
    server_40118370(self, nullptr, DUEL_GROUP);
    server_403baae0(self, nullptr);
    leave(self);
}
template <int Slot>
void __fastcall duel_answer(Boss* self, void*) {  // 180c2af20 and 180c2af00
    of_the_base(self, Slot);
    server_4002e820(self, nullptr, COND_SNATCH);
}

void __fastcall duel_loss(Boss* self, void*) {  // 180c2aee0
    Loss::lose(self, nullptr);
    server_4002e820(self, nullptr, COND_SNATCH);
}

// --- The object ---

const char* __cdecl class_name() { return CLASS; }
int __cdecl class_id() { return 0x7e; }
ServerClass* __cdecl server_class() { return &network_class; }
DataMap* __cdecl data_description() { return &data_map; }

void find_points(Boss* self) {  // 180c2cd50
    const auto only = [](const char* name) {
        void* point = next_of(name, nullptr);
        return point ? rope::origin(point) : Vector{};
    };
    self->jump_point = only("rupacitus_enter_water_jump_point");
    self->center = only("ground_center_point");
    self->facing_count = 0;
    for (void* one = nullptr; self->facing_count < POINTS && (one = next_of("rupacitus_enter_water_jump_facing_point", one)) != nullptr;)
        self->facings[self->facing_count++] = rope::origin(one);
    find_all("rupacitus_teleport_point_enter_ground_end_left", self->left, &self->left_count);
    find_all("rupacitus_teleport_point_enter_ground_end_right", self->right, &self->right_count);
    constexpr Vector PLACES[EDGES] = {{0, 936, 152}, {1032, -128, 144}, {0, -1168, 144}, {-1040, -128, 144}};
    for (int i = 0; i < EDGES; ++i) {
        changed(self, __builtin_offsetof(Boss, area_attack) + i * sizeof(Vector));
        self->area_attack[i] = PLACES[i];
    }
}

void __fastcall spawn(Boss* self, void*) {  // 180c2ee40
    server_403e1db0(self, nullptr);
    ask(self, 449);
    load(self);
    find_points(self);
    field<void*>(self, SNATCH) = make_capture(self);
    server_400380e0(self, nullptr, SPAWN_FLAG);
    if (void* motor = motor_of(self)) {
        field<bool>(motor, CAN_TURN) = true;
        server_40080940(motor, nullptr, TURN_DELAY, FACES_CENTER);
    }
    self->players = 0;
    for (int i = 0; i < past_players(); ++i) self->players += player_at(i) != nullptr;
}

void* __fastcall create(Factory*, void*, const char* name) {
    auto* self = static_cast<Boss*>(server_400ffe30(sizeof(Boss)));  // Zeroed
    if (!self) return nullptr;
    server_40489760(self, nullptr);
    *reinterpret_cast<void**>(self) = table.pointer();
    mind.learn(SCHEDULES, TASKS, CONDITIONS, ACTIVITIES, EVENTS, TEXTS);
    self->hole = NOBODY;
    self->remaining = FEWEST;
    self->solid = -1;
    return finish(self, name);
}
int __fastcall size(Factory*, void*) { return sizeof(Boss); }

SERVER(40489830, void*, __fastcall, (void* self, void*, int flags));  // CNPC_NormalMonster: destructor
void* __fastcall destroy(Boss* self, void*, int flags) {
    if (void* hole = rope::from_handle(self->hole)) server_402f9b60(hole);  // Which gives the paces back
    self->hole = NOBODY;
    if (void* capture = field<void*>(self, SNATCH)) ask(capture, 1, 1);  // The base does not do it
    field<void*>(self, SNATCH) = nullptr;
    return server_40489830(self, nullptr, flags);
}

void* const factory_table[] = {reinterpret_cast<void*>(create), reinterpret_cast<void*>(server_40271a10), reinterpret_cast<void*>(size)};
Factory factory = {factory_table};
}  // namespace

int rupacitus::rush_end_event() { return on_rush_end; }
void rupacitus::play(Boss* self, Activity activity) { server_40029f70(self, nullptr, activities[activity]); }

rope::Vector rupacitus::turned_to(const char* word, const char* side) {
    constexpr float YAWS[] = {90, 270, 0, 180, 0};
    return {0, (same(word, "left") ? 180.0f : 0.0f) - YAWS[side_of(side)], 0};
}

rupacitus::Handles rupacitus::points_of(const Boss* self, const char* side) {
    if (exactly(side, "left")) return {self->left, self->left_count};
    if (exactly(side, "right")) return {self->right, self->right_count};
    return {nullptr, 0};
}

void rupacitus::set_state(Boss* self, State state) {
    constexpr int CAN_FLY = 0x400, WALKS = 1, FLIES = 4;  // FL_FLY, and bits_CAP_MOVE_*
    const bool water = state != ON_GROUND;
    self->state = state;
    if (state == SWIMMING) server_40234710(self, nullptr, nullptr);
    if (water) server_401178b0(self, nullptr, CAN_FLY);
    else server_40117900(self, nullptr, CAN_FLY);
    server_40026510(self, nullptr, water ? 2 : 0);
    server_400243c0(self, nullptr, water ? WALKS : FLIES);
    server_400243a0(self, nullptr, water ? FLIES : WALKS);
    server_4010cb60(self, nullptr, water ? 4 : 3, 0);  // MOVETYPE_FLY and MOVETYPE_STEP
    server_403b9de0(self, nullptr, water);
    server_403b9e50(self, nullptr, state >= SCRIPTED);
    self->in_water = water;
}

void rupacitus::lose_life(Boss* self) {
    const int life = hidden(self, HEALTH);
    int loss = server::whole(static_cast<float>(hidden(self, MAX_HEALTH)) * LOSES);
    if (life <= loss) loss = life - 1;
    set_health(self, life - loss);
    for (int i = 0; i < past_players(); ++i) {
        void* player = self->javelins[i] > 0 ? player_at(i) : nullptr;
        if (!player) continue;
        struct Facts {  // What the clients and the mission are told, in pairs of name and value
            unsigned char count, most, flags[2];
            void* values[32];
            unsigned short names[32];
            void* types[32];
        } facts;
        static_assert(sizeof(Facts) == 0x144);
        static unsigned short damage_name = 0xffff;
        if (damage_name == 0xffff) server_4076de70(&damage_name, nullptr, "TakeDamageInfo");
        alignas(8) unsigned char damage[DAMAGE_SIZE];
        server_402cacc0(damage, nullptr, player, player, static_cast<float>(loss / 2 * self->javelins[i]), 0, REWARD, 0);
        server_403ae220(&facts, nullptr);
        facts.values[0] = damage;
        facts.names[0] = damage_name;
        facts.types[0] = &data_40e07508;
        facts.count = 1;
        field<float>(self, SHOWN_DAMAGE) = field<float>(damage, DAMAGE_AMOUNT);
        server_405334c0(player, nullptr, 1, player, self, &facts);
        server_4003d580(damage, nullptr);
    }
}

SERVER(40a050e0, void, __cdecl, (void));
SLOT(40a3a380, void, __cdecl, (void)) {
    server_40a050e0();
    table.copy(&data_40b63e7c);
    table.set(DESTRUCTOR, destroy);
    table.set(CLASS_NAME, class_name);
    table.set(SERVER_CLASS, server_class);
    table.set(NETWORK_NAME, class_name);
    table.set(DATA_MAP, data_description);
    table.set(SPAWN, spawn);
    table.set(CLASS_ID, class_id);
    table.set(HIT_SOMEONE, hit_someone);
    table.set(COLLIDES_WITH, collides_with);
    table.set(ANIM_EVENT, on_event);
    table.set(HURT_BY, hurt_by);
    table.set(SNATCH_BEGIN, snatch_begin);
    table.set(SNATCH_END, snatch_end);
    table.set(THINK, think);
    table.set(GATHER, gather);
    table.set(SELECT_SCHEDULE, select_schedule);
    table.set(START_TASK, start_task);
    table.set(RUN_TASK, run_task);
    table.set(TASK_FAILED, task_failed);
    table.set(INTERRUPTS, interrupts);
    table.set(MOVES, moves);
    table.set(STUCK, get_unstuck);
    table.set(DUEL_BEGIN, duel_begin);
    table.set(DUEL_WON, duel_answer<DUEL_WON>);
    table.set(DUEL_LOST, duel_answer<DUEL_LOST>);
    Loss::put(table);
    table.set(npc::DUEL_LOST_DAMAGE, duel_loss);
    MindSlots<mind>::put(table);
    constexpr int EXACT = 4, WHOLE_FLOAT = 32;  // SPROP_NOSCALE
    constexpr float NO_LIMIT = -121121.125f;
    server_40144440(props[0], "baseclass", 0, data_40e0649c.send_table, reinterpret_cast<void*>(server_40143c00));
    server_401440a0(props[1], "m_areaAttackPos", __builtin_offsetof(Boss, area_attack), sizeof(Vector), WHOLE_FLOAT, EXACT, 0.0f, NO_LIMIT, reinterpret_cast<void*>(server_40143b70));
    server_401444d0(props[2], EDGES, sizeof(Vector), "m_areaAttackPos", nullptr);
    server_40143ed0(&network_table, nullptr, props, 3, "DT_NPC_Rupacitus");
    server_40027e20(&network_class, nullptr, CLASS, &network_table);
    take_factory(&factory, NAME_OF_NPC);
}
