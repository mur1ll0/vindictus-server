// CNPC_Habitant of the NA server (180d34f80 to 180d3a0c0): the Abomination of S3 EP6. It spins cocoons that weaken the
// blows on some lines of its life, climbs to the bell and grabs up to four players, who break free by hitting a key.
#include "../include/habitant.h"
#include "../../client-native/include/anim_events.h"

namespace {
using namespace entity;
using namespace npc;
using namespace habitant;
using rope::length;
using rope::root;

SERVER(4010cb60, void, __fastcall, (void* entity, void*, int type, int collide));
SERVER(4010ceb0, void, __fastcall, (void* entity, void*, const Vector* position));
SERVER(4010cfe0, void, __fastcall, (void* entity, void*, const Vector* angles));
SERVER(40234710, void, __fastcall, (void* entity, void*, void* ground));
SERVER(400d44a0, int, __fastcall, (void* entity, void*, const char* attachment));
SERVER(400cfce0, bool, __fastcall, (void* entity, void*, int attachment, Vector* position, Vector* angles));
SERVER(408ef790, void, __cdecl, (const Vector* angles, Vector* forward));
SERVER(401523e0, void*, __fastcall, (void* list, void*, void* after, const char* name, void*, void*, void*, void*));
SERVER(402f9c30, void*, __cdecl, (void));                                       // Some player
SERVER(402f9b80, void*, __cdecl, (int index));                                  // Player by number, from 1
SERVER(402fb1f0, void, __cdecl, (const char* text, void*, void*));              // Message to everybody
SERVER(401323f0, void, __cdecl, (void* edict));                                 // Kills the player
SERVER(408268c0, void, __fastcall, (void* player, void*, float delay, const char* command, bool));
SERVER(405511d0, void, __fastcall, (void* player, void*, bool on));             // The player does not answer to the keys
SERVER(405380a0, void*, __fastcall, (void* player, void*));                     // State of the actions
SERVER(407ef540, bool, __fastcall, (void* state, void*, const char* action, int, bool));
SERVER(40537ed0, int, __fastcall, (void* player, void*));                       // Number of the player in the battle
SERVER(4035faa0, void, __cdecl, (int player, const char* what));                // Tells the mission something was done
SERVER(40540170, void, __fastcall, (void* player, void*, Vector position, Vector angles));  // Puts the player in a free place
SERVER(40187800, void*, __cdecl, (void));                                       // Player who sent the command
SERVER(408b88c0, int, __cdecl, (char* out, int size, const char* format, ...));
SERVER(408bc430, void*, __fastcall, (void* self, void*, const char* name, void* run, const char* help, int flags, void* complete));
SERVER(403a5810, unsigned char*, __fastcall, (void* self, void*));              // Actions of npc_variations.txt
SERVER(408bce60, const char*, __fastcall, (void* text, void*));
SERVER(40994755, int, __cdecl, (const char* a, const char* b));                 // Compares without case
SERVER(401d3890, void*, __cdecl, (unsigned bytes));
SERVER(40658280, void, __cdecl, (void* player, const Vector* direction, float mass, float up, float speed, const char* begin, const char* end));
SERVER_DATA(40cb3740, unsigned char*);  // List of entities
SERVER_DATA(40d6ee50, void*);           // Engine
constexpr unsigned EDICT = 0x178, INVINCIBLE = 0x35a4;
constexpr int CLIENT_COMMAND = 40, CLIENT_COMMAND_ALL = 41, FLY = 4, WALK = 2;

// Capture of players
SERVER(4065d8b0, void*, __fastcall, (void* self, void*, void* owner, bool, bool));  // SnatchControllerNPC: constructor
SERVER(4065dc90, bool, __fastcall, (void* self, void*, const int* event));
SERVER(4065dae0, bool, __fastcall, (void* self, void*, void* player, const char* sequence, const char* attachment));
SERVER(4065d740, bool, __fastcall, (void* self, void*, void* player, bool last));
SERVER_DATA(40bd92ac, void*);  // Virtual table of SnatchControllerNPC
constexpr int SNATCH_SLOTS = 26, SNATCH_TAKE = 2, SNATCH_EVENT = 6, SNATCH_TAKEN = 16, SNATCH_END = 17, SNATCH_ACTION = 18, SNATCH_LET_GO = 21,
              SNATCH_LET_ALL_GO = 22, OWNER_LET_GO = 0x6d8 / 4, SNATCH_COMMAND = 0xbc;

constexpr const char* CLASS = "CNPC_Habitant";
constexpr const char* NAME = "npc_habitant";
constexpr const char* SHIELD = "effects/monster/S3_habitant/shield_habitant.efx";
constexpr const char* HANGS[] = {"Attachment_Hang_00_Target", "Attachment_Hang_01_Target", "Attachment_Hang_02_Target", "Attachment_Hang_03_Target"};
constexpr int LINES = 10;
constexpr float LINE = 8000.0f, FALL = -400.0f, FAR_AWAY = 2100.0f, PHASE_LIFE = 0.3f, PROJECTILE_DISTANCE = 1251.0f, NEW_WAY = 200.0f, ARRIVAL = 50.0f;
constexpr Vector CLIMB_ANGLES = {0, 45, 0};
constexpr unsigned NOBODY = 0xffffffff;

struct Capture {  // SnatchControllerHabitant
    unsigned char base[100];
    bool holding;  // Set by a capture; only the "finish" of the animation lets the players go.
};

constexpr Named SCHEDULES[] = {
    {"SCHED_HABITANT_CLIMB_MODE", CLIMB_MODE}, {"SCHED_HABITANT_INTERRUPT_ATTACK", INTERRUPT_ATTACK}, {"SCHED_HABITANT_APPROCH_ATTACK", APPROCH_ATTACK},
    {"SCHED_HABITANT_PROJECTILE_ATTACK", PROJECTILE_ATTACK}, {"SCHED_HABITANT_ROUTE_BLOCKED_ATTACK", ROUTE_BLOCKED_ATTACK}, {"SCHED_HABITANT_COCOON_CHANGE", COCOON_CHANGE},
};
constexpr Named TASKS[] = {
    {"TASK_HABITANT_CLIMB_MOVE_POSITION", CLIMB_MOVE_POSITION}, {"TASK_HABITANT_SET_INTERRUPT", SET_INTERRUPT},
    {"TASK_HABITANT_SET_APPROCH_POSITION", SET_APPROCH_POSITION}, {"TASK_HABITANT_PROJECTILE_ATTACK", DO_PROJECTILE_ATTACK},
    {"TASK_HABITANT_HEIGHT_ATTACK", HEIGHT_ATTACK}, {"TASK_HABITANT_FACING", FACING}, {"TASK_HABITANT_CLIMB_BEGIN", CLIMB_BEGIN},
    {"TASK_HABITANT_CLIMB_DURING", CLIMB_DURING}, {"TASK_HABITANT_CLIMB_END", CLIMB_END}, {"TASK_HABITANT_ROUTE_BLOCKED_ATTACK", DO_ROUTE_BLOCKED_ATTACK},
    {"TASK_HABITANT_COCOON_CHANGE", DO_COCOON_CHANGE},
};
constexpr Named CONDITIONS[] = {
    {"COND_HABITANT_CLIMB_MODE", COND_CLIMB_MODE}, {"COND_HABITANT_INTERRUPT_ATTACK", COND_INTERRUPT_ATTACK}, {"COND_HABITANT_APPROCH_ATTACK", COND_APPROCH_ATTACK},
    {"COND_HABITANT_PROJECTILE_ATTACK", COND_PROJECTILE_ATTACK}, {"COND_HABITANT_ROUTE_BLOCKED_ATTACK", COND_ROUTE_BLOCKED_ATTACK},
    {"COND_HABITANT_COCOON_CHANGE", COND_COCOON_CHANGE},
};

int act_climb_begin, act_climb_during, act_climb_success, act_climb_fail, act_trace_attack, act_trace_projectile, act_normal, act_right, act_left, act_cocoon_create,
    act_cocoon_break;
constexpr Number ACTIVITIES[] = {
    {"ACT_HABITANT_CLIMB_BEGIN", &act_climb_begin}, {"ACT_HABITANT_CLIMB_DURING", &act_climb_during}, {"ACT_HABITANT_CLIMB_SUCCESS", &act_climb_success},
    {"ACT_HABITANT_CLIMB_FAIL", &act_climb_fail}, {"ACT_HABITANT_TRACE_ATTACK_2", &act_trace_attack}, {"ACT_HABITANT_TRACE_ATTACK_PROJECTILE", &act_trace_projectile},
    {"ACT_HABITANT_ATTACK_NORMAL_B", &act_normal}, {"ACT_HABITANT_ATTACK_RIGHT", &act_right}, {"ACT_HABITANT_ATTACK_LEFT", &act_left},
    {"ACT_COCOON_CREATE", &act_cocoon_create}, {"ACT_COCOON_BREAK", &act_cocoon_break},
};

int on_damage_percent, on_active_line, on_clear, on_hang_factor, on_climb_mode, on_interrupt, on_start, on_end, on_input_disable, on_key_count, on_attack_height,
    on_climb_teleport, on_rope_target;
constexpr Number EVENTS[] = {
    {"AE_COCOONGAUGE_DAMAGE_PERCENT", &on_damage_percent}, {"AE_COCOONGAUGE_ADD_ACTIVE_LINE", &on_active_line}, {"AE_COCOONGAUGE_CLEAR", &on_clear},
    {"AE_HABITANT_HANG_FACTOR", &on_hang_factor}, {"AE_HABITANT_CLIMB_MODE", &on_climb_mode}, {"AE_HABITANT_INTERRUPT_ATTACK", &on_interrupt},
    {"AE_HABITANT_MINIGAME_START", &on_start}, {"AE_HABITANT_MINIGAME_END", &on_end}, {"AE_HABITANT_MINIGAME_INPUT_DISABLE", &on_input_disable},
    {"AE_HABITANT_KEYINPUT_COUNT", &on_key_count}, {"AE_HABITANT_SET_ATTACK_HEIGHT", &on_attack_height}, {"AE_HABITANT_CLIMB_POSITION_TELEPORT", &on_climb_teleport},
    {"AE_NPC_ROPE_TARGET_STATE", &on_rope_target},  // Of any monster in the NA; only this one has where to hold
};

constexpr const char* TEXTS[] = {
    "\n\tSchedule\n\t\tSCHED_HABITANT_INTERRUPT_ATTACK\tTasks\t\tTASK_HABITANT_SET_INTERRUPT\t0\tInterrupts\n",
    "\n\tSchedule\n\t\tSCHED_HABITANT_APPROCH_ATTACK\tTasks\t\tTASK_HABITANT_SET_APPROCH_POSITION\t0\t\tTASK_RUN_PATH\t0\t\tTASK_WAIT_FOR_MOVEMENT\t0"
    "\t\tTASK_FACE_ENEMY\t0\t\tTASK_HABITANT_HEIGHT_ATTACK\t0\tInterrupts\n",
    "\n\tSchedule\n\t\tSCHED_HABITANT_ROUTE_BLOCKED_ATTACK\tTasks\t\tTASK_HABITANT_ROUTE_BLOCKED_ATTACK\t0\tInterrupts\n",
    "\n\tSchedule\n\t\tSCHED_HABITANT_PROJECTILE_ATTACK\tTasks\t\tTASK_HABITANT_PROJECTILE_ATTACK\t0\tInterrupts\n",
    "\n\tSchedule\n\t\tSCHED_HABITANT_CLIMB_MODE\tTasks\t\tTASK_HABITANT_CLIMB_MOVE_POSITION\t0\t\tTASK_RUN_PATH\t0\t\tTASK_WAIT_FOR_MOVEMENT\t0"
    "\t\tTASK_HABITANT_FACING\t0\t\tTASK_HABITANT_CLIMB_BEGIN\t0\t\tTASK_HABITANT_CLIMB_DURING\t0\t\tTASK_HABITANT_CLIMB_END\t0\tInterrupts\n",
    "\n\tSchedule\n\t\tSCHED_HABITANT_COCOON_CHANGE\tTasks\t\tTASK_HABITANT_COCOON_CHANGE\t0\tInterrupts\n",
};

Mind mind(CLASS);
Table<SLOTS> table;
Table<SNATCH_SLOTS> capture_table;
struct Command { unsigned char raw[0x40]; } commands[7];
Habitant* alive_one;  // There is one in the whole battle; the commands of the map act on it.

template <typename... Arguments>
void tell_all(const char* format, Arguments... arguments) {
    method<void(__cdecl*)(void*, const char*, ...)>(data_40d6ee50, CLIENT_COMMAND_ALL)(data_40d6ee50, format, arguments...);
}

void* player_at(int index) {
    void* player = server_402f9b80(index);
    return player && rope::is_player(player) ? player : nullptr;
}

bool is_dead(void* entity) { return field<char>(entity, LIFE) != 0; }

void act(void* player, const char* action) {
    if (void* state = server_405380a0(player, nullptr)) server_407ef540(state, nullptr, action, 0, false);
}

int up(float value) {  // To the next whole number
    const int below = server::whole(value);
    return below + (value > static_cast<float>(below));
}

// --- Capture ---

Habitant* owner_of(Capture* self) { return static_cast<Habitant*>(rope::from_handle(field<unsigned>(self, 4))); }

void forget_hung(Habitant* self) {
    for (unsigned& player : self->hung) player = NOBODY;
}

const char* __cdecl capture_action() { return "HangIdle"; }

bool __fastcall captured(Capture* self, void*, void* player, const char* sequence, const char* attachment) {
    self->holding = true;
    return server_4065dae0(self, nullptr, player, sequence, attachment);
}

void __fastcall end_capture(Capture* self, void*) {
    if (self->holding) return;
    if (field<int>(self, 0x14) < 1) return;
    if (void* owner = owner_of(self)) {
        ask(owner, OWNER_LET_GO, 0);
        ask(self, SNATCH_LET_ALL_GO);
    }
    self->base[0x56] = 0;
}

bool __fastcall capture_event(Capture* self, void*, const int* event) {
    if (event && *event == SNATCH_COMMAND) {
        const anim_event::Words words(reinterpret_cast<const anim_event::Event*>(event)->options);
        if (!words.count()) return true;
        if (server_40994755(words.text(0), "finish")) return false;
        if (Habitant* owner = owner_of(self)) {
            self->holding = false;
            forget_hung(owner);
            ask(self, SNATCH_END);
        }
    }
    return server_4065dc90(self, nullptr, event);
}

// Off the claws: away from the monster, or straight down if the players won.
bool __fastcall let_go(Capture* self, void*, void* player, bool last) {
    if (!player) return false;
    const bool done = server_4065d740(self, nullptr, player, last);
    Habitant* owner = owner_of(self);
    if (!owner) return done;
    rope::command(player, "cc_pestis_minigame_ui 0");
    rope::command(player, "cl_habitant_cam_off");
    Vector chest = rope::origin(owner), angles;
    const int attachment = server_400d44a0(owner, nullptr, "chest");
    if (attachment != -1) server_400cfce0(owner, nullptr, attachment, &chest, &angles);
    const Vector away = rope::unit(rope::origin(player) - chest);
    if (owner->set_free) {
        server_400d26d0(player, 1, "effects/player/respawn_short.efx", "", "");
        server_40658280(player, &away, 1000.0f, -100.0f, 100.0f, "FallingDuring", "FallingEnd");
    } else {
        server_40658280(player, &away, 2000.0f, -100.0f, 800.0f, "DamageLaunchBegin", nullptr);
    }
    return done;
}

// --- Minigame ---

int hung_count(Habitant* self) {
    int count = 0;
    for (unsigned player : self->hung) count += rope::from_handle(player) != nullptr;
    return count;
}

bool is_hung(Habitant* self, void* player) {
    for (unsigned hung : self->hung)
        if (hung != NOBODY && rope::from_handle(hung) == player) return true;
    return false;
}

void end_minigame(Habitant* self) {  // 180d391b0
    for (unsigned hung : self->hung) {
        void* player = rope::from_handle(hung);
        if (!player) continue;
        server_405511d0(player, nullptr, false);
        rope::command(player, "cc_habitant_minigame_end");
    }
}

void grab(Habitant* self) {  // 180d35eb0
    auto* capture = field<void*>(self, SNATCH);
    if (is_dead(self) || field<int>(self, ACTIVITY) != act_climb_during || self->minigame || !capture || !field<bool>(capture, 0x54)) return;
    for (int i = 1; i <= most_players(); ++i) {
        void* player = player_at(i);
        if (!player || is_dead(player) || is_hung(self, player)) continue;
        for (int place = 0; place < PLACES; ++place) {
            const int attachment = server_400d44a0(self, nullptr, HANGS[place]);
            if (attachment == -1 || rope::from_handle(self->hung[place])) continue;
            Vector at, angles;
            server_400cfce0(self, nullptr, attachment, &at, &angles);
            if (length(rope::origin(player) - at) > self->reach) continue;
            server_4010cb60(player, nullptr, WALK, 0);
            if (!ask<bool>(capture, SNATCH_TAKE, player, "", HANGS[place])) continue;
            server_4035faa0(server_40537ed0(player, nullptr), "habitant_rope_hang");
            ask(player, SET_PARENT, static_cast<void*>(nullptr), -1, -1);
            server_4010cb60(player, nullptr, FLY, 0);
            server_40234710(player, nullptr, nullptr);
            server_4010ceb0(player, nullptr, &at);
            server_4010cfe0(player, nullptr, &angles);
            self->hung[place] = rope::handle_of(player);
            server_405511d0(player, nullptr, true);
            rope::command(player, "cc_habitant_minigame_start");
            char text[64] = "cl_habitant_cam_on Attachment_Hang_00";
            text[sizeof("cl_habitant_cam_on Attachment_Hang_00") - 2] = static_cast<char>('0' + place);
            rope::command(player, text);
            rope::command(player, "cc_pestis_minigame_ui 1");
            break;
        }
    }
}

void keep_hung(Habitant* self) {  // They follow the claws, not the animation of a passenger.
    for (int place = 0; place < PLACES; ++place) {
        void* player = rope::from_handle(self->hung[place]);
        const int attachment = player ? server_400d44a0(self, nullptr, HANGS[place]) : -1;
        if (attachment == -1) continue;
        Vector at, angles;
        server_400cfce0(self, nullptr, attachment, &at, &angles);
        server_4010ceb0(player, nullptr, &at);
        server_4010cfe0(player, nullptr, &angles);
    }
}

// --- Players who fell ---

bool is_fallen(Habitant* self, unsigned player) {
    for (int i = 0; i < self->fallen_count; ++i)
        if (self->fallen[i] == player) return true;
    return false;
}

void look_for_fallen(Habitant* self) {  // 180d38cf0
    for (int i = 1; i <= most_players(); ++i) {
        void* player = player_at(i);
        if (!player || self->fallen_count == MOST_PLAYERS || is_fallen(self, rope::handle_of(player))) continue;
        const Vector at = rope::origin(player);
        const bool fell = at.z < FALL;
        if (!fell && length(at) <= FAR_AWAY) continue;
        if (fell && field<int>(player, INVINCIBLE) < 1) server_401323f0(field<void*>(player, EDICT));
        rope::command(player, "scaleform_fade_out 0.1;");
        server_408268c0(player, nullptr, 0.1f, "habitant_process_teleport;", false);
        server_408268c0(player, nullptr, 0.3f, "scaleform_fade_in 0.5;", false);
        if (!fell) {
            server_405511d0(player, nullptr, false);
            act(player, "BattleIdle");
        }
        self->fallen[self->fallen_count++] = rope::handle_of(player);
    }
}

void bring_back(Habitant* self, void* player) {  // 180d38ab0
    const unsigned handle = rope::handle_of(player);
    int place = 0;
    while (place < self->fallen_count && self->fallen[place] != handle) ++place;
    if (place == self->fallen_count) return;
    const Vector from = rope::origin(player);
    const Vector* best = nullptr;
    float nearest = 9999999.0f;
    for (int i = 0; i < self->assist_count; ++i) {
        const float distance = length(rope::flat(self->assists[i] - from));
        if (distance < nearest) nearest = distance, best = &self->assists[i];
    }
    if (best) server_40540170(player, nullptr, *best, Vector{});
    self->fallen[place] = self->fallen[--self->fallen_count];
}

// --- Cocoon ---

void show_layers(Habitant* self) { tell_all("cocoon_gauge_alpha %d %d", self->cocoons, COCOONS); }

void hit_cocoon(Habitant* self) {  // 180d36830
    if (!self->cocoon) return;
    if (--self->cocoons == 0) {
        self->cocoon = false;
        self->redraw = true;
    } else {
        server_402fb1f0("#Heroes_Message_habitant_cocoon_weaken", nullptr, nullptr);
    }
    show_layers(self);
}

void update_gauge(Habitant* self, int life, int most) {  // 180d388b0
    if (self->last_life == life && !self->redraw) return;
    if (self->redraw) self->redraw = false, self->last_line = -1;
    int lines = up(static_cast<float>(most) / LINE);
    if (lines > LINES) lines = LINES;
    const int each = most / lines ? most / lines : 1;
    const int line = up(static_cast<float>(life) / static_cast<float>(each));
    if (line != self->last_line) {
        self->cocoon = false;
        for (int i = 0; i < self->line_count; ++i) {
            if (self->lines[i] != line) continue;
            int players = 0;
            for (int p = 1; p <= most_players(); ++p) players += player_at(p) != nullptr;
            self->cocoons = players == 1 ? 1 : 2;
            self->cocoon = true;
            for (--self->line_count; i < self->line_count; ++i) self->lines[i] = self->lines[i + 1];
        }
        self->last_line = line;
        tell_all("cocoon_gauge_visible %d", self->cocoon ? 1 : 0);
        show_layers(self);
    }
    if (life < 1) self->cocoon = false;
    tell_all("cocoon_gauge_update %d %d", life % each ? life % each : each, each);
    self->last_life = life;
}

void watch_life(Habitant* self) {  // 180d36620
    const int life = hidden(self, HEALTH), measured = hidden(self, MAX_HEALTH), most = measured < 1 ? 1 : measured;
    if (!self->phase && !is_dead(self) && static_cast<float>(life) / static_cast<float>(most) <= PHASE_LIFE) {
        self->phase = true;
        ask(self, CHANGE_MODE, "mode_attack_phase");
        if (void* bell = server_401523e0(data_40cb3740, nullptr, nullptr, "trig_fall_bell", nullptr, nullptr, nullptr, nullptr)) ask(bell, TOUCH, server_402f9c30());
    }
    update_gauge(self, life, most);
    if (self->cocoon_shown == self->cocoon) return;
    server_400d26d0(self, self->cocoon ? 1 : 4, SHIELD, self->cocoon ? SHIELD : "", "");
    if (!self->phase) ask(self, CHANGE_MODE, self->cocoon ? "mode_attack_cocoon" : "mode_attack_normal");
    if (!server_4006fa50(self, nullptr, CLIMB_MODE, false)) server_4002e6e0(self, nullptr, COND_COCOON_CHANGE);
    self->cocoon_shown = self->cocoon;
}

// --- Behaviour ---

bool can_interrupt(Habitant* self) {  // 180d35e50
    const int activity = field<int>(self, ACTIVITY);
    if (activity >= act_climb_begin && activity <= act_trace_projectile) return false;
    return !server_4006fa50(self, nullptr, CLIMB_MODE, false) && !server_4006fa50(self, nullptr, APPROCH_ATTACK, false);
}

void climb_teleport(Habitant* self) {
    const char* sequence = server_400d35f0(self, nullptr, field<int>(self, SEQUENCE));
    Vector to{};
    if (!server_40994755(sequence, "habitant_climb_begin")) to.x = to.y = -4.0f;
    else if (!server_40994755(sequence, "habitant_climb_during")) to.x = to.y = -63.0f;
    else return;
    ask(self, TELEPORT, static_cast<const Vector*>(&to), &CLIMB_ANGLES, static_cast<const Vector*>(nullptr));
}

void __fastcall on_event(Habitant* self, void*, const anim_event::Event* event) {
    const int id = event->id;
    bool ours = false;
    for (const Number& known : EVENTS) ours = ours || *known.id == id;
    if (!ours) return server_403d7a90(self, nullptr, event);
    const anim_event::Words words(event->options);
    if (id == on_start) {
        self->minigame = true;
    } else if (id == on_input_disable) {
        if (!self->minigame) end_minigame(self);
    } else if (id == on_end) {
        const int hung = hung_count(self);
        if (hung && hung * self->keys_needed <= self->keys) {
            self->set_free = true;
            end_minigame(self);
        }
        self->minigame = false;
    } else if (id == on_key_count) {
        if (words.count()) self->keys_needed = words.integer(0);
    } else if (id == on_damage_percent) {
        self->share_count = words.count() < COCOONS ? words.count() : COCOONS;
        for (int i = 0; i < self->share_count; ++i) self->shares[i] = words.number(i);
    } else if (id == on_active_line) {
        const int line = words.integer(0);
        for (int i = 0; i < self->line_count; ++i)
            if (self->lines[i] == line) return;
        self->redraw = true;
        if (words.count() && self->line_count < MOST_LINES) self->lines[self->line_count++] = line;
    } else if (id == on_hang_factor) {
        if (words.count()) self->reach = words.number(0);
    } else if (id == on_climb_mode) {
        if (!self->phase && can_interrupt(self)) server_4002e6e0(self, nullptr, COND_CLIMB_MODE);
    } else if (id == on_interrupt) {
        if (can_interrupt(self)) server_4002e6e0(self, nullptr, COND_INTERRUPT_ATTACK);
    } else if (id == on_attack_height) {
        if (words.count()) self->high = words.number(0);
    } else if (id == on_climb_teleport) {
        climb_teleport(self);
    } else if (id == on_rope_target) {
        self->rope_target = words.integer(0) != 0;
    }
}

void __fastcall think(Habitant* self, void*) {  // 180d38400
    if (!is_dead(self)) alive_one = self;
    watch_life(self);
    void* target = server_4006fa50(self, nullptr, APPROCH_ATTACK, false) ? forced_target(self) : nullptr;
    const int* task = target ? server_400489f0(self, nullptr) : nullptr;
    if (task && *task == WAIT_FOR_MOVEMENT) {
        const Vector at = rope::origin(target);
        Vector node;
        if (length(at - self->target_seen) >= NEW_WAY && nearest_node(self, at, &node)) {
            self->target_seen = at;
            server_4008f310(field<void*>(self, NAVIGATOR), nullptr, &node);
        }
    }
    grab(self);
    keep_hung(self);
    if (now() >= self->next_look) {
        self->next_look = now() + 1.0f;
        look_for_fallen(self);
    }
    server_403c1040(self, nullptr);
}

int __fastcall select_schedule(Habitant* self, void*) {
    for (int i = 0; i <= COND_COCOON_CHANGE - COND_CLIMB_MODE; ++i) {
        if (!server_4002e740(self, nullptr, COND_CLIMB_MODE + i)) continue;
        server_4002e820(self, nullptr, COND_CLIMB_MODE + i);
        return CLIMB_MODE + i;  // Both lists are in the same order.
    }
    return server_403da840(self, nullptr);
}

int any_of_three() {
    static unsigned seed = 1;
    seed = seed * 0x343fd + 0x269ec3;
    const int choices[] = {act_normal, act_right, act_left};
    return choices[(seed >> 16) % 3];
}

void __fastcall start_task(Habitant* self, void*, const int* task) {
    void* target = forced_target(self);
    switch (*task) {
        case CLIMB_MOVE_POSITION:
            field<Vector>(self, SAVED_POSITION) = {};
            self->climb_angles = CLIMB_ANGLES;
            go_to(self, {}, ARRIVAL);
            return complete_task(self);
        case SET_INTERRUPT:
            if (target) {
                const bool near_one = length(rope::flat(rope::origin(target) - rope::origin(self))) < PROJECTILE_DISTANCE;
                server_4002e6e0(self, nullptr, near_one ? COND_APPROCH_ATTACK : COND_PROJECTILE_ATTACK);
            }
            return complete_task(self);
        case SET_APPROCH_POSITION: {
            Vector node;
            if (target && nearest_node(self, rope::origin(target), &node)) {
                self->target_seen = rope::origin(target);
                go_to(self, node, ARRIVAL);
            }
            return complete_task(self);
        }
        case DO_PROJECTILE_ATTACK:
            return target ? play_or_complete(self, act_trace_projectile) : complete_task(self);
        case HEIGHT_ATTACK:
            return target && rope::origin(target).z >= self->high ? play_or_complete(self, act_trace_attack) : complete_task(self);
        case FACING:
            field<bool>(field<void*>(self, MOTOR), 0x70) = false;
            return ask(self, START_FACING);
        case CLIMB_BEGIN:
            self->set_free = false;
            self->keys = 0;
            return play_or_complete(self, act_climb_begin);
        case CLIMB_DURING:
            return play_or_complete(self, act_climb_during);
        case CLIMB_END:  // The success of the players is the failure of the monster.
            return ask(self, PLAY_ACTIVITY, self->set_free ? act_climb_fail : act_climb_success, 1);
        case DO_ROUTE_BLOCKED_ATTACK:
            return play_or_complete(self, any_of_three());
        case DO_COCOON_CHANGE:
            ask(self, PLAY_ACTIVITY, self->cocoon ? act_cocoon_create : act_cocoon_break, 1);
            return complete_task(self);
        default:
            return server_403cc780(self, nullptr, task);
    }
}

void __fastcall run_task(Habitant* self, void*, const int* task) {
    switch (*task) {
        case DO_PROJECTILE_ATTACK:
        case HEIGHT_ATTACK:
        case CLIMB_BEGIN:
        case CLIMB_END:
            ask(self, AUTO_MOVEMENT, 0, 0);
            if (!ask<bool>(self, IS_ACTIVITY_FINISHED)) return;
            forget_forced_target(self);
            return complete_task(self);
        case FACING: {
            Vector forward;
            server_408ef790(&self->climb_angles, &forward);
            field<float>(field<void*>(self, MOTOR), 0x14) = server_402ff430(&forward);
            return server_403acbc0(self, nullptr, true);
        }
        case CLIMB_DURING:
            if (self->set_free || ask<bool>(self, IS_ACTIVITY_FINISHED)) complete_task(self);
            return;
        case DO_ROUTE_BLOCKED_ATTACK:
            ask(self, AUTO_MOVEMENT, 0, 0);
            if (ask<bool>(self, IS_ACTIVITY_FINISHED)) complete_task(self);
            return;
        default:
            return server_403d43c0(self, nullptr, task);
    }
}

void climb_again_soon(Habitant* self) {  // The way to the bell was blocked: the action of the script is ready again.
    constexpr unsigned ENTRIES = 0x98, COUNT = 0xa4, ENTRY = 0x68, ARGUMENTS = 0xc8, ARGUMENT = 0x28, KIND = 0x60, FIRST = 0x58, WAIT = 0x54;
    unsigned char* behaviour = server_403a5810(self, nullptr);
    if (!behaviour) return;
    for (int i = 0; i < field<int>(behaviour, COUNT); ++i) {
        unsigned char* entry = field<unsigned char*>(behaviour, ENTRIES) + i * ENTRY;
        if (server_40994755(field<const char*>(entry, KIND), "ai_action")) continue;
        if (!server_40994755(server_408bce60(field<unsigned char*>(behaviour, ARGUMENTS) + field<int>(entry, FIRST) * ARGUMENT, nullptr), "habitant_climb_start"))
            field<float>(entry, WAIT) = 0;
    }
}

int __fastcall translate_schedule(Habitant* self, void*, int schedule) {  // The ones of a route that fails
    constexpr int BLOCKED[] = {0xb, 0xc, 0xd, 0xe, 0xf, 0x14, 0x16, 0x19};
    for (int blocked : BLOCKED) {
        if (schedule != blocked) continue;
        if (server_4006fa50(self, nullptr, CLIMB_MODE, false)) climb_again_soon(self);
        return ROUTE_BLOCKED_ATTACK;
    }
    return server_403ac650(self, nullptr, schedule);
}

void __fastcall choose_interrupts(Habitant* self, void*) {  // 180d35d90
    server_403a4f10(self, nullptr);
    const auto in = [self](int schedule) { return server_4006fa50(self, nullptr, schedule, false); };
    if (!in(CLIMB_MODE)) {
        if (!in(COCOON_CHANGE)) server_4002ebf0(self, nullptr, COND_COCOON_CHANGE);
        if (!in(INTERRUPT_ATTACK)) server_4002ebf0(self, nullptr, COND_INTERRUPT_ATTACK);
        if (!in(PROJECTILE_ATTACK)) server_4002ebf0(self, nullptr, COND_PROJECTILE_ATTACK);
        server_4002ebf0(self, nullptr, COND_CLIMB_MODE);
    }
    if (!in(ROUTE_BLOCKED_ATTACK)) server_4002ebf0(self, nullptr, COND_ROUTE_BLOCKED_ATTACK);
}

int __fastcall take_damage(Habitant* self, void*, void* damage) {
    constexpr unsigned AMOUNT = 0x30;
    const int lost = COCOONS - self->cocoons;
    if (!self->cocoon || lost < 0 || lost >= self->share_count) return server_400f8740(self, nullptr, damage);
    float& amount = field<float>(damage, AMOUNT);
    const float whole = amount;
    amount = whole * self->shares[lost];
    const int taken = server_400f8740(self, nullptr, damage);
    amount = whole;
    return taken;
}

const char* __cdecl class_name() { return CLASS; }
const char* __fastcall ai_class_name(void*, void*) { return mind.owner(); }
bool __fastcall schedules_loaded(void*, void*) { return mind.loaded; }
int __fastcall last_event(void*, void*) { return mind.last_event; }
void* __fastcall id_space(void*, void*) { return mind.space(); }
const char* __fastcall slot_name(void*, void*, int id) { return mind.slot_name(id); }

void* make_capture(Habitant* self) {
    auto* capture = static_cast<Capture*>(server_401d3890(sizeof(Capture)));
    if (!capture) return nullptr;
    server_4065d8b0(capture, nullptr, self, true, false);
    *reinterpret_cast<void**>(capture) = capture_table.pointer();
    capture->holding = false;
    return capture;
}

void __fastcall spawn(Habitant* self, void*) {
    server_403e1db0(self, nullptr);
    ask(self, 449);
    field<void*>(self, SNATCH) = make_capture(self);
    self->assist_count = 0;
    for (int i = 1; i <= ASSISTS; ++i) {
        char name[] = "teleport_assist_00";
        name[sizeof(name) - 2] = static_cast<char>('0' + i);
        if (void* point = server_401523e0(data_40cb3740, nullptr, nullptr, name, nullptr, nullptr, nullptr, nullptr)) self->assists[self->assist_count++] = rope::origin(point);
    }
    alive_one = self;
}

void* __fastcall destroy(Habitant* self, void*, int flags);

void* __fastcall create(Factory*, void*, const char* name) {
    auto* self = static_cast<Habitant*>(server_400ffe30(sizeof(Habitant)));
    if (!self) return nullptr;
    server_40489760(self, nullptr);
    *reinterpret_cast<void**>(self) = table.pointer();
    mind.learn(SCHEDULES, TASKS, CONDITIONS, ACTIVITIES, EVENTS, TEXTS);
    forget_hung(self);
    self->fallen_count = self->assist_count = self->share_count = self->line_count = 0;
    self->next_look = 0;
    self->cocoons = COCOONS;
    self->cocoon = self->cocoon_shown = self->redraw = false;
    self->last_life = self->last_line = -1;
    self->reach = 0;
    self->climb_angles = CLIMB_ANGLES;
    self->keys = 0;
    self->keys_needed = 3;
    self->minigame = self->set_free = self->phase = false;
    self->target_seen = {};
    self->high = 300;
    return finish(self, name);
}
int __fastcall size(Factory*, void*) { return sizeof(Habitant); }

SERVER(40489830, void*, __fastcall, (void* self, void*, int flags));  // CNPC_NormalMonster: destructor
void* __fastcall destroy(Habitant* self, void*, int flags) {
    if (alive_one == self) alive_one = nullptr;
    return server_40489830(self, nullptr, flags);
}

void* const factory_table[] = {reinterpret_cast<void*>(create), reinterpret_cast<void*>(server_40271a10), reinterpret_cast<void*>(size)};
Factory factory = {factory_table};

// --- Commands: of the map (point_servercommand) and of the client of a hung player ---

void __cdecl battle_prepare() {
    if (void* player = server_40187800()) rope::command(player, "cc_pestis_minigame_ui 0");
}
void __cdecl cocoon_break() {
    if (alive_one && !is_dead(alive_one)) hit_cocoon(alive_one);
}
void __cdecl key_input() {
    if (!alive_one || is_dead(alive_one) || !alive_one->minigame) return;
    void* player = server_40187800();
    if (!player || !is_hung(alive_one, player)) return;
    ++alive_one->keys;
    act(player, "HangAttack");
}
void __cdecl process_teleport() {
    void* player = server_40187800();
    if (alive_one && player && rope::is_player(player)) bring_back(alive_one, player);
}
void __cdecl motion_load() { tell_all("cc_set_sub_weapon linkrope 1;ammo_linkrope_change_infinite;cc_modify_motion_mdl_by_cutscene meer;"); }
void done(const char* what) {
    void* player = server_40187800();
    if (player && rope::is_player(player)) server_4035faa0(server_40537ed0(player, nullptr), what);
}
void __cdecl title_bell() { done("habitant_rope_bell"); }
void __cdecl title_move() { done("habitant_rope_move"); }

struct { const char* name; void(__cdecl* run)(); } constexpr COMMANDS[] = {
    {"habitant_battle_prepare", battle_prepare}, {"habitant_cocoon_break", cocoon_break}, {"habitant_key_input", key_input},
    {"habitant_process_teleport", process_teleport}, {"habitant_rope_motion_load", motion_load}, {"title_habitant_rope_bell", title_bell},
    {"title_habitant_rope_move", title_move},
};
}  // namespace

