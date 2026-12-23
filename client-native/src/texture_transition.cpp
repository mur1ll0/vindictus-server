// The 1.69 keeps, for each entity, a list of objects that change the variables of its materials before they are drawn
// (BaseMaterialParamModifier: statues, frozen monsters). Ours is one more of them.
#include "../include/anim_events.h"
#include "../include/texture_transition.h"

using client::field;
using client::method;

CLIENT(380fa0c0, void*, __cdecl, (unsigned bytes));                                 // Memory the list can give back
CLIENT(3808a7a0, void, __fastcall, (void* list, void*, int more));                  // Room in the list
CLIENT(386c1270, void*, __fastcall, (void* modifier, void*, const char* material));  // Base; "" is every material
using Methods = void*[6];
CLIENT_DATA(38bae428, Methods);                                                     // Its methods
CLIENT_DATA(38c8f09c, unsigned char*);                                              // Global variables

namespace {
constexpr unsigned MODIFIERS = 0x7e4, RENDERABLE = 4, TIME = 0x0c;
constexpr int FIND_ATTACHMENT = 35, MATRIX_OF_ATTACHMENT = 36;  // In the table at RENDERABLE
constexpr int BIND = 1, UNBIND = 2, METHODS = 6;
constexpr int FIND_VARIABLE = 49, SET_NUMBER = 4, SET_THREE = 11, SET_TWO = 12;  // Of a material and of its variables
constexpr float FAR_AWAY = 100000.0f, BORDER = 10.0f;

struct List { void** items; int room, grows, count; void** shown; };

struct Modifier {
    unsigned char base[0x38];
    enum Mode { OFF, TIMED, AMOUNT, WHOLE } mode;
    float width, speed, reach, start, most, amount, grown;
    float outer, inner, from[3];
    bool back;
    char point[48];
    int state_id, param_id, point_id;
};

float now() { return field<float>(data_38c8f09c, TIME); }
float least(float a, float b) { return a < b ? a : b; }
float not_below_zero(float a) { return a > 0.0f ? a : 0.0f; }

void* variable(void* material, const char* name, int* id) {
    return method<void*(__fastcall*)(void*, void*, const char*, int*)>(material, FIND_VARIABLE)(material, nullptr, name, id);
}
void set_state(Modifier* self, void* material, int state) {
    if (void* found = variable(material, "$transition_state", &self->state_id))
        method<void(__fastcall*)(void*, void*, int)>(found, SET_NUMBER)(found, nullptr, state);
}
void __fastcall bind(Modifier* self, void*, void* material) {
    set_state(self, material, self->mode != Modifier::OFF);
    if (self->mode == Modifier::OFF) return;
    if (void* found = variable(material, "$transition_param", &self->param_id))
        method<void(__fastcall*)(void*, void*, float, float)>(found, SET_TWO)(found, nullptr, self->outer, self->inner);
    if (void* found = variable(material, "$transition_point", &self->point_id))
        method<void(__fastcall*)(void*, void*, float, float, float)>(found, SET_THREE)(found, nullptr, self->from[0], self->from[1], self->from[2]);
}
// The material also belongs to whoever has no modifier.
void __fastcall unbind(Modifier* self, void*, void* material) {
    if (material) set_state(self, material, 0);
}

void* methods[METHODS];

Modifier* find(void* entity) {
    const List& list = field<List>(entity, MODIFIERS);
    for (int i = 0; i < list.count; ++i)
        if (list.items[i] && *static_cast<void***>(list.items[i]) == methods) return static_cast<Modifier*>(list.items[i]);
    return nullptr;
}
Modifier* find_or_add(void* entity) {
    if (Modifier* found = find(entity)) return found;
    void* memory = client_380fa0c0(sizeof(Modifier));
    if (!memory) return nullptr;
    auto* made = static_cast<Modifier*>(client_386c1270(memory, nullptr, ""));
    if (!methods[0]) {
        for (int i = 0; i < METHODS; ++i) methods[i] = data_38bae428[i];
        methods[BIND] = reinterpret_cast<void*>(bind), methods[UNBIND] = reinterpret_cast<void*>(unbind);
    }
    *reinterpret_cast<void***>(made) = methods;
    made->mode = Modifier::OFF;
    made->reach = made->grown = made->outer = made->inner = 0.0f;
    made->from[0] = made->from[1] = made->from[2] = 0.0f;
    made->point[0] = 0;
    made->state_id = made->param_id = made->point_id = 0;
    List& list = field<List>(entity, MODIFIERS);
    if (list.count + 1 > list.room) client_3808a7a0(&list, nullptr, list.count + 1 - list.room);
    list.shown = list.items;
    list.items[list.count++] = made;
    return made;
}

void step(Modifier& m, void* entity) {
    if (m.mode == Modifier::WHOLE) {
        m.outer = m.inner = FAR_AWAY;
    } else if (m.mode == Modifier::AMOUNT) {
        m.grown = least(m.grown + m.speed * (now() - m.start), m.most > 0.0f ? m.amount / m.most * m.reach : 0.0f);
        m.start = now();
        m.outer = m.grown, m.inner = m.grown - BORDER;
    } else {
        const float passed = now() - m.start;
        m.outer = m.back ? not_below_zero(m.reach - m.speed * passed) : least(m.speed * passed, m.reach);
        m.inner = m.back ? not_below_zero(m.reach - m.speed * (passed + m.width)) : least(m.speed * (passed - m.width), m.reach);
    }
    void* drawn = static_cast<unsigned char*>(entity) + RENDERABLE;
    const int which = method<int(__fastcall*)(void*, void*, const char*)>(drawn, FIND_ATTACHMENT)(drawn, nullptr, m.point);
    float matrix[12];
    if (method<bool(__fastcall*)(void*, void*, int, float*)>(drawn, MATRIX_OF_ATTACHMENT)(drawn, nullptr, which, matrix))
        for (int i = 0; i < 3; ++i) m.from[i] = matrix[i * 4 + 3];
}
void name(Modifier& m, const char* point) {
    int used = 0;
    for (; point[used] && used < static_cast<int>(sizeof(m.point)) - 1; ++used) m.point[used] = point[used];
    m.point[used] = 0;
}
}  // namespace

