// The ogre of the NA that takes the blows in (Furymace; CNPC_Ogre 180961fb0, 1809644a0, 180964e00, 180963da0 and
// 180961dd0): for some seconds the damage becomes life and is counted. Past a limit the ogre breaks and pays for it; if
// the time ends first, it gives all of it back in blasts, shared by the players alive.
#include "../include/npc169.h"
#include "../../client-native/include/anim_events.h"

namespace {
using namespace npc;

SERVER(40115020, void, __fastcall, (void* target, void*, void* damage, const Vector* way, void* trace));  // Gives a blow
SERVER(402cac40, void*, __fastcall, (void* damage, void*, void* by, void* from, float amount, int type));
SERVER(402cad40, void*, __fastcall, (void* damage, void*, void* by, void* from, const Vector* force, const Vector* at, float amount, int type));
SERVER(402c98b0, void, __fastcall, (void* damage, void*, const char* attack));
SERVER(4003d580, void, __fastcall, (void* damage, void*));
SERVER(4010ff30, void, __fastcall, (void* target, void*, void* damage));                       // Takes it
SERVER(400f61a0, void*, __fastcall, (void* rules, void*));                                    // Of the damage around a place
SERVER(400f6270, void, __fastcall, (void* rules, void*));
SERVER(40767820, void*, __cdecl, (int* counts, void* damage, const Vector* center, float radius, void* from, void* rules, void* spared, unsigned mask));
SERVER(402f9b80, void*, __cdecl, (int index));                                                // Player by number, from 1
SERVER(40537ed0, void*, __fastcall, (void* player, void*));
SERVER(4035faa0, void, __cdecl, (void* player, const char* what));                             // Counts for titles and quests
SERVER_DATA(40f85c68, Vector);                                                                // Zero
SERVER_DATA(40d6ee50, void*);                                                                 // Engine
SERVER_DATA(40e11178, unsigned char);                                                         // Names of CNPC_Ogre
SERVER_DATA(40cf4fb4, int);                                                                   // Its last event

constexpr int CLIENT_COMMAND_ALL = 41, PLACE = 18, UNTOUCHABLE = 387, OGRES = 16;
constexpr unsigned AMOUNT = 0x30, REACHES_ALL = 0x81, SOLID = 0x80002080;

enum : int { SCHED_ABSORB = FIRST_SCHEDULE, TASK_DURING = FIRST_TASK, TASK_END, COND_FAILED = FIRST_CONDITION, COND_START, COND_FINISH, COND_NEW_SCHEDULE = 0x24 };
int during, given_back, broken, set_absorb, blast;

constexpr Named SCHEDULES[] = {{"SCHED_OGRE_ABSORB_DAMAGE", SCHED_ABSORB}};
constexpr Named TASKS[] = {{"TASK_OGRE_ABSORB_DAMAGE_DURING", TASK_DURING}, {"TASK_OGRE_ABSORB_DAMAGE_END", TASK_END}};
constexpr Named CONDITIONS[] = {{"COND_OGRE_ABSORB_DAMAGE_FAILED", COND_FAILED}, {"COND_OGRE_ABSORB_DAMAGE_START", COND_START}, {"COND_OGRE_ABSORB_DAMAGE_FINISH", COND_FINISH}};
constexpr Number ACTIVITIES[] = {
    {"ACT_HEROES_OGRE_ABSORB_DAMAGE_DURING", &during}, {"ACT_HEROES_OGRE_ABSORB_DAMAGE_RETURN", &given_back}, {"ACT_HEROES_OGRE_ABSORB_DAMAGE_FAIL", &broken}};
constexpr Number EVENTS[] = {{"AE_OGRE_SET_ABSORB_DAMAGE", &set_absorb}, {"AE_OGRE_ABSORB_DAMAGE_EXPLOSION", &blast}};
constexpr const char* TEXTS[] = {
    "\n\tSchedule\n\t\tSCHED_OGRE_ABSORB_DAMAGE\tTasks\t\tTASK_OGRE_ABSORB_DAMAGE_DURING\t0\t\tTASK_OGRE_ABSORB_DAMAGE_END\t0\tInterrupts\n"};

// The ogre of the 1.69 has no place for these.
struct Absorbing {
    unsigned ogre;
    bool on;
    float taken, limit;     // Damage so far, and the one that breaks it
    float healed, paid;     // Part of a blow that becomes life; part of all of them it takes when it breaks
    float seconds, until;
} ogres[OGRES];
int next_ogre;
float shared;  // Damage each target of the blast gets besides that of the blow

Absorbing* find(void* self) {
    const unsigned handle = rope::handle_of(self);
    for (Absorbing& a : ogres)
        if (a.ogre == handle) return &a;
    return nullptr;
}
Absorbing& find_or_add(void* self) {
    if (Absorbing* found = find(self)) return *found;
    Absorbing& a = ogres[next_ogre];
    next_ogre = (next_ogre + 1) % OGRES;
    a = {};
    a.ogre = rope::handle_of(self);
    return a;
}

void show(const Absorbing& a) {
    constexpr unsigned ENTITY = 0x3fff;
    method<void(__cdecl*)(void*, const char*, ...)>(data_40d6ee50, CLIENT_COMMAND_ALL)(data_40d6ee50, "cc_absorb_damage %d %d %d %d", a.ogre & ENTITY, a.on ? 1 : 0,
                                                                                      server::whole(a.limit), server::whole(a.taken));
}
void stop(Absorbing* a) {
    if (!a || !a->on) return;
    a->on = false;
    show(*a);
}

void explode(void* self, float each, float radius, const char* attack) {
    const Vector* center = ask<const Vector*>(self, PLACE);
    alignas(8) unsigned char damage[0x140], rules[0x40];
    server_400f61a0(rules, nullptr);
    constexpr bool WHO[] = {false, false, true, true, false, false, false, false, false, false, true, true};  // Enemies only, as strong far as near
    for (unsigned i = 0; i < sizeof(WHO); ++i) field<bool>(rules, i) = WHO[i];
    field<bool>(rules, 0x29) = true;
    server_402cad40(damage, nullptr, self, self, &data_40f85c68, center, 1.0f, 0);
    server_402c98b0(damage, nullptr, attack);
    field<bool>(damage, REACHES_ALL) = true;
    int counts[5];
    shared = each;
    server_40767820(counts, damage, center, radius, self, rules, self, SOLID);
    shared = 0.0f;
    server_4003d580(damage, nullptr);
    server_400f6270(rules, nullptr);
}

void on_blast(void* self, const Absorbing& a, const anim_event::Words& words) {
    int alive = 0;
    for (int i = 1; i <= most_players(); ++i) {
        void* player = server_402f9b80(i);
        if (player && rope::is_player(player) && !field<char>(player, LIFE) && !ask<bool>(player, UNTOUCHABLE, 2)) ++alive;
    }
    if (alive) explode(self, words.number(0) * a.taken / static_cast<float>(alive), words.number(1), words.text(2));
}
}  // namespace

