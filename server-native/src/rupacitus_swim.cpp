// How Rupacitus swims (NA 180c31ec0 to 180c39fc0): a group of the ai_mode of the NPC script gives him the actions of one dive.
// He follows the nodes of a track, throws bubbles or sweeps an edge of the arena, and leaves when his time is over or when the
// players broke enough bubbles with javelins. The windows of the clients count those bubbles (client-native/src/rupacitus.cpp).
#include "../include/rupacitus.h"

namespace {
using namespace npc;
using namespace rupacitus;

SERVER(401b0b60, void*, __cdecl, (void));                                                    // The scripts of the monsters
SERVER(401b0ac0, void*, __fastcall, (void* scripts, void*, const char* npc, const char* variation));
SERVER(401b0b10, void*, __fastcall, (void* scripts, void*, const char* action));
SERVER(408b53c0, void*, __fastcall, (void* keys, void*, const char* name, int create));
SERVER(408b5570, int, __fastcall, (void* keys, void*, const char* name, int other));
SERVER(408b56b0, float, __fastcall, (void* keys, void*, const char* name, float other));
SERVER(408b66a0, const char*, __fastcall, (void* keys, void*, const char* name, const char* other));
SERVER(408b4700, void*, __fastcall, (void* keys, void*));                                    // First child and next
SERVER(408b4710, void*, __fastcall, (void* keys, void*));
SERVER(408b44d0, const char*, __fastcall, (void* keys, void*));                              // Name
SERVER(403a5860, void*, __fastcall, (void* self, void*));                                    // Mode now
SERVER(403938c0, void, __fastcall, (void* mode, void*, const char* attack, float));          // Changes how he attacks
SERVER(4035faa0, void, __cdecl, (int player, const char* what));                             // Tells the mission something was done
SERVER(402fb1f0, void, __cdecl, (const char* text, void* player, float seconds));            // In the middle of the screen
SERVER(4010a270, void, __fastcall, (void* entity, void*, const Vector* velocity));
SERVER(4010cfe0, void, __fastcall, (void* entity, void*, const Vector* angles));
SERVER(408ef790, void, __cdecl, (const Vector* angles, Vector* forward));
SERVER(408efad0, void, __cdecl, (const Vector* direction, Vector* angles));
SERVER(400d3ca0, int, __fastcall, (void* entity, void*, const char* bone));
SERVER(400d3cc0, void, __fastcall, (void* entity, void*, int bone, Vector* position, Vector* angles));
SERVER(40768f00, bool, __cdecl, (const char* text, const char* between, void* words));
SERVER(400e6680, void, __fastcall, (void* words, void*));                                    // Frees them
SERVER(400ff660, void, __fastcall, (void* entity, void*, int line, const char* text, float seconds, int red, int green, int blue, int alpha));  // Over it
SERVER(400fbbc0, int, __fastcall, (void* self, void*, int event, void* words, void* target)); // An event for one target

constexpr int VECTORS = 156, TEXT_LINES = 40, UNTOUCHABLE = 387, COND_FLINCH = 0x7e;
constexpr unsigned CLASS_NAME_TEXT = 0x0c, VARIATION = 0x1764, EFFECTS = 0x6c, NO_INTERPOLATION = 8;
constexpr float LONG_AGO = -999.0f, AWAY_FROM_CENTER = 4200.0f, SURFACE = 95.0f, RISES = 470.0f, OUT_OF_PLACE = 20.0f, SEES = 9999.0f;
constexpr const char *BONE = "ValveBiped.Bip01", *TIRED = "rupacitus_low_health", *OUT_OF_WATER = "rupacitus_out_of_water_success";
// Of what falls from each edge.
constexpr const char* TURNS[EDGES] = {"set_custom_angle 0 270 0", "set_custom_angle 0 180 0", "set_custom_angle 0 90 0", "set_custom_angle 0 0 0"};
constexpr int CREATE_AREA_ATTACK = 0xf7, CHANGE_AREA_ATTACK = 0xf8;

struct TextVector { void* memory; int allocated, grow, count; void* shown; };  // CUtlVector of the words of an event

float clock() { return field<float>(data_40d6ee48, 0); }  // The NA counts the swimming in real time
Vector forward_of(void* self) {
    Vector forward{};
    ask(self, VECTORS, &forward, static_cast<Vector*>(nullptr), static_cast<Vector*>(nullptr));
    return forward;
}
Vector right_of(void* self) {
    Vector right{};
    ask(self, VECTORS, static_cast<Vector*>(nullptr), &right, static_cast<Vector*>(nullptr));
    return right;
}
bool center_is_left(Boss* self) { return rope::dot(self->center - rope::origin(self), right_of(self)) <= 0; }

// --- Scripts ---

void* find(void* keys, const char* name) { return keys ? server_408b53c0(keys, nullptr, name, 0) : nullptr; }
const char* text(void* keys, const char* name) { return server_408b66a0(keys, nullptr, name, ""); }
float number(void* keys, const char* name, float other) { return server_408b56b0(keys, nullptr, name, other); }
int whole_number(void* keys, const char* name) { return server_408b5570(keys, nullptr, name, 0); }
void* script_of(Boss* self) {
    const char* name = field<const char*>(self, CLASS_NAME_TEXT);
    return server_401b0ac0(server_401b0b60(), nullptr, name ? name : "", reinterpret_cast<const char*>(self->base + VARIATION));
}

bool read(Action* action, void* script, const char* name) {  // 180c336a0
    constexpr const char* TYPES[] = {"swimming_ready", "swimming_zone_projectile", "swimming_zone_area_attack", "escape_water"};
    void* keys = server_401b0b10(server_401b0b60(), nullptr, name);
    if (!keys) return false;
    const char* type = text(keys, "type");
    int kind = 0;
    while (kind < 4 && !same(type, TYPES[kind])) ++kind;
    if (kind == 4) return false;
    *action = {};
    action->kind = static_cast<Kind>(kind);
    action->weight = number(keys, "weight", 0);
    action->ready = true;
    action->node = NO_NODE;
    if (kind == READY) {
        action->lasts = number(keys, "wait_duration", 0.4f);
        return true;
    }
    if (void* swims = find(script, "swim_property")) action->speed = number(swims, "speed", 0), action->turn = number(swims, "dir_lerp", 0);
    put(action->path, text(keys, "path_entity"));
    action->speed_by = action->turn_by = 1.0f;
    const anim_event::Words revise(text(keys, "swim_property_revise"));
    if (revise.count() == 2) action->speed_by = revise.number(0), action->turn_by = revise.number(1);
    action->up_by = number(keys, "up_speed_revise", 1.0f);
    action->down_by = number(keys, "down_speed_revise", 1.0f);
    if (kind == ESCAPE) return true;
    action->lasts = number(keys, "duration", 0);
    if (kind == AREA_ATTACK) return true;
    put(action->projectile, text(keys, "projectile_class"));
    action->period = number(keys, "projectile_period", 0);
    action->most = whole_number(keys, "projectile_max_count");
    action->rush_period = number(keys, "rush_ground_period", 0);
    action->most_rushes = whole_number(keys, "rush_ground_max_count");
    action->tell = true;
    return true;
}

void read(Group* group, void* script, void* keys) {
    *group = {};
    group->available = LONG_AGO;
    put(group->name, text(keys, "name"));
    group->weight = number(keys, "weight", 0);
    group->lasts = number(keys, "swim_duration", 0);
    group->rests = number(keys, "deactive_time", 0);
    group->most = whole_number(script, "gimic_count");
    for (void* child = server_408b4700(keys, nullptr); child; child = server_408b4710(child, nullptr))
        if (same(server_408b44d0(child, nullptr), "action") && group->count < ACTIONS && read(&group->actions[group->count], script, text(child, nullptr))) ++group->count;
    group->has_first = read(&group->first, script, text(keys, "activate_action"));
}

int condition_of(const Action& action) { return COND_READY + static_cast<int>(action.kind); }

// --- The way he follows ---

Track* node_of(const Action& action, int number) {
    for (void* one = nullptr; (one = next_of(action.path, one)) != nullptr;)
        if (anim_event::Words(name_of(one)).integer(0) == number) return static_cast<Track*>(one);
    return nullptr;
}
int number_of(void* node) { return anim_event::Words(name_of(node)).integer(0); }

// Among the nearest ones, the one most in front of him (180c35720 and 180c34e20).
void* ahead(const char* class_name, const char* type, const Vector& from, const Vector& forward, int nearest) {
    struct Near { void* entity; float distance; } near_ones[3];
    int count = 0;
    for (void* one = nullptr; (one = next_of(class_name, one)) != nullptr;) {
        if (type && !same(static_cast<Track*>(one)->type, type)) continue;
        const float distance = rope::length(rope::origin(one) - from);
        int at = count;
        while (at > 0 && distance < near_ones[at - 1].distance) --at;
        if (at >= nearest) continue;
        if (count < nearest) ++count;
        for (int i = count - 1; i > at; --i) near_ones[i] = near_ones[i - 1];
        near_ones[at] = {one, distance};
    }
    void* best = nullptr;
    float most = 0;
    for (int i = 0; i < count; ++i) {
        const float alike = rope::dot(rope::unit(rope::origin(near_ones[i].entity) - from), forward);
        if (!best || alike > most) best = near_ones[i].entity, most = alike;
    }
    return best;
}

// Of the ones the node is linked to, the one most in front of him (180c35ee0).
Track* linked(const Action& action, const Vector& forward) {
    Track* node = node_of(action, action.node);
    if (!node || !node->linked_nodes) return nullptr;
    Track* best = nullptr;
    float most = 0;
    for (const char* text = node->linked_nodes; *text;) {
        char number[NAME];
        unsigned used = 0;
        for (; *text && *text != ','; ++text)
            if (used + 1 < sizeof(number)) number[used++] = *text;
        number[used] = 0;
        if (*text == ',') ++text;
        Track* next = node_of(action, anim_event::Words(number).integer(0));
        if (!next) continue;
        const float alike = rope::dot(rope::unit(rope::origin(next) - rope::origin(node)), forward);
        if (!best || alike > most) best = next, most = alike;
    }
    return best;
}

void aim(Boss* self, Action* action, const Vector& to) {  // 180c394b0
    action->to = to;
    action->way = rope::unit(to - rope::origin(self));
}
bool passed(Boss* self, const Action& action) { return rope::dot(action.to - rope::origin(self), action.way) < 0; }  // 180c37680
void go_on(Boss* self, Action* action) {  // 180c390c0
    void* next = action->node == NO_NODE ? ahead(action->path, "start", rope::origin(self), rope::unit(forward_of(self)), 3) : linked(*action, forward_of(self));
    if (!next) return server_400ff660(self, nullptr, ask<int>(self, TEXT_LINES) + 1, "Select Path Fail", 3.0f, 255, 0, 0, 255);
    action->node = number_of(next);
    aim(self, action, rope::origin(next));
}
void go_away(Boss* self, Action* action) {  // 180c38e20
    action->node = NO_NODE;
    void* point = ahead("rupacitus_swim_fade_out_point", nullptr, rope::origin(self), rope::unit(forward_of(self)), 2);
    put(action->side, point ? name_of(point) : "");
    aim(self, action, point ? rope::origin(point) : Vector{});
}
void come_back(Boss* self, const Action& action) {  // 180c34a40: over the surface, on the side he went to, looking at the center
    constexpr float YAWS[] = {180, 0, 270, 90, 0};
    const Vector angles = {0, YAWS[side_of(action.side)], 0}, still{};
    server_4010cfe0(self, nullptr, &angles);
    Vector forward;
    server_408ef790(&angles, &forward);
    forward = rope::unit(forward);
    const Vector to = {self->center.x - forward.x * AWAY_FROM_CENTER, self->center.y - forward.y * AWAY_FROM_CENTER, SURFACE};
    ask(self, TELEPORT, &to, &angles, &still);
}

// --- What he does on the way ---

void stand_up(Boss* self) {  // 180c39970: the animation that enters the water leaves the body far from his place
    const Vector at = rope::origin(self);
    Vector bone{}, turned{};
    server_400d3cc0(self, nullptr, server_400d3ca0(self, nullptr, BONE), &bone, &turned);
    const Vector own = *ask<const Vector*>(self, 19), angles = {own.x, turned.y, own.z}, still{};
    const float moved = at.z - bone.z;
    if (moved <= OUT_OF_PLACE && moved >= -OUT_OF_PLACE) return server_4010cfe0(self, nullptr, &angles);
    const Vector to = {at.x, at.y, bone.z};
    ask(self, TELEPORT, &to, &angles, &still);
}

void* any_player_near(Boss* self) {  // 180c2e4b0
    void* near_ones[PLAYERS];
    int count = 0;
    for (int i = 0; i < past_players(); ++i) {
        void* player = player_at(i);
        if (player && !is_dead(player) && !ask<bool>(player, UNTOUCHABLE, 2) && rope::length(rope::origin(player) - rope::origin(self)) < SEES) near_ones[count++] = player;
    }
    return count ? near_ones[any_of(count)] : nullptr;
}
void shoot(Boss* self, const char* event, const char* words, void* target) {
    TextVector list{};
    server_40768f00(words, " ", &list);
    server_400fbbc0(self, nullptr, shared_event(event), &list, target);
    server_400e6680(&list, nullptr);
}
void throw_bubble(Boss* self, Action* action) {  // 180c37900
    if (action->period <= 0 || action->next > clock() || action->thrown >= action->most || !action->projectile[0]) return;
    if (void* target = any_player_near(self)) {
        char words[2 * NAME];
        unsigned at = 0;
        const char* const parts[] = {action->projectile, " 1 ", center_is_left(self) ? "bubble_left" : "bubble_right"};
        for (const char* part : parts)
            while (*part && at + 1 < sizeof(words)) words[at++] = *part++;
        words[at] = 0;
        shoot(self, "AE_CREATE_PROJECTILE", words, target);
        shoot(self, "AE_THROW_PROJECTILE", "", target);
    }
    ++action->thrown;
    action->next = clock() + action->period;
}

void first_node(Boss* self, Action* action) {  // 180c38310
    set_state(self, SWIMMING);
    play(self, HORIZONTAL);
    action->node = NO_NODE;
    go_on(self, action);
    action->step = ON_TRACK;
}

bool run_projectile(Boss* self, Action* action) {
    switch (action->step) {
        case FIRST_NODE:
            first_node(self, action);
            return false;
        case ON_TRACK:  // 180c38410
            if (passed(self, *action)) {
                if (action->ends < clock()) return true;
                go_on(self, action);
            }
            throw_bubble(self, action);
            play(self, HORIZONTAL);
            if (action->next_rush <= clock() && action->rushes < action->most_rushes) action->step = GO_AWAY;
            return false;
        case GO_AWAY:  // 180c38db0
            go_away(self, action);
            action->step = AWAY;
            return false;
        case AWAY:  // 180c38960
            if (!passed(self, *action)) return false;
            come_back(self, *action);
            action->step = RUSH;
            return false;
        case RUSH:  // 180c38b70
            set_state(self, SCRIPTED);
            play(self, RUSH_IN);
            if (!ask<bool>(self, IS_ACTIVITY_FINISHED)) return false;
            play(self, any_of(2) ? RUSH_IN_LEFT : RUSH_IN_RIGHT);
            action->step = RUSH_END;
            return false;
        case RUSH_END:  // 180c38ce0
            if (!ask<bool>(self, IS_ACTIVITY_FINISHED)) return false;
            ++action->rushes;
            action->next_rush = action->rush_period + clock();
            action->step = FIRST_NODE;
            return false;
        default:
            return false;
    }
}

bool run_area_attack(Boss* self, Action* action) {  // 180c386d0
    if (passed(self, *action)) {
        if (action->ends < clock()) return true;
        const Track* node = node_of(*action, action->node);
        if (node && same(node->type, "area_attack")) {
            const bool left = center_is_left(self);
            if (left && same(node->direction, "left")) play(self, SWING_LEFT);
            else if (!left && same(node->direction, "right")) play(self, SWING_RIGHT);
        }
        go_on(self, action);
    }
    if (ask<bool>(self, IS_ACTIVITY_FINISHED)) play(self, HORIZONTAL);
    return false;
}

bool run_escape(Boss* self, Action* action) {
    if (action->step == AWAY) {  // 180c340b0
        if (!passed(self, *action)) return false;
        come_back(self, *action);
        action->step = LANDING;
        return false;
    }
    set_state(self, SCRIPTED);  // 180c377d0
    play(self, LAND);
    if (!ask<bool>(self, IS_ACTIVITY_FINISHED)) return false;
    server_4002e6e0(self, nullptr, COND_OFF);
    return true;
}
}  // namespace

