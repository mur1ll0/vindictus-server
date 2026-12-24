// CNPC_Eochaid of the NA server (1808a3220 to 1808ab400). Infected, he moves with other activities and a parasite covers his
// neck: hooks on it, kept tight, tear it off. He also climbs the cliff of the map, with the players who hold on his back.
#include "../include/eochaid.h"
#include "../include/chain_chests.h"
#include "../include/duel_loss.h"
#include "../include/blast.h"
#include "../include/sky_arrow.h"
#include "../../client-native/include/anim_events.h"

namespace {
using namespace entity;
using namespace npc;
using namespace eochaid;
using blast::data_40f85c68;  // Zero
using blast::server_4003d580;
using blast::server_402c98b0;

SERVER(4010ceb0, void, __fastcall, (void* entity, void*, const Vector* position));
SERVER(4010cfe0, void, __fastcall, (void* entity, void*, const Vector* angles));
SERVER(4010d170, void, __fastcall, (void* entity, void*, const Vector* position));   // From its parent
SERVER(4010d210, void, __fastcall, (void* entity, void*, const Vector* angles));     // From its parent
SERVER(4010cb60, void, __fastcall, (void* entity, void*, int type, int collide));    // Way of moving
SERVER(40118370, void, __fastcall, (void* entity, void*, int group));                // Collision group
SERVER(40136190, void, __fastcall, (void* collision, void*, int solid));
SERVER(40135f40, void, __fastcall, (void* collision, void*, int flags));
SERVER(40115b40, void, __fastcall, (void* entity, void*));                           // Its collision rules changed
SERVER(401178b0, void, __fastcall, (void* entity, void*, unsigned flags));           // Adds flags
SERVER(40117900, void, __fastcall, (void* entity, void*, unsigned flags));           // Removes
SERVER(40117950, void, __fastcall, (void* entity, void*));                           // Removes them all
SERVER(401179f0, void, __fastcall, (void* entity, void*, unsigned effects));         // Sets the effects
SERVER(40117a30, void, __fastcall, (void* entity, void*, unsigned effects));         // Adds
SERVER(40088d00, void, __fastcall, (void* navigator, void*, int activity));          // Movement activity
SERVER(400cfef0, void*, __fastcall, (void* self, void*));                            // Its model
SERVER(400d8850, float, __fastcall, (void* self, void*, void* model, const char* parameter, float value));
SERVER(403a5bc0, void, __fastcall, (void* self, void*, const Vector* to));           // Turns to a place
SERVER(400d44a0, int, __fastcall, (void* self, void*, const char* attachment));
SERVER(400cfce0, bool, __fastcall, (void* self, void*, int attachment, Vector* at, Vector* angles));
SERVER(400d3ca0, int, __fastcall, (void* self, void*, const char* bone));
SERVER(400d3cc0, void, __fastcall, (void* self, void*, int bone, Vector* at, Vector* angles));
SERVER(400d3430, int, __fastcall, (void* self, void*, const char* sequence));
SERVER(400e2440, void, __fastcall, (void* self, void*, int group, int value));       // Shows a part of the model
SERVER(40027c80, void, __fastcall, (void* ray, void*, const Vector* from, const Vector* to, const Vector* least, const Vector* most));
SERVER(400c87b0, void*, __fastcall, (void* filter, void*, void* walker, bool only_the_map, void* ignored, int group));  // CTraceFilterNav: constructor
SERVER_DATA(40d6ee78, void*);                                                        // Traces of the engine
SERVER(403a5860, void*, __fastcall, (void* self, void*));                            // Mode now
SERVER(403cebc0, void*, __fastcall, (void* self, void*, const char* mode));
SERVER(401ff0e0, void, __fastcall, (void* mode, void*, int condition));
SERVER(403a6320, void, __fastcall, (void* self, void*));                             // CHeroes_AI_BaseActor: 795
SERVER(403ace10, bool, __fastcall, (void* self, void*));                             // 389
SERVER(403b3ba0, void, __fastcall, (void* self, void*, int rope));                   // 776
SERVER(403ab430, int, __fastcall, (void* self, void*, int activity));                // 332
SERVER(403a4440, void, __fastcall, (void* self, void*, void* damage, void* target)); // 70
SERVER(403e0680, void, __fastcall, (void* self, void*, void* damage));               // 75
SERVER(403ba0d0, void, __fastcall, (void* self, void*));                             // 828: a weak point broke
SERVER(403b8e30, int*, __fastcall, (void* self, void*));                             // The weak point being broken
SERVER(403d3350, void, __fastcall, (void* self, void*));
SERVER(403a5e30, void, __fastcall, (void* self, void*));
SERVER(403c31d0, void, __fastcall, (void* self, void*));
SERVER(403c57f0, bool, __fastcall, (void* self, void*, int hitbox));                 // It is in a weak point
SERVER(402c9e10, void, __cdecl, (void));                                             // Begins and ends a blow
SERVER(402ca380, void, __cdecl, (void));
SERVER(402cac40, void*, __fastcall, (void* damage, void*, void* by, void* from, float amount, int type));
SERVER(408bcca0, const char*, __fastcall, (void* text, void*));
SERVER(408bce60, const char*, __fastcall, (void* text, void*));
SERVER(40994755, int, __cdecl, (const char* a, const char* b));                      // Without case
SERVER(400fd1b0, void*, __fastcall, (void* player, void*));                          // Weapon in hand
SERVER(4086c040, void, __fastcall, (void* weapon, void*, int kind));                 // What the hook holds
SERVER(40865bb0, void*, __fastcall, (void* handle, void*, void* entity));
SERVER(40540170, void, __fastcall, (void* player, void*, Vector at, Vector angles)); // To a place where the player fits
SERVER(405380a0, void*, __fastcall, (void* player, void*));                          // State of the actions
SERVER(407ef540, bool, __fastcall, (void* state, void*, const char* action, int, bool));
SERVER(40537ed0, int, __fastcall, (void* player, void*));
SERVER(4035faa0, void, __cdecl, (int player, const char* what));
SERVER(40658280, void, __cdecl, (void* player, const Vector* direction, float mass, float up, float speed, const char* begin, const char* end));
SERVER(408b88c0, int, __cdecl, (char* out, int size, const char* format, ...));
SERVER(408ef790, void, __cdecl, (const Vector* angles, Vector* forward));
SERVER(40114ff0, bool, __cdecl, (void));                                             // Models can be loaded late
SERVER(40115000, void, __cdecl, (bool));
SERVER(40114940, int, __cdecl, (const char* model, bool));
SERVER(406a5920, void*, __cdecl, (const char* entity, int index));                   // Creates one of the map
SERVER(401d3890, void*, __cdecl, (unsigned bytes));
SERVER(408b9e00, void, __fastcall, (void* variable, void*, int value));
SERVER(402f9b60, void, __cdecl, (void* entity));                                     // Removes it
SERVER(406abec0, void*, __cdecl, (void* entity, int));                               // A physics prop like it
SERVER(401034f0, int, __fastcall, (void* entity, void*));
SERVER(40275f20, void, __fastcall, (void* prop, void*, int kind, float));
SERVER(40118100, void*, __fastcall, (void* entity, void*, void* think, float, const char*));
SERVER(401181b0, void, __fastcall, (void* entity, void*, float when, const char*));
SERVER(4010d500, void, __fastcall, (void* entity, void*));                           // Fades and goes
SERVER(4065d8b0, void*, __fastcall, (void* self, void*, void* owner, bool, bool));   // SnatchControllerNPC: constructor
SERVER(4065c420, void, __fastcall, (void* self, void*, const char* attack));         // An attack that holds
SERVER(4065c440, bool, __fastcall, (void* self, void*, const char* attack));
SERVER(4065c3b0, void, __fastcall, (void* self, void*, void*, void* player));
SERVER(4065d740, bool, __fastcall, (void* self, void*, void* player, bool last));
SERVER(4065dc90, bool, __fastcall, (void* self, void*, const anim_event::Event* event));
SERVER_DATA(40bd92ac, void*);                                                        // Its virtual table
SERVER_DATA(40c1692c, void*);                                                        // That of CWeaponHookshot
SERVER_DATA(40d6ee58, void*);                                                        // Variables of the console

// Virtual slots.
constexpr int HIT = 64, DEAL_DAMAGE = 70, KILLED = 75, TRANSLATE_ACTIVITY = 332, RESISTS = 389, ROPE_HIT = 429, ROPE_EVENT = 431,
              GOING_DOWN = 651, BREAKS_WHILE_RESISTING = 765, PLAY_SEQUENCE = 770, ROPE_GONE = 776, POINT_BREAKS = 792, POINT_BROKEN_1 = 793, POINT_BROKEN_2 = 794,
              POINT_FULL = 795, POINT_BROKEN = 828, POINT_DAMAGE = 829, TIGHT_ROPE = 855;
constexpr int ANGLES = 19, SET_MODEL = 28, ENTITY_SPAWN = 26, CHANGE_TEAM = 110, SHOW_WEAPON = 340, ADD_STATUS = 224, ALL_SET = 449, SET_POSITION = 37, SET_VELOCITY = 41,
              SET_MASS = 13, WAKE = 2, FIND_VARIABLE = 8, SNATCH_SLOTS = 26, SNATCH_TAKE = 2, SNATCH_EVENT = 6, SNATCH_SAVED = 13, SNATCH_LET_GO = 21;
// Fields.
constexpr unsigned MOVE_TYPE = 0xf4, PARENT = 0xf8, COLLISION = 0x104, SOLID_FLAGS = 0x134, SOLID = 0x139, FLAGS = 0xbc, EFFECTS = 0x6c, GROUP = 0x218, PHYSICS = 0x21c,
                   HEIGHT = 0xb8d, MEMORY = 0xe7c, POINT = 0x1bd4, POINT_BUSY = 0x1bcc, VARIATION = 0x1764, FACING_STOPS = 0x5c, PLAYER_ACTIVITY = 0xe98,
                   PRESSED = 0xe50, HOOK_MONSTER = 0x8d8, HOOK_PROP = 0x8dc, HOOK_ITEM = 0x7f8, AMOUNT = 0x30, POINT_AMOUNT = 0x48, ATTACK = 0x60, HITGROUP = 0x44,
                   HITBOX = 0x50, ENTITY = 0x3fff, NOBODY = 0xffffffff;

constexpr int GET_PATH_TO_SAVEPOSITION = 0x29, WEAKPOINT_FLINCH_DURING = 0x9b, RUN = 0xb, THROWS_HOOK = 0x4aa, NOT_SOLID = 4, LEAVE_MODE = 100000, HOLDS_PROP = 2,
              SNATCH_COMMAND = 0xbc, NORMAL_HOOKS = 3, KEY_USE = 0x20, IN_COVER = 2, RIDER = 0x19, DEBRIS = 0xb, NO_SHADOW = 0x10, IS_IN_VEHICLE = 0x4000, PHYSICAL = 6;
constexpr unsigned GROUND = 0x202440b;
constexpr float ROPE_LASTS = 3.0f, RADIUS = 300.0f, FOV = 45.0f, NEAR = 50.0f, SEATED = 0.2f, FADES = 20.0f;
constexpr Vector JUMP = {0, -700, -1392}, TO_CLIFF = {0, 90, 0}, FROM_CLIFF = {0, -90, 0};
constexpr Vector LANDINGS[Eochaid::SEATS] = {{-11, 347, -354}, {-22, 334, -354}, {-26, 337, -354}, {106, 364, -354}, {132, 317, -354},
                                             {33, 272, -354},  {276, 384, -354}, {-31, 427, -304}, {27, 311, -304}};

constexpr const char *CLASS = "CNPC_Eochaid", *TAIL = "eochaid_attack_tail_snatch", *TAIL_BLAST = "eochaid_attack_tail_explosion", *HOOKSHOT = "hookshot",
                     *SHOT = "effects/monster/S3_eochaid/shot_during.efx", *SHOT_HITS = "effects/monster/S3_eochaid/shot_hit.efx",
                     *INVINCIBLE = "status_eochaid_invincible";

constexpr Named SCHEDULES[] = {{"SCHED_EOCHAID_CLIFF_HANGING", CLIFF_HANGING}, {"SCHED_EOCHAID_WEAKPOINT_BREAK", WEAKPOINT_BREAK},
                               {"SCHED_EOCHAID_DUEL_LOSE_DAMAGE", DUEL_LOSS}};
constexpr Named TASKS[] = {
    {"TASK_EOCHAID_HURRY_TO_JUMP_POINT", HURRY}, {"TASK_EOCHAID_JUMP_POINT_FACING", JUMP_POINT_FACING}, {"TASK_EOCHAID_CLIMB_BEGIN", CLIMB_BEGIN},
    {"TASK_EOCHAID_CLIMB_DURING", CLIMB_DURING}, {"TASK_EOCHAID_CLIMB_ATTACK", CLIMB_ATTACK}, {"TASK_EOCHAID_CLIMB_END_BEGIN", CLIMB_END_BEGIN},
    {"TASK_EOCHAID_CLIMB_END", CLIMB_END}, {"TASK_EOCHAID_CLIMB_LAND", CLIMB_LAND}, {"TASK_EOCHAID_CLIMB_ANGLE_VERIFY", ANGLE_VERIFY},
    {"TASK_EOCHAID_WEAKPOINT_BREAK_BEGIN", BREAK_BEGIN}, {"TASK_EOCHAID_WEAKPOINT_BREAK_DURING", BREAK_DURING}, {"TASK_EOCHAID_WEAKPOINT_BREAK_END", BREAK_END},
    {"TASK_EOCHAID_DUEL_LOSE_DAMAGE", DO_DUEL_LOSS}};
constexpr Named CONDITIONS[] = {{"COND_EOCHAID_HANGING_MOVE", COND_HANGING}, {"COND_EOCHAID_WEAKPOINT_BREAK", COND_BREAK}, {"COND_EOCHAID_DUEL_LOSE_DAMAGE", COND_DUEL_LOSS}};

// Each activity and the one that takes its place while he is infected.
int dominated_begin, dominated_during, dominated_end, changed[26];
constexpr struct { int number; const int* named; } CHANGES[26] = {
    {1, nullptr}, {RUN, nullptr}, {0x2b, nullptr}, {0x2c, nullptr}, {0x542, nullptr}, {0x544, nullptr}, {0x540, nullptr}, {0x541, nullptr}, {0x543, nullptr},
    {0x545, nullptr}, {0x546, nullptr}, {0x547, nullptr}, {0x548, nullptr}, {0x549, nullptr}, {0x54a, nullptr}, {0x555, nullptr}, {0x557, nullptr}, {0x554, nullptr},
    {0x556, nullptr}, {0, &dominated_begin}, {0, &dominated_during}, {0, &dominated_end}, {0x54e, nullptr}, {0x54f, nullptr}, {0x54c, nullptr}, {0x54d, nullptr}};
enum : int { IDLE_CHANGED = 0, RUN_CHANGED = 1 };
int act_begin, act_during, act_attack, act_action, act_end_begin, act_end, act_land, act_break_begin, act_break_during, act_break_end;
constexpr Number ACTIVITIES[] = {
    {"ACT_HEROES_DOMINATED_BEGIN", &dominated_begin}, {"ACT_HEROES_DOMINATED_DURING", &dominated_during}, {"ACT_HEROES_DOMINATED_END", &dominated_end},
    {"ACT_IDLE_CHANGE_01", &changed[0]}, {"ACT_RUN_CHANGE_01", &changed[1]}, {"ACT_TURN_LEFT_CHANGE_01", &changed[2]}, {"ACT_TURN_RIGHT_CHANGE_01", &changed[3]},
    {"ACT_HEROES_SMALL_FLINCH_BACK_CHANGE_01", &changed[4]}, {"ACT_HEROES_SMALL_FLINCH_BOTTOM_CHANGE_01", &changed[5]},
    {"ACT_HEROES_SMALL_FLINCH_LEFT_CHANGE_01", &changed[6]}, {"ACT_HEROES_SMALL_FLINCH_RIGHT_CHANGE_01", &changed[7]},
    {"ACT_HEROES_SMALL_FLINCH_UP_CHANGE_01", &changed[8]}, {"ACT_HEROES_BIG_FLINCH_LEFT_DOWN_CHANGE_01", &changed[9]},
    {"ACT_HEROES_BIG_FLINCH_RIGHT_DOWN_CHANGE_01", &changed[10]}, {"ACT_HEROES_BIG_FLINCH_FRONT_DOWN_CHANGE_01", &changed[11]},
    {"ACT_HEROES_BIG_FLINCH_BACK_DOWN_CHANGE_01", &changed[12]}, {"ACT_HEROES_BIG_FLINCH_UP_DOWN_CHANGE_01", &changed[13]},
    {"ACT_HEROES_BIG_FLINCH_BOTTOM_DOWN_CHANGE_01", &changed[14]}, {"ACT_HEROES_DOWN_BACK_IDLE_CHANGE_01", &changed[15]},
    {"ACT_HEROES_DOWN_FRONT_IDLE_CHANGE_01", &changed[16]}, {"ACT_HEROES_DOWN_BACK_TO_IDLE_CHANGE_01", &changed[17]},
    {"ACT_HEROES_DOWN_FRONT_TO_IDLE_CHANGE_01", &changed[18]}, {"ACT_HEROES_DOMINATED_BEGIN_CHANGE_01", &changed[19]},
    {"ACT_HEROES_DOMINATED_DURING_CHANGE_01", &changed[20]}, {"ACT_HEROES_DOMINATED_END_CHANGE_01", &changed[21]},
    {"ACT_HEROES_DIE_FRONT_CHANGE_01", &changed[22]}, {"ACT_HEROES_DIE_BACK_CHANGE_01", &changed[23]}, {"ACT_HEROES_DIE_LEFT_CHANGE_01", &changed[24]},
    {"ACT_HEROES_DIE_RIGHT_CHANGE_01", &changed[25]}, {"ACT_HEROES_WEAK_BROKEN_BEGIN", &act_break_begin}, {"ACT_HEROES_WEAK_BROKEN_DURING", &act_break_during},
    {"ACT_HEROES_WEAK_BROKEN_END", &act_break_end}, {"ACT_EOCHAID_CLIMB_BEGIN", &act_begin}, {"ACT_EOCHAID_CLIMB_DURING", &act_during},
    {"ACT_EOCHAID_CLIMB_ATTACK", &act_attack}, {"ACT_EOCHAID_CLIMB_ACTION", &act_action}, {"ACT_EOCHAID_CLIMB_END_BEGIN", &act_end_begin},
    {"ACT_EOCHAID_CLIMB_END", &act_end}, {"ACT_EOCHAID_CLIMB_LAND", &act_land}};

int on_break, on_point, on_lose, on_change_set, on_cam, on_mounting, on_dismounting, on_dismount_all, on_throw, on_hanging, on_mode, on_submodel, on_random_mode, on_next, on_sky, on_sky_off, on_hard_sky;
constexpr Number EVENTS[] = {
    {"AE_WEAKPOINT_BREAK", &on_break}, {"AE_WEAKPOINT_EVENT", &on_point}, {"AE_SET_LOSE_DAMAGE_AFTER_SEQUENCE", &on_lose}, {"AE_SET_ACTIVITY_CHANGE_SET", &on_change_set},
    {"AE_EOCHAID_RIDING_CAM", &on_cam}, {"AE_EOCHAID_MOUNTING", &on_mounting}, {"AE_EOCHAID_DISMOUNTING", &on_dismounting}, {"AE_EOCHAID_DISMOUNT_ALL", &on_dismount_all},
    {"AE_EOCHAID_THROW_AWAY_RIDERS", &on_throw}, {"AE_EOCHAID_HANGING_MODE", &on_hanging}, {"AE_EOCHAID_FORCE_AI_MODE", &on_mode},
    {"AE_EOCHAID_SUBMODEL_CHANGE", &on_submodel}, {"AE_EOCHAID_RANDOM_CHANGE_MODE", &on_random_mode}, {"AE_PLAY_NEXT_SEQUENCIAL_SEQUENCE", &on_next},
    {"AE_EOCHAID_NORMAL_ENV_BALISTA_ON", &on_sky}, {"AE_EOCHAID_NORMAL_ENV_BALISTA_OFF", &on_sky_off}, {"AE_EOCHAID_HARD_ENV_BALISTA_ON", &on_hard_sky}};
constexpr const char *SKY = "eochaid_sky_manager", *HARD_SKY = "eochaid_sky_manager_hard";  // Launchers of the map (sky_arrow.cpp)
unsigned last_born = NOBODY;

constexpr const char* TEXTS[] = {
    "\n\tSchedule\n\t\tSCHED_EOCHAID_CLIFF_HANGING\tTasks\t\tTASK_GET_PATH_TO_SAVEPOSITION\t0\t\tTASK_EOCHAID_HURRY_TO_JUMP_POINT\t0\t\tTASK_WAIT_FOR_MOVEMENT\t0"
    "\t\tTASK_STOP_MOVING\t0\t\tTASK_EOCHAID_JUMP_POINT_FACING\t0\t\tTASK_EOCHAID_CLIMB_ANGLE_VERIFY\t0\t\tTASK_EOCHAID_CLIMB_BEGIN\t0"
    "\t\tTASK_EOCHAID_CLIMB_DURING\t0\t\tTASK_EOCHAID_CLIMB_ATTACK\t0\t\tTASK_EOCHAID_CLIMB_END_BEGIN\t0\t\tTASK_EOCHAID_CLIMB_END\t0"
    "\t\tTASK_EOCHAID_CLIMB_LAND\t0\tInterrupts\n",
    "\n\tSchedule\n\t\tSCHED_EOCHAID_WEAKPOINT_BREAK\tTasks\t\tTASK_EOCHAID_WEAKPOINT_BREAK_BEGIN\t0\t\tTASK_EOCHAID_WEAKPOINT_BREAK_DURING\t0"
    "\t\tTASK_EOCHAID_WEAKPOINT_BREAK_END\t0\tInterrupts\n",
    "\n\tSchedule\n\t\tSCHED_EOCHAID_DUEL_LOSE_DAMAGE\tTasks\t\tTASK_EOCHAID_DUEL_LOSE_DAMAGE\t\t0\tInterrupts\t\tCOND_HEROES_FORCE_FLINCH\n"};

using Loss = npc::DuelLoss<COND_DUEL_LOSS, DUEL_LOSS, DO_DUEL_LOSS>;
Mind mind(CLASS);
Table<SLOTS> table;
Table<SNATCH_SLOTS> tail_table;

bool same(const char* a, const char* b) { return !server_40994755(a, b); }
bool contains(const char* text, const char* word) {
    for (; *text; ++text) {
        const char *a = text, *b = word;
        while (*b && *a == *b) ++a, ++b;
        if (!*b) return true;
    }
    return false;
}
Vector turned(float yaw) {
    const Vector angles = {0, yaw, 0};
    Vector forward;
    server_408ef790(&angles, &forward);
    return forward;
}
void* collision(void* entity) { return static_cast<unsigned char*>(entity) + COLLISION; }
void set_solid_flag(void* entity, bool on) {
    const int flags = field<unsigned short>(entity, SOLID_FLAGS);
    server_40135f40(collision(entity), nullptr, on ? flags | NOT_SOLID : flags & ~NOT_SOLID);
    server_40115b40(entity, nullptr);
}
void leave_mode_for(void* self, const char* mode) {
    void* now_in = server_403a5860(self, nullptr);
    if (!now_in || now_in == server_403cebc0(self, nullptr, mode)) return;
    server_401ff0e0(now_in, nullptr, LEAVE_MODE);
    ask(self, CHANGE_MODE, mode);
}

// --- The hooks in the parasite ---

void forget_hooks(Eochaid* self) { self->heavy.count = self->normal.count = 0; }
bool enough_hooks(const Eochaid* self) { return self->heavy.count > 0 || self->normal.count >= NORMAL_HOOKS; }

void add(Hooks& hooks, int rope, void* player) {
    if (hooks.count < Hooks::MOST) hooks.all[hooks.count++] = {rope, rope::handle_of(player), now()};
}
void remove(Hooks& hooks, int rope) {
    for (int i = 0; i < hooks.count; ++i) {
        if (hooks.all[i].rope != rope) continue;
        for (--hooks.count; i < hooks.count; ++i) hooks.all[i] = hooks.all[i + 1];
        return;
    }
}
bool tighten(Hooks& hooks, void* player) {
    for (int i = 0; i < hooks.count; ++i) {
        if (rope::from_handle(hooks.all[i].player) != player) continue;
        hooks.all[i].tightened = now();
        return true;
    }
    return false;
}
int tight(const Hooks& hooks) {
    int count = 0;
    for (int i = 0; i < hooks.count; ++i) count += now() - hooks.all[i].tightened < ROPE_LASTS;
    return count;
}

// The hook of the players, by its item: `hookshot_eochaid` or `hookshot_eochaid_normal`.
Hooks* hooks_of(Eochaid* self, void* player) {
    void* weapon = server_400fd1b0(player, nullptr);
    if (!weapon || *static_cast<void**>(weapon) != &data_40c1692c) return nullptr;
    const char* item = server_408bce60(static_cast<unsigned char*>(weapon) + HOOK_ITEM, nullptr);
    return !item ? nullptr : contains(item, "eochaid_normal") ? &self->normal : contains(item, "eochaid") ? &self->heavy : nullptr;
}

void __fastcall rope_hits(Eochaid* self, void*, void* player, void* trace, int rope) {  // 1808a9370
    void* captured = field<void*>(self, SNATCH);
    if (!player || !rope::is_player(player) || !trace || (captured && field<int>(captured, 0x14) > 0) || self->change_set < 1) return;
    if (field<int>(player, PLAYER_ACTIVITY) != THROWS_HOOK || !server_403c57f0(self, nullptr, field<int>(trace, HITBOX))) return;
    Hooks* hooks = hooks_of(self, player);
    if (!hooks) return;
    add(*hooks, rope, player);
    alignas(8) unsigned char damage[blast::DAMAGE_SIZE];
    const Vector up = {0, 0, 1};
    server_402c9e10();
    server_402cac40(damage, nullptr, player, player, 1.0f, 0);
    field<float>(damage, POINT_AMOUNT) = 0.0f;
    server_402c98b0(damage, nullptr, HOOKSHOT);
    field<int>(trace, HITGROUP) = 0;
    ask(self, HIT, static_cast<void*>(damage), &up, trace);
    server_402ca380();
    server_4003d580(damage, nullptr);
    self->pulled = enough_hooks(self);
}

void __fastcall rope_event(Eochaid* self, void*, void* player, const char* word) {
    if (player && word && same(word, "taut_back") && !tighten(self->heavy, player)) tighten(self->normal, player);
}

void __fastcall rope_gone(Eochaid* self, void*, int rope) {
    remove(self->heavy, rope);
    remove(self->normal, rope);
    server_403b3ba0(self, nullptr, rope);
}

bool __fastcall tight_rope(void*, void*) { return true; }
bool __fastcall breaks_while_resisting(void*, void*) { return true; }

bool __fastcall resists(Eochaid* self, void*) {
    if (!self->pulled) return server_403ace10(self, nullptr);
    self->pulled = false;
    return false;
}

void __fastcall point_damage(Eochaid* self, void*, int point, float amount, void* damage) {
    if (point || !enough_hooks(self)) return;
    const char* attack = server_408bcca0(static_cast<unsigned char*>(damage) + ATTACK, nullptr);
    if (attack && same(attack, HOOKSHOT)) field<float>(damage, POINT_AMOUNT) = amount + 10.0f;
}

void __fastcall point_full(Eochaid* self, void*) {  // 1808a9650
    server_403a6320(self, nullptr);
    if (field<int>(self, POINT)) return;
    if (enough_hooks(self)) server_4002e6e0(self, nullptr, COND_BREAK);
    else forget_hooks(self);
}

void __fastcall point_breaks(Eochaid* self, void*) {  // 1808a9700
    field<bool>(self, POINT_BUSY) = false;
    int* point = server_403b8e30(self, nullptr);
    if (!point) return;
    *point = 0;
    server_403d3350(self, nullptr);
    if (field<int>(self, POINT)) server_403a5e30(self, nullptr);
    ask(self, POINT_BROKEN_1);
    ask(self, POINT_BROKEN_2);
    server_403c31d0(self, nullptr);
}

void __fastcall point_broken(void*, void*) {}  // Only when the animation says so (AE_WEAKPOINT_BREAK)

// --- The parasite ---

void hold_parasite(void* self, void* parasite) {  // 180598a90: the ropes that held him now hold what comes off
    for (int i = 1; i <= most_players(); ++i) {
        void* player = player_at(i);
        void* weapon = player ? server_400fd1b0(player, nullptr) : nullptr;
        if (!weapon || *static_cast<void**>(weapon) != &data_40c1692c || rope::from_handle(field<unsigned>(weapon, HOOK_MONSTER)) != self) continue;
        server_40865bb0(&field<unsigned>(weapon, HOOK_PROP), nullptr, parasite);
        server_4086c040(weapon, nullptr, HOLDS_PROP);
    }
}

void remove_parasite(Eochaid* self) {
    if (void* parasite = rope::from_handle(self->parasite)) server_402f9b60(parasite);
    self->parasite = NOBODY;
}

void attach_parasite(Eochaid* self, const char* model, const char* bone, const char* attachment) {  // 1808a5560
    if (!*model || !*bone || !*attachment) return;
    remove_parasite(self);
    const bool late = server_40114ff0();
    server_40115000(true);
    server_40114940(model, false);
    void* parasite = server_406a5920("tmp_anim", -1);
    if (!parasite) return server_40115000(late);
    self->parasite = rope::handle_of(parasite);
    ask(parasite, SET_MODEL, model);
    server_40118370(parasite, nullptr, 1);
    server_4010cb60(parasite, nullptr, 0, 0);
    server_40136190(collision(parasite), nullptr, 0);
    server_40135f40(collision(parasite), nullptr, field<unsigned short>(parasite, SOLID_FLAGS) | NOT_SOLID);
    server_40117a30(parasite, nullptr, NO_SHADOW);
    ask(parasite, ENTITY_SPAWN);
    server_40115000(late);
    const int from = server_400d44a0(self, nullptr, attachment), to = server_400d3ca0(parasite, nullptr, bone);
    if (from != -1 && to != -1) {
        Vector neck, own, angles;
        server_400cfce0(self, nullptr, from, &neck, &angles);
        server_400d3cc0(parasite, nullptr, to, &own, &angles);
        const Vector at = rope::origin(parasite) - own + neck;
        server_4010d170(parasite, nullptr, &at);
        server_4010cfe0(parasite, nullptr, ask<const Vector*>(self, ANGLES));
        ask(parasite, SET_PARENT, static_cast<void*>(self), from, -1);
    }
    hold_parasite(self, parasite);
}

float any_side() { return static_cast<float>(any_of(2001)) / 1000.0f - 1.0f; }

void detach_parasite(Eochaid* self, float distance, float speed, float spin, float mass) {  // 1808a51a0
    void* parasite = rope::from_handle(self->parasite);
    if (!parasite) return;
    const Vector from = rope::origin(parasite), angles = *ask<const Vector*>(self, ANGLES);
    const bool late = server_40114ff0();
    server_40115000(true);
    void* prop = server_406abec0(parasite, 1);
    server_40115000(late);
    remove_parasite(self);
    if (!prop) return;
    ask(prop, CHANGE_TEAM, server_401034f0(self, nullptr));
    server_4010cb60(prop, nullptr, PHYSICAL, 0);
    server_4010ceb0(prop, nullptr, &from);
    server_4010cfe0(prop, nullptr, &angles);
    server_40118370(prop, nullptr, DEBRIS);
    const Vector way = {angles.x + 10.0f, angles.y, angles.z};
    Vector forward;
    server_408ef790(&way, &forward);
    const Vector push = rope::unit(rope::origin(self) + forward * distance - from) * speed;
    if (void* physics = field<void*>(prop, PHYSICS)) {
        const Vector turn = rope::unit({any_side(), any_side(), any_side()}) * spin;
        ask(physics, SET_POSITION, &from, &angles, true);
        ask(physics, SET_VELOCITY, &push, &turn);
        ask(physics, SET_MASS, mass);
    }
    server_40275f20(prop, nullptr, 0, 0.0f);
    server_40118100(prop, nullptr, reinterpret_cast<void*>(server_4010d500), 0.0f, nullptr);
    server_401181b0(prop, nullptr, now() + FADES, nullptr);
}

void point_event(Eochaid* self, const anim_event::Words& words) {
    if (same(words.text(0), "attach")) {
        if (words.count() > 3) attach_parasite(self, words.text(1), words.text(2), words.text(3));
    } else if (same(words.text(0), "detach")) {
        if (words.count() > 4) detach_parasite(self, words.number(1), words.number(2), words.number(3), words.number(4));
    } else if (same(words.text(0), "duel_hold") && words.count() > 1) {
        void* variable = ask<void*>(data_40d6ee58, FIND_VARIABLE, "force_ignore_stuck_solve_velocity");
        if (variable) server_408b9e00(variable, nullptr, words.integer(1));
    }
}

// --- On his back ---

void hint(Eochaid* self, void* player, bool on) {
    const unsigned number = rope::handle_of(player) & ENTITY;
    if (number >= Eochaid::PLAYERS || self->hinted[number] == on) return;
    self->hinted[number] = on;
    rope::command(player, on ? "cc_pestis_minigame_ui 1 0" : "cc_pestis_minigame_ui 0");
}
void hide_hints(Eochaid* self) {
    for (int i = 1; i <= most_players(); ++i)
        if (void* player = player_at(i)) hint(self, player, false);
}
void show_weapon(void* player, bool on) {
    if (void* weapon = server_400fd1b0(player, nullptr)) ask(weapon, SHOW_WEAPON, on);
}
void act(void* player, const char* action) {
    if (void* state = server_405380a0(player, nullptr)) server_407ef540(state, nullptr, action, 0, true);
}
void set_height(void* player, bool on) {
    if (field<bool>(player, HEIGHT) == on) return;
    rope::mark_changed(player);
    field<bool>(player, HEIGHT) = on;
}
Seat* seat_of(Eochaid* self, void* player) {
    for (Seat& seat : self->seats)
        if (player && rope::from_handle(seat.player) == player) return &seat;
    return nullptr;
}

void see_from(Eochaid* self, void* player, bool on) {
    if (!on) return rope::command(player, "cc_camera_to_entity_attachment_off;");
    char text[128];
    server_408b88c0(text, sizeof(text), "cc_camera_to_entity_attachment_on %d ValveBiped.Anim_Attachment_CAM ValveBiped.Anim_Attachment_CAM_Target;",
                    rope::handle_of(self) & ENTITY);
    rope::command(player, text);
    server_408b88c0(text, sizeof(text), "cc_camera_to_entity_attachment_fov %f", static_cast<double>(self->riding_fov));
    rope::command(player, text);
}

void leave_seat(Eochaid* self, void* player, Seat& seat) {  // 1808a9aa0
    seat.player = NOBODY;
    seat.since = 0.0f;
    show_weapon(player, true);
    const bool in_vehicle = (field<unsigned>(player, FLAGS) & IS_IN_VEHICLE) != 0;
    server_40118370(player, nullptr, seat.group);
    server_4010cb60(player, nullptr, seat.move, 0);
    server_40136190(collision(player), nullptr, seat.solid);
    server_40135f40(collision(player), nullptr, seat.solid_flags);
    server_40117950(player, nullptr);
    server_401178b0(player, nullptr, seat.flags);
    server_401179f0(player, nullptr, seat.effects);
    set_height(player, seat.height);
    const Vector at = rope::origin(player);
    ask(player, SET_PARENT, static_cast<void*>(nullptr), -1, -1);
    server_4010ceb0(player, nullptr, &at);
    server_4010d210(player, nullptr, &data_40f85c68);
    server_40115b40(player, nullptr);
    server_40117900(player, nullptr, IS_IN_VEHICLE);
    if (in_vehicle) server_401178b0(player, nullptr, IS_IN_VEHICLE);
    hint(self, player, false);
}

void dismount(Eochaid* self, void* player) {  // 1808a60c0
    Seat* seat = seat_of(self, player);
    if (!seat) return;
    leave_seat(self, player, *seat);
    act(player, "LadderFallingDropBegin");
    rope::command(player, "cl_predict 1");
    see_from(self, player, false);
    ask(player, ADD_STATUS, INVINCIBLE, 1, player, 0, 0);
}
void dismount_all(Eochaid* self) {
    for (Seat& seat : self->seats)
        if (void* player = rope::from_handle(seat.player)) dismount(self, player);
}

void mount(Eochaid* self, void* player, int place) {  // 1808a8bf0
    Seat& seat = self->seats[place];
    char name[32];
    server_408b88c0(name, sizeof(name), "player_ladder_%02d", place + 1);
    const int attachment = server_400d44a0(self, nullptr, name);
    if (attachment == -1) return;
    seat = {rope::handle_of(player), now(), attachment, field<int>(player, GROUP), field<unsigned char>(player, MOVE_TYPE), field<unsigned char>(player, SOLID),
            field<unsigned short>(player, SOLID_FLAGS), field<unsigned>(player, FLAGS), field<unsigned>(player, EFFECTS), field<bool>(player, HEIGHT)};
    Vector at, angles;
    server_400cfce0(self, nullptr, attachment, &at, &angles);
    const Vector from = rope::origin(player);
    ask(player, TELEPORT, &from, &data_40f85c68, static_cast<const Vector*>(nullptr));
    ask(player, SET_PARENT, static_cast<void*>(self), attachment, -1);
    const Vector facing = {angles.x, 0, 0};
    server_4010d210(player, nullptr, &facing);
    server_4010ceb0(player, nullptr, &at);
    rope::command(player, "cl_predict 0");
    rope::command(player, "scaleform_fade_in 1.5");
    if (self->riding_cam) see_from(self, player, true);
    server_40118370(player, nullptr, RIDER);
    server_4010cb60(player, nullptr, 0, 0);
    server_40136190(collision(player), nullptr, 0);
    server_40135f40(collision(player), nullptr, NOT_SOLID);
    set_height(player, false);
    server_40117a30(player, nullptr, NO_SHADOW);
    server_40115b40(player, nullptr);
    act(player, "LadderIdleEochaid");  // Holds the player still by itself: the NA also turns every key but USE off
    show_weapon(player, false);
    hint(self, player, false);
    server_4035faa0(server_40537ed0(player, nullptr), "title_eochaid_climb");
}

int nearest_seat(Eochaid* self, void* player) {
    const Vector from = rope::origin(player);
    float best = 0.0f;
    int found = -1;
    for (int i = 0; i < Eochaid::SEATS; ++i) {
        if (rope::from_handle(self->seats[i].player)) continue;
        char name[32];
        server_408b88c0(name, sizeof(name), "player_ladder_%02d", i + 1);
        const int attachment = server_400d44a0(self, nullptr, name);
        if (attachment == -1) continue;
        Vector at, angles;
        server_400cfce0(self, nullptr, attachment, &at, &angles);
        const float away = rope::dot(at - from, at - from);
        if (found != -1 && away > best) continue;
        best = away;
        found = i;
    }
    return found;
}

void throw_riders(Eochaid* self) {  // 1808aae20: each one to a different place of the ledge, the nearest to it
    bool taken[Eochaid::SEATS] = {};
    for (Seat& seat : self->seats) {
        void* player = rope::from_handle(seat.player);
        if (!player) continue;
        const Vector from = rope::origin(player);
        int nearest = -1;
        float best = 0.0f;
        for (int i = 0; i < Eochaid::SEATS; ++i) {
            const Vector way = LANDINGS[i] - from;
            const float away = rope::dot(way, way);
            if (taken[i] || (nearest != -1 && away >= best)) continue;
            nearest = i;
            best = away;
        }
        leave_seat(self, player, seat);
        if (nearest != -1) {
            taken[nearest] = true;
            server_4010ceb0(player, nullptr, &LANDINGS[nearest]);
        }
        rope::command(player, "cl_predict 1");
        see_from(self, player, false);
        if (field<unsigned>(player, FLAGS) & IS_IN_VEHICLE) continue;
        const Vector away = turned(FROM_CLIFF.y);
        server_400d26d0(player, 1, SHOT, "", "");
        server_40658280(player, &away, 2000.0f, 200.0f, 1000.0f, "TakeSnatch", nullptr);
    }
}

void look_at_riders(Eochaid* self) {
    if (self->mounting || self->dismounting) {
        for (int i = 1; i <= most_players(); ++i) {
            void* player = player_at(i);
            if (!player || is_dead(player)) continue;
            const bool pressed = (field<unsigned>(player, PRESSED) & KEY_USE) != 0;
            if (const Seat* seat = seat_of(self, player)) {
                if (!self->dismounting || now() <= seat->since + SEATED) continue;
                if (pressed) dismount(self, player);
                else hint(self, player, true);
            } else if (self->mounting) {
                const Vector way = rope::flat(rope::origin(self) - rope::origin(player));
                const bool near = rope::dot(way, way) < self->mount_radius * self->mount_radius;
                const int place = near && pressed ? nearest_seat(self, player) : -1;
                if (place != -1) mount(self, player, place);
                else hint(self, player, near);
            }
        }
    }
    for (Seat& seat : self->seats) {
        void* player = rope::from_handle(seat.player);
        if (!player) continue;
        show_weapon(player, false);
        if (!is_dead(player)) continue;
        dismount(self, player);
        server_40540170(player, nullptr, JUMP, data_40f85c68);
    }
}

// --- The tail ---

Tail* tail_of(void* self) {
    void* snatch = field<void*>(self, SNATCH);
    return snatch && *static_cast<void**>(snatch) == tail_table.pointer() ? static_cast<Tail*>(snatch) : nullptr;
}

bool __fastcall tail_event(Tail* self, void*, const anim_event::Event* event) {
    if (event && event->id == SNATCH_COMMAND && !anim_event::Words(event->options).count()) return true;
    return server_4065dc90(self, nullptr, event);
}
void __fastcall tail_saved(Tail* self, void*, void* by, void* player) {
    self->saved = true;
    server_4065c3b0(self, nullptr, by, player);
}
bool __fastcall tail_lets_go(Tail* self, void*, void* player, bool last) {  // 1808a97b0
    const bool done = server_4065d740(self, nullptr, player, last);
    if (!player) return done;
    if (self->saved) {
        const Vector up = rope::origin(player) + Vector{0, 0, 100};
        ask(player, TELEPORT, &up, static_cast<const Vector*>(nullptr), static_cast<const Vector*>(nullptr));
        self->saved = false;
        return done;
    }
    void* owner = rope::from_handle(field<unsigned>(self, 4));
    if (!done || !owner || !rope::is_player(player)) return done;
    const int attachment = server_400d44a0(owner, nullptr, "snatch");
    if (attachment < 0) return false;
    Vector at, angles;
    server_400cfce0(owner, nullptr, attachment, &at, &angles);
    server_4010ceb0(player, nullptr, &at);
    const Vector away = turned(static_cast<float>(any_of(361)));
    server_400d26d0(player, 1, SHOT, "", "");
    server_40658280(player, &away, 2000.0f, 500.0f, 700.0f, "TakeSnatch", nullptr);
    self->shot = rope::handle_of(player);
    return done;
}

// The player carries the blast to where they land; until then the 1.69 keeps them tied to what throws them.
void look_at_shot(Eochaid* self) {
    constexpr float BLAST = 200.0f;
    Tail* tail = tail_of(self);
    void* player = tail && tail->shot != NOBODY ? rope::from_handle(tail->shot) : nullptr;
    if (!player || rope::from_handle(field<unsigned>(player, PARENT))) return;
    tail->shot = NOBODY;
    const Vector at = rope::origin(player);
    blast::around(self, &at, BLAST, TAIL_BLAST);
    server_400d26d0(player, 1, SHOT_HITS, "", "");
}

void __fastcall deal_damage(Eochaid* self, void*, void* damage, void* target) {
    if (!target || !rope::is_player(target)) return;
    Tail* tail = tail_of(self);
    if (tail && server_4065c440(tail, nullptr, server_408bcca0(static_cast<unsigned char*>(damage) + ATTACK, nullptr)))
        ask(tail, SNATCH_TAKE, target, "ValveBiped.Bip01", "snatch");
    else
        server_403a4440(self, nullptr, damage, target);
}

// --- His mind ---

void set_cam(Eochaid* self, const anim_event::Words& words) {
    self->riding_cam = same(words.text(0), "on");
    self->riding_fov = words.number(1);
    for (const Seat& seat : self->seats)
        if (void* player = rope::from_handle(seat.player)) see_from(self, player, self->riding_cam);
}

void __fastcall on_event(Eochaid* self, void*, const anim_event::Event* event) {
    const int id = event->id;
    bool ours = false;
    for (const Number& known : EVENTS) ours = ours || *known.id == id;
    if (!ours) return server_403d7a90(self, nullptr, event);
    const anim_event::Words words(event->options);
    const int count = words.count();
    if (id == on_break) {
        server_403ba0d0(self, nullptr);
        forget_hooks(self);
        server_403d7a90(self, nullptr, event);
    } else if (id == on_point) {
        if (count) point_event(self, words);
    } else if (id == on_lose) {
        if (count) self->lose_sequence = server_400d3430(self, nullptr, words.text(0));
    } else if (id == on_change_set) {
        if (count != 1 || (words.integer(0) != 0 && words.integer(0) != 1) || words.integer(0) == self->change_set) return;
        self->change_set = words.integer(0);
        if (self->change_set) chain_chests::open();  // Ours, not of the NA
        else chain_chests::close();
    } else if (id == on_cam) {
        if (count == 2) set_cam(self, words);
    } else if (id == on_mounting) {
        if (count != 2) return;
        self->mounting = same(words.text(0), "on");
        self->mount_radius = words.number(1);
        if (!self->mounting) hide_hints(self);
    } else if (id == on_dismounting) {
        if (count != 1) return;
        self->dismounting = same(words.text(0), "on");
        if (!self->dismounting) hide_hints(self);
    } else if (id == on_dismount_all) {
        dismount_all(self);
    } else if (id == on_throw) {
        throw_riders(self);
    } else if (id == on_hanging) {
        server_4002e6e0(self, nullptr, COND_HANGING);
    } else if (id == on_mode) {
        if (count) leave_mode_for(self, words.text(0));
    } else if (id == on_submodel) {
        if (count == 2) server_400e2440(self, nullptr, words.integer(0), words.integer(1));
    } else if (id == on_random_mode) {
        if (same(&field<char>(self, VARIATION), "general_competition_raid") && any_of(2)) leave_mode_for(self, "mode_pm_lv2");
    } else if (id == on_sky || id == on_sky_off) {
        sky::rain(SKY, id == on_sky, true);
    } else if (id == on_hard_sky) {
        sky::rain(HARD_SKY, true, false);
    } else if (id == on_next && self->lose_sequence != -1) {
        ask(self, PLAY_SEQUENCE, self->lose_sequence, true);
        self->lose_sequence = -1;
    }
}

void __fastcall think(Eochaid* self, void*) {
    server_403c1040(self, nullptr);
    look_at_riders(self);
    look_at_shot(self);
}

int __fastcall translate_activity(Eochaid* self, void*, int activity) {
    if (self->change_set == 1)
        for (int i = 0; i < 26; ++i)
            if (activity == (CHANGES[i].named ? *CHANGES[i].named : CHANGES[i].number)) return changed[i];
    return server_403ab430(self, nullptr, activity);
}

int __fastcall select_schedule(Eochaid* self, void*) {
    if (server_4002e740(self, nullptr, COND_BREAK)) {
        server_4002e820(self, nullptr, COND_BREAK);
        return WEAKPOINT_BREAK;
    }
    if (!server_4002e740(self, nullptr, COND_HANGING)) return Loss::select(self);
    server_4002e820(self, nullptr, COND_HANGING);
    return CLIFF_HANGING;
}

void __fastcall choose_interrupts(Eochaid* self, void*) {
    Loss::interrupts(self, nullptr);
    if (!server_4006fa50(self, nullptr, WEAKPOINT_BREAK, false)) server_4002ebf0(self, nullptr, COND_BREAK);
}

void play(void* self, int activity) {
    if (ask<int>(self, SELECT_SEQUENCE, activity) != -1) server_40029f70(self, nullptr, activity);
}

void __fastcall start_task(Eochaid* self, void*, const int* task) {
    switch (*task) {
        case GET_PATH_TO_SAVEPOSITION:
            field<Vector>(self, SAVED_POSITION) = JUMP;
            go_to(self, JUMP, NEAR);
            return complete_task(self);
        case WEAKPOINT_FLINCH_DURING:
            if (!field<int>(self, POINT) && enough_hooks(self)) return complete_task(self);
            break;
        case HURRY:
            server_40088d00(field<void*>(self, NAVIGATOR), nullptr, self->change_set == 1 ? changed[RUN_CHANGED] : RUN);
            if (self->change_set == 1) server_400d8850(self, nullptr, server_400cfef0(self, nullptr), "move_yaw", 90.0f);
            field<unsigned>(self, MEMORY) &= ~IN_COVER;
            return complete_task(self);
        case JUMP_POINT_FACING:
            field<bool>(field<void*>(self, MOTOR), FACING_STOPS) = false;
            return;
        case ANGLE_VERIFY:
            self->verifying = ask<bool>(self, GOING_DOWN);
            if (self->change_set && !self->verifying) return complete_task(self);
            self->verifying = true;
            server_40029f70(self, nullptr, changed[IDLE_CHANGED]);
            self->verify_until = now() + 0.5f;
            return ask(self, TELEPORT, &JUMP, &TO_CLIFF, &data_40f85c68);
        case CLIMB_BEGIN:
            if (ask<int>(self, SELECT_SEQUENCE, act_begin) == -1) return complete_task(self);
            server_40029f70(self, nullptr, act_begin);
            return set_solid_flag(self, true);
        case CLIMB_DURING: return play_or_complete(self, act_during);
        case CLIMB_ATTACK: return play_or_complete(self, act_attack);
        case CLIMB_END_BEGIN: return play_or_complete(self, act_end_begin);
        case CLIMB_END: return play_or_complete(self, act_end);
        case CLIMB_LAND: return play_or_complete(self, act_land);
        case BREAK_BEGIN: return play(self, act_break_begin);
        case BREAK_DURING: return play(self, act_break_during);
        case BREAK_END: return play(self, act_break_end);
    }
    server_403cc780(self, nullptr, task);
}

// The place on the ground under him for the whole of his box (1808a6560), or the same one if there is no ground. The floor
// of the arena is a thin sheet with slopes: put on it by its middle alone, the sides of the box pass below it and he falls.
Vector ground_under(void* self, const Vector& from) {
    constexpr int LEAST = 1, MOST = 2, TRACE_RAY = 4;
    constexpr float DEEP = 200.0f;
    alignas(16) unsigned char ray[64];
    unsigned char filter[32];
    struct {
        Vector start, end;
        unsigned char plane[20];
        float part;
        int contents;
        unsigned short flags;
        bool all_solid, starts_solid;
        unsigned char rest[0x60];
    } trace{};
    static_assert(__builtin_offsetof(decltype(trace), part) == 0x2c && __builtin_offsetof(decltype(trace), all_solid) == 0x36);
    const Vector to = from - Vector{0, 0, DEEP};
    server_400c87b0(filter, nullptr, self, false, self, field<int>(self, GROUP));
    server_40027c80(ray, nullptr, &from, &to, ask<const Vector*>(collision(self), LEAST), ask<const Vector*>(collision(self), MOST));
    ask(data_40d6ee78, TRACE_RAY, static_cast<void*>(ray), GROUND, static_cast<void*>(filter), static_cast<void*>(&trace));
    return trace.part < 1.0f || trace.all_solid || trace.starts_solid ? trace.end : from;
}

// The animation leaves the entity behind: puts it on the ground under the body.
void follow_body(void* self) {
    set_solid_flag(self, false);
    const int pelvis = server_400d3ca0(self, nullptr, "ValveBiped.Bip01_Pelvis");
    if (pelvis == -1) return;
    Vector body, angles;
    server_400d3cc0(self, nullptr, pelvis, &body, &angles);
    const Vector at = ground_under(self, body);
    ask(self, TELEPORT, &at, &FROM_CLIFF, &data_40f85c68);
}

void __fastcall run_task(Eochaid* self, void*, const int* task) {
    if (*task == JUMP_POINT_FACING) {
        const Vector to = JUMP + turned(TO_CLIFF.y) * 300.0f;
        server_403a5bc0(self, nullptr, &to);
        return server_403acbc0(self, nullptr, true);
    }
    if (*task < HURRY || *task > BREAK_END) return server_403d43c0(self, nullptr, task);
    if (*task == ANGLE_VERIFY && !self->verifying) return;
    ask(self, AUTO_MOVEMENT, 0, 0);
    if (*task == BREAK_DURING && !tight(self->heavy) && tight(self->normal) < NORMAL_HOOKS) {
        ask(self, TASK_FAILED, self->normal.count < NORMAL_HOOKS ? "Taut RopeRelease!!" : "Taut RopeRelease Count!!");
        self->pulled = false;
        return;
    }
    const bool finished = ask<bool>(self, IS_ACTIVITY_FINISHED);
    if (*task == ANGLE_VERIFY) {
        if (!finished && now() < self->verify_until) return;
        self->verifying = false;
    } else if (!finished) {
        return;
    }
    if (*task == CLIMB_END) server_4010cfe0(self, nullptr, &FROM_CLIFF);
    if (*task == CLIMB_DURING || *task == CLIMB_END) follow_body(self);
    complete_task(self);
}

// --- Birth and death ---

void __fastcall killed(Eochaid* self, void*, void* damage) {  // 1808a6280
    self->mounting = self->dismounting = self->riding_cam = false;
    hide_hints(self);
    dismount_all(self);
    chain_chests::close();
    sky::rain(SKY, false, false);
    sky::rain(HARD_SKY, false, false);
    server_403e0680(self, nullptr, damage);
}

void __fastcall spawn(Eochaid* self, void*) {
    server_403e1db0(self, nullptr);
    last_born = rope::handle_of(self);
    ask(self, ALL_SET);
    if (!same(&field<char>(self, VARIATION), "general")) return;
    auto* tail = static_cast<Tail*>(server_401d3890(sizeof(Tail)));
    if (!tail) return;
    server_4065d8b0(tail, nullptr, self, true, false);
    *reinterpret_cast<void**>(tail) = tail_table.pointer();
    tail->saved = false;
    tail->shot = NOBODY;
    server_4065c420(tail, nullptr, TAIL);
    field<void*>(self, SNATCH) = tail;
}

const char* __cdecl class_name() { return CLASS; }

void* __fastcall create(Factory*, void*, const char* name) {
    auto* self = static_cast<Eochaid*>(server_400ffe30(sizeof(Eochaid)));
    if (!self) return nullptr;
    server_40489760(self, nullptr);
    *reinterpret_cast<void**>(self) = table.pointer();
    mind.learn(SCHEDULES, TASKS, CONDITIONS, ACTIVITIES, EVENTS, TEXTS);
    self->change_set = 0;
    forget_hooks(self);
    self->pulled = self->verifying = self->mounting = self->dismounting = self->riding_cam = false;
    self->parasite = NOBODY;
    self->lose_sequence = -1;
    self->verify_until = 0.0f;
    self->mount_radius = RADIUS;
    self->riding_fov = FOV;
    for (Seat& seat : self->seats) seat.player = NOBODY, seat.since = 0.0f;
    for (bool& hinted : self->hinted) hinted = false;
    return finish(self, name);
}
int __fastcall size(Factory*, void*) { return sizeof(Eochaid); }

void* const factory_table[] = {reinterpret_cast<void*>(create), reinterpret_cast<void*>(server_40271a10), reinterpret_cast<void*>(size)};
Factory factory = {factory_table};
}  // namespace