// The names of CNPC_Ogre, for each map.
ORIGINAL(4048f170, void, __cdecl, (void));
REPLACE(4048f170, void, __cdecl, (void)) {
    original_4048f170();
    teach(&data_40e11178, "CNPC_Ogre", &data_40cf4fb4, SCHEDULES, TASKS, CONDITIONS, ACTIVITIES, EVENTS, TEXTS);
}

// Virtual 264 of CNPC_Ogre
ORIGINAL(4048f9d0, void, __fastcall, (void* self, void*, const anim_event::Event* event));
REPLACE(4048f9d0, void, __fastcall, (void* self, void*, const anim_event::Event* event)) {
    if (event && event->id == set_absorb) {
        const anim_event::Words words(event->options);
        if (words.count() < 4) return;
        Absorbing& a = find_or_add(self);
        a.limit = static_cast<float>(hidden(self, MAX_HEALTH)) * words.number(0);
        a.healed = words.number(1), a.paid = words.number(2), a.seconds = words.number(3);
        server_4002e6e0(self, nullptr, COND_START);
        server_4002e6e0(self, nullptr, COND_NEW_SCHEDULE);
    } else if (event && event->id == blast) {
        const anim_event::Words words(event->options);
        const Absorbing* a = find(self);
        if (a && words.count() > 2) on_blast(self, *a, words);
    } else {
        original_4048f9d0(self, nullptr, event);
    }
}