void rupacitus::load(Boss* self) {
    self->group = nullptr;
    self->group_count = 0;
    void* script = script_of(self);
    void* modes = find(script, "ai_mode");
    if (!modes) return;
    for (void* child = server_408b4700(modes, nullptr); child && self->group_count < GROUPS; child = server_408b4710(child, nullptr))
        if (same(server_408b44d0(child, nullptr), "group")) read(&self->groups[self->group_count++], script, child);
}

bool rupacitus::can_dive(const Boss* self) {
    for (int i = 0; i < self->group_count; ++i)
        if (self->groups[i].available < clock()) return true;
    return false;
}

void rupacitus::dive(Boss* self) {
    if (self->state >= SCRIPTED) return;
    float all = 0, before = 0;
    for (int i = 0; i < self->group_count; ++i)
        if (self->groups[i].available < clock()) all += self->groups[i].weight;
    const float picked = pick(all);
    for (int i = 0; i < self->group_count; ++i) {
        Group* group = &self->groups[i];
        if (group->available >= clock()) continue;
        before += group->weight;
        if (picked >= before) continue;
        self->group = group;  // 180c33300
        set_state(self, SWIMMING);
        group->remaining = group->most;
        group->success = group->bubble = false;
        for (int& javelins : self->javelins) javelins = 0;
        tell_all("bubble_gauge_visible %d", 1);
        tell_all("bubble_gauge_init %d", group->remaining);
        if (group->has_first) server_4002e6e0(self, nullptr, condition_of(group->first));
        group->now = nullptr;
        group->available = clock() + group->rests;
        group->ends = clock() + group->lasts;
        for (int n = 0; n < group->count; ++n) group->actions[n].ready = group->actions[n].tell = true;
        return;
    }
}