namespace texture_transition {

void start(void* entity, float width, float speed, float reach, const char* point, bool back) {
    Modifier* m = find_or_add(entity);
    if (!m) return;
    if (m->mode != Modifier::AMOUNT) m->mode = Modifier::TIMED;  // An amount goes on with this point and reach.
    m->width = width, m->speed = speed, m->reach = reach, m->start = now(), m->back = back;
    name(*m, point);
}

void follow(void* entity, bool on, float most, float amount) {
    Modifier* m = on ? find_or_add(entity) : find(entity);
    if (!m) return;
    if (!on) m->grown = 0.0f;
    if (on && m->mode != Modifier::AMOUNT) m->start = now();
    m->mode = on ? Modifier::AMOUNT : Modifier::OFF;
    m->most = most, m->amount = amount;
}

void whole(void* entity, bool on) {
    if (Modifier* m = on ? find_or_add(entity) : find(entity)) m->mode = on ? Modifier::WHOLE : Modifier::OFF;
}

}  // namespace texture_transition

// Draws the entity (C_BaseAnimating virtual 197)
ORIGINAL(38028e10, int, __fastcall, (void* self, void*, int flags));
REPLACE(38028e10, int, __fastcall, (void* self, void*, int flags)) {
    if (methods[0] && field<List>(self, MODIFIERS).count > 0) {
        Modifier* m = find(self);
        if (m && m->mode != Modifier::OFF) step(*m, self);
    }
    return original_38028e10(self, nullptr, flags);
}