// A blow of the blast: the attack of the monster and the share of what it took in.
ORIGINAL(40115020, void, __fastcall, (void* target, void*, void* damage, const Vector* way, void* trace));
REPLACE(40115020, void, __fastcall, (void* target, void*, void* damage, const Vector* way, void* trace)) {
    if (shared > 0.0f) field<float>(damage, AMOUNT) += shared;
    original_40115020(target, nullptr, damage, way, trace);
}

SERVER(403b2b80, void, __fastcall, (void* self, void*, void* damage));  // Virtual 69: the damage it is about to take
SLOT(40b66c88, void, __fastcall, (void* self, void*, void* damage)) {
    Absorbing* a = find(self);
    if (a && a->on) {
        float& amount = field<float>(damage, AMOUNT);
        int life = hidden(self, HEALTH) + server::whole(amount * a->healed);
        const int most = hidden(self, MAX_HEALTH);
        set_health(self, life < most ? life : most);
        a->taken += amount;
        amount = 0.0f;
        show(*a);
    }
    server_403b2b80(self, nullptr, damage);
}

SLOT(40b672c4, int, __fastcall, (void* self, void*)) {  // 468
    return server_4002e740(self, nullptr, COND_START) ? SCHED_ABSORB : server_403da840(self, nullptr);
}

SLOT(40b672d4, void, __fastcall, (void* self, void*, const int* task)) {  // 472
    Absorbing* a = find(self);
    if (*task == TASK_DURING && a) {
        a->taken = 0.0f;
        a->until = now() + a->seconds;
        a->on = true;
        show(*a);
        server_40029f70(self, nullptr, during);
    } else if (*task == TASK_END) {
        if (server_4002e740(self, nullptr, COND_FINISH)) {
            server_40029f70(self, nullptr, given_back);
        } else if (server_4002e740(self, nullptr, COND_FAILED)) {
            server_40029f70(self, nullptr, broken);
            for (int i = 1; i <= most_players(); ++i) {
                void* player = server_402f9b80(i);
                if (player && rope::is_player(player)) server_4035faa0(server_40537ed0(player, nullptr), "furymace_stop_charge");
            }
        }
    } else {
        stop(a);
        server_403cc780(self, nullptr, task);
    }
}

SLOT(40b672dc, void, __fastcall, (void* self, void*, const int* task)) {  // 474
    if (*task != TASK_DURING && *task != TASK_END) {
        server_403d43c0(self, nullptr, task);
        return;
    }
    ask(self, AUTO_MOVEMENT, 0, 0);
    if (*task == TASK_END) {
        if (!ask<bool>(self, IS_ACTIVITY_FINISHED)) return;
        constexpr int ALL[] = {COND_FAILED, COND_START, COND_FINISH};
        for (int condition : ALL) server_4002e820(self, nullptr, condition);
        complete_task(self);
        return;
    }
    Absorbing* a = find(self);
    const bool in_time = a && now() <= a->until;
    if (in_time && a->taken <= a->limit) return;
    server_4002e820(self, nullptr, COND_START);
    server_4002e6e0(self, nullptr, in_time ? COND_FAILED : COND_FINISH);
    complete_task(self);
    stop(a);
    if (!in_time) return;
    alignas(8) unsigned char damage[0x140];
    server_402cac40(damage, nullptr, self, self, a->paid * a->taken, 0);
    server_4010ff30(self, nullptr, damage);
    server_4003d580(damage, nullptr);
}