void* eochaid::of_this_map() {
    void* boss = last_born == NOBODY ? nullptr : rope::from_handle(last_born);
    return is_eochaid(boss) ? boss : nullptr;
}
bool eochaid::is_eochaid(void* entity) { return entity && *static_cast<void**>(entity) == table.pointer(); }

SERVER(40a04ef0, void, __cdecl, (void));
SLOT(40a3a344, void, __cdecl, (void)) {
    server_40a04ef0();
    table.copy(&data_40b63e7c);
    table.set(CLASS_NAME, class_name);
    table.set(SPAWN, spawn);
    table.set(KILLED, killed);
    table.set(DEAL_DAMAGE, deal_damage);
    table.set(ANIM_EVENT, on_event);
    table.set(THINK, think);
    table.set(TRANSLATE_ACTIVITY, translate_activity);
    table.set(SELECT_SCHEDULE, select_schedule);
    table.set(INTERRUPTS, choose_interrupts);
    table.set(START_TASK, start_task);
    table.set(RUN_TASK, run_task);
    table.set(ROPE_HIT, rope_hits);
    table.set(ROPE_EVENT, rope_event);
    table.set(ROPE_GONE, rope_gone);
    table.set(TIGHT_ROPE, tight_rope);
    table.set(BREAKS_WHILE_RESISTING, breaks_while_resisting);
    table.set(RESISTS, resists);
    table.set(POINT_DAMAGE, point_damage);
    table.set(POINT_FULL, point_full);
    table.set(POINT_BREAKS, point_breaks);
    table.set(POINT_BROKEN, point_broken);
    Loss::put(table);
    MindSlots<mind>::put(table);
    take_factory(&factory, "npc_eochaid");

    tail_table.copy(&data_40bd92ac);
    tail_table.set(SNATCH_EVENT, tail_event);
    tail_table.set(SNATCH_SAVED, tail_saved);
    tail_table.set(SNATCH_LET_GO, tail_lets_go);
}