void rupacitus::leave(Boss* self) {
    Group* group = self->group;
    self->group = nullptr;
    if (!group) return;
    set_state(self, ON_GROUND);  // 180c33a00
    tell_all("bubble_gauge_visible %d", 0);
    if (server_4002e740(self, nullptr, COND_FLINCH) || !group->success) return;
    if (void* mode = server_403a5860(self, nullptr)) server_403938c0(mode, nullptr, TIRED, 0);
}

void rupacitus::select(Boss* self) {
    Group* group = self->group;
    if (!group || self->state != SWIMMING || (group->now && group->now->kind == ESCAPE)) return;
    if (group->success || group->ends <= clock()) return server_4002e6e0(self, nullptr, COND_ESCAPE);
    float all = 0, before = 0;
    for (int i = 0; i < group->count; ++i)
        if (group->actions[i].ready) all += group->actions[i].weight;
    const float picked = pick(all);
    for (int i = 0; i < group->count; ++i) {
        if (!group->actions[i].ready) continue;
        before += group->actions[i].weight;
        if (picked < before) return server_4002e6e0(self, nullptr, condition_of(group->actions[i]));
    }
}

void rupacitus::use(Boss* self, int condition) {
    Group* group = self->group;
    if (!group) return;
    Action* found = nullptr;
    for (int i = 0; i < group->count && !found; ++i)
        if (condition_of(group->actions[i]) == condition) found = &group->actions[i];
    if (!found && group->has_first && condition_of(group->first) == condition) found = &group->first;
    if (found && found != group->now && group->now && (group->now->kind == PROJECTILE || group->now->kind == AREA_ATTACK)) group->now->ready = true;
    group->now = found;
}