bool habitant::is_rope_target(void* monster) { return *static_cast<void**>(monster) == table.pointer() && static_cast<Habitant*>(monster)->rope_target; }

habitant::Hold habitant::nearest_hold(void* monster, Vector from) {
    constexpr const char* HOLDS[PLACES] = {"Attachment_Hang_00", "Attachment_Hang_01", "Attachment_Hang_02", "Attachment_Hang_03"};
    constexpr int FIRST_PART = 0x12;
    Hold best;
    float nearest = 99999.0f;
    for (int i = 0; i < PLACES; ++i) {
        const int attachment = server_400d44a0(monster, nullptr, HOLDS[i]);
        if (attachment == -1) continue;
        Vector at, angles;
        server_400cfce0(monster, nullptr, attachment, &at, &angles);
        const float distance = length(rope::flat(at - from));
        if (distance <= nearest) nearest = distance, best = {attachment, FIRST_PART + i, at};
    }
    return best;
}

// Entry of the global constructors that adds the factory of npc_normal_monster.
SERVER(40a037d0, void, __cdecl, (void));
SLOT(40a3a0e0, void, __cdecl, (void)) {
    server_40a037d0();
    table.copy(&data_40b63e7c);
    table.set(DESTRUCTOR, destroy);
    table.set(CLASS_NAME, class_name);
    table.set(SPAWN, spawn);
    table.set(TAKE_DAMAGE, take_damage);
    table.set(ANIM_EVENT, on_event);
    table.set(THINK, think);
    table.set(SELECT_SCHEDULE, select_schedule);
    table.set(START_TASK, start_task);
    table.set(RUN_TASK, run_task);
    table.set(TRANSLATE_SCHEDULE, translate_schedule);
    table.set(AI_CLASS_NAME, ai_class_name);
    table.set(SCHEDULES_LOADED, schedules_loaded);
    table.set(INTERRUPTS, choose_interrupts);
    table.set(LAST_EVENT, last_event);
    table.set(TASK_NAME, slot_name);
    table.set(ID_SPACE, id_space);
    capture_table.copy(&data_40bd92ac);
    capture_table.set(SNATCH_EVENT, capture_event);
    capture_table.set(SNATCH_TAKEN, captured);
    capture_table.set(SNATCH_END, end_capture);
    capture_table.set(SNATCH_ACTION, capture_action);
    capture_table.set(SNATCH_LET_GO, let_go);
    add_factory(&factory, NAME);
    int next = 0;
    for (const auto& c : COMMANDS) server_408bc430(&commands[next++], nullptr, c.name, reinterpret_cast<void*>(c.run), "", 0, nullptr);
}