bool rupacitus::start(Boss* self) {
    Group* group = self->group;
    Action* action = group ? group->now : nullptr;
    if (!action) return true;
    action->ready = false;
    self->in_water = true;
    group->bubble = action->kind == PROJECTILE || action->kind == AREA_ATTACK;
    switch (action->kind) {
        case READY:  // 180c396a0
            stand_up(self);
            play(self, VERTICAL);
            action->ends = clock() + action->lasts;
            break;
        case AREA_ATTACK:  // 180c39760
            action->ends = clock() + action->lasts;
            play(self, HORIZONTAL);
            action->node = NO_NODE;
            go_on(self, action);
            break;
        case PROJECTILE:  // 180c39830
            action->ends = clock() + action->lasts;
            action->thrown = action->rushes = 0;
            action->next = clock() + action->period;
            action->next_rush = clock() + action->rush_period;
            action->step = FIRST_NODE;
            if (action->tell) server_402fb1f0("#Heroes_Message_rupacitus_swim_bubble", nullptr, 5.0f);
            action->tell = false;
            break;
        case ESCAPE:  // 180c39570
            play(self, HORIZONTAL);
            go_away(self, action);
            action->step = AWAY;
            break;
    }
    return false;
}

bool rupacitus::run(Boss* self) {
    Action* action = self->group ? self->group->now : nullptr;
    if (!action) return true;
    switch (action->kind) {
        case READY: return !(field<unsigned>(self, EFFECTS) & NO_INTERPOLATION) && action->ends < clock();  // 180c38670
        case PROJECTILE: return run_projectile(self, action);
        case AREA_ATTACK: return run_area_attack(self, action);
        default: return run_escape(self, action);
    }
}

void rupacitus::move(Boss* self, float seconds) {
    const Action* action = self->group ? self->group->now : nullptr;
    if (!action) return;
    if (action->kind == READY) {  // 180c381b0: still turning in the water, he only goes ahead
        if (field<unsigned>(self, EFFECTS) & NO_INTERPOLATION) return;
        const Vector velocity = rope::unit(forward_of(self)) * RISES;
        return server_4010a270(self, nullptr, &velocity);
    }
    ask(self, AUTO_MOVEMENT, 0, 0);  // 180c37eb0
    if (self->state != SWIMMING) return;
    Vector forward = forward_of(self);
    forward = rope::unit(forward + (rope::unit(action->to - rope::origin(self)) - forward) * (seconds * action->turn * action->turn_by));
    const Vector velocity = forward * (action->speed * action->speed_by * (action->way.z > 0 ? action->up_by : action->down_by));
    server_4010a270(self, nullptr, &velocity);
    Vector angles;
    server_408efad0(&forward, &angles);
    server_4010cfe0(self, nullptr, &angles);
}

bool rupacitus::on_swim_event(Boss* self, const anim_event::Event* event) {
    const Action* action = self->state >= SCRIPTED && self->group ? self->group->now : nullptr;
    if (!action) return false;
    if (action->kind == AREA_ATTACK && event->id == shared_event("AE_RUPACITUS_SWIM_CREATE_ANIMATING_AREA_ATTACK")) {  // 180c36590
        int nearest = 0;
        for (int i = 1; i < EDGES; ++i)
            if (rope::length(rope::origin(self) - self->area_attack[i]) < rope::length(rope::origin(self) - self->area_attack[nearest])) nearest = i;
        struct Whole { anim_event::Event start; int rest[14]; };  // Of animevent_t, for who reads more than its start
        const Whole create = {{CREATE_AREA_ATTACK, event->options}, {}}, change = {{CHANGE_AREA_ATTACK, TURNS[nearest]}, {}};
        server_403d7a90(self, nullptr, &create);
        server_403d7a90(self, nullptr, &change);
        return true;
    }
    if (action->kind != PROJECTILE || event->id != rush_end_event()) return false;
    const anim_event::Words words(event->options);  // 180c36b40: he comes out on the side opposite to the one he left by
    if (words.count() != 1) return true;
    constexpr const char* OPPOSITE[] = {"west", "east", "south", "north", ""};
    const char* side = OPPOSITE[side_of(action->side)];
    const Handles points = points_of(self, words.text(0));
    Vector to{};
    for (int i = 0; i < points.count; ++i) {
        void* point = rope::from_handle(points.list[i]);
        if (point && same(name_of(point), side)) to = rope::origin(point);
    }
    const Vector angles = turned_to(words.text(0), side), still{};
    ask(self, TELEPORT, &to, &angles, &still);
    return true;
}

void rupacitus::burst(Boss* self) {
    Group* group = self->group;
    if (!group || !group->bubble) return;
    group->remaining = group->remaining > 1 ? group->remaining - 1 : 0;
    tell_all("bubble_gauge_reduce");
    if (group->remaining) return;
    group->success = true;
    server_4035faa0(-1, OUT_OF_WATER);
    lose_life(self);
    if (self->state == SWIMMING) server_4002e6e0(self, nullptr, COND_ESCAPE);
}
