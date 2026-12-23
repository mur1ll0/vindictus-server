// Camera held by two points of an entity, as the camera manager of the NA client does (180a57170 turns it on, 180a4ce30
// places it, inside C_CameraManager::Update). The 1.69 also has one of its own, 3855aa40, that only the command
// cc_camera_to_entity_attachment_on uses: the Dullahan of our server asks for that one. The Abomination, the Eochaid and the Neit of the
// NA use it, each with its own command.
//
// The other one, of AE_CL_ENABLE_CAM_REGULAR_DIST, stays by the player at a distance and looks at the monster: kind 12 of
// the NA (180aca940 turns it on, 180a63d70 places it, 180ac9100 turns it off).
#include "../include/engine169.h"
#include "../include/entity_camera.h"

CLIENT(38054ef0, void*, __cdecl, (int entity));                                      // Entity by number
CLIENT(38557220, void*, __cdecl, (void));                                            // The camera manager
CLIENT(385546c0, void, __fastcall, (void* manager, void*, int kind, int));           // Camera of that kind
CLIENT(38557fa0, void, __fastcall, (void* manager, void*, int kind, float));         // Back from it
CLIENT(385546a0, void**, __fastcall, (void* manager, void*, void** controller));     // The one in use
CLIENT(38973c90, void, __cdecl, (const float* forward, float* angles));              // VectorAngles
CLIENT(38063690, void*, __cdecl, (void));                                            // The local player
CLIENT_DATA(38c8f09c, unsigned char*);                                               // Global variables

namespace {
using client::method;

struct View { float place[3], angles[3], field_of_view, distance; int flags; };

constexpr int LOOK_AT = 3, MOST_ENTITIES = 2048, NAME = 48;
constexpr unsigned RENDERABLE = 4;
constexpr int HANDLE = 2, FIND_ATTACHMENT = 35, PLACE_OF_ATTACHMENT = 37;  // The last two in the table at RENDERABLE
constexpr int SET_VIEW = 3, KIND = 6, LOOK_AT_ENTITY = 18, RELEASE = 21;    // Of the camera
constexpr int PLAYER_PLACE = 171, BULLET = 8;
constexpr unsigned TIME = 0x0c;
constexpr const char* SIGHT = "anim_attachment_CAM";

bool on;
int number, handle;
char from[NAME], to[NAME];

struct {
    enum { OFF, ON, LEAVING } state;
    int number, handle;
    float right, ahead, least;    // Where it stands from the player, and how far from the monster
    float start, time;            // Of the way there or back
    View before;                  // Where the way starts
} beside;
View shown;  // The last one the player saw

float now() { return client::field<float>(data_38c8f09c, TIME); }

void keep(char (&kept)[NAME], const char* text) {
    int used = 0;
    for (; text && text[used] && used < NAME - 1; ++used) kept[used] = text[used];
    kept[used] = 0;
}
int handle_of(void* entity) { return *method<const int*(__fastcall*)(void*, void*)>(entity, HANDLE)(entity, nullptr); }
int attachment(void* entity, const char* name) {
    void* drawn = static_cast<unsigned char*>(entity) + RENDERABLE;
    return method<int(__fastcall*)(void*, void*, const char*)>(drawn, FIND_ATTACHMENT)(drawn, nullptr, name);
}
bool place_of(void* entity, int which, float* place, float* angles) {
    void* drawn = static_cast<unsigned char*>(entity) + RENDERABLE;
    return method<bool(__fastcall*)(void*, void*, int, float*, float*)>(drawn, PLACE_OF_ATTACHMENT)(drawn, nullptr, which, place, angles);
}
}  // namespace

namespace entity_camera {

void* find(const char* name) {
    for (int i = 1; i < MOST_ENTITIES; ++i)
        if (void* entity = client_38054ef0(i))
            if (attachment(entity, name) > 0) return entity;
    return nullptr;
}

void follow(void* entity, const char* place, const char* target) {
    void* manager = client_38557220();
    if (!entity || !manager) return;
    handle = handle_of(entity);
    for (number = 1; number < MOST_ENTITIES && client_38054ef0(number) != entity;) ++number;
    keep(from, place), keep(to, target);
    on = true;
    client_385546c0(manager, nullptr, LOOK_AT, 0);
    // The camera of this kind looks at an entity, as the giant of Havan asks (3874a4b0); what it finds is replaced below.
    void* camera = nullptr;
    client_385546a0(manager, nullptr, &camera);
    if (!camera) return;
    method<void(__fastcall*)(void*, void*, void*)>(camera, LOOK_AT_ENTITY)(camera, nullptr, entity);
    method<void(__fastcall*)(void*, void*)>(camera, RELEASE)(camera, nullptr);
}

void beside_player(void* entity, float time, float right, float ahead, float least) {
    void* manager = client_38557220();
    if (!entity || !manager || beside.state == beside.ON) return;
    void* camera = nullptr;
    client_385546a0(manager, nullptr, &camera);
    if (!camera) return;
    const int kind = method<int(__fastcall*)(void*, void*)>(camera, KIND)(camera, nullptr);
    method<void(__fastcall*)(void*, void*)>(camera, RELEASE)(camera, nullptr);
    if (kind == BULLET) return;
    for (beside.number = 1; beside.number < MOST_ENTITIES && client_38054ef0(beside.number) != entity;) ++beside.number;
    beside.handle = handle_of(entity);
    beside.right = right, beside.ahead = ahead, beside.least = least;
    beside.start = now(), beside.time = time, beside.before = shown;
    beside.state = beside.ON;
    client_385546c0(manager, nullptr, LOOK_AT, 0);
    client_385546a0(manager, nullptr, &camera);
    if (!camera) return;
    method<void(__fastcall*)(void*, void*, void*)>(camera, LOOK_AT_ENTITY)(camera, nullptr, entity);
    method<void(__fastcall*)(void*, void*)>(camera, RELEASE)(camera, nullptr);
}

void leave_player(float time, bool turn) {
    void* manager = client_38557220();
    if (beside.state != beside.ON || !manager) return;
    beside.start = now(), beside.time = time, beside.before = shown;
    beside.state = beside.LEAVING;
    client_38557fa0(manager, nullptr, LOOK_AT, 0);
    if (!turn) return;
    // The camera of the player goes on looking the same way.
    void* camera = nullptr;
    client_385546a0(manager, nullptr, &camera);
    if (!camera) return;
    method<void(__fastcall*)(void*, void*, View)>(camera, SET_VIEW)(camera, nullptr, shown);
    method<void(__fastcall*)(void*, void*)>(camera, RELEASE)(camera, nullptr);
}

void leave() {
    void* manager = client_38557220();
    if (!on || !manager) return;
    on = false;
    client_38557fa0(manager, nullptr, LOOK_AT, 0);
}

}  // namespace entity_camera

namespace {

bool look_from_player(View* view) {
    void *entity = client_38054ef0(beside.number), *player = client_38063690();
    if (!entity || !player || handle_of(entity) != beside.handle) return false;
    float sight[3] = {}, unused[3], from_player[3];
    place_of(entity, attachment(entity, SIGHT), sight, unused);
    method<float*(__fastcall*)(void*, void*, float*)>(player, PLAYER_PLACE)(player, nullptr, from_player);
    float x = sight[0] - from_player[0], y = sight[1] - from_player[1];
    const float away = client::root(x * x + y * y);
    if (away > 0.0f) x /= away, y /= away;
    // Nearer than `least` it goes back. The NA also reads an offset upwards, which its own sum leaves at zero.
    const float ahead = beside.ahead - (beside.least > away ? beside.least - away : 0.0f);
    view->place[0] = from_player[0] + x * ahead + y * beside.right;
    view->place[1] = from_player[1] + y * ahead - x * beside.right;
    view->place[2] = from_player[2];
    const float forward[3] = {sight[0] - view->place[0], sight[1] - view->place[1], sight[2] - view->place[2]};
    client_38973c90(forward, view->angles);
    return true;
}

float turned(float from_angle, float to_angle, float part) {
    float turn = to_angle - from_angle;
    while (turn > 180.0f) turn -= 360.0f;
    while (turn < -180.0f) turn += 360.0f;
    return from_angle + turn * part;
}

void place_beside(View* view) {
    if (beside.state == beside.ON && !look_from_player(view)) entity_camera::leave_player(1.0f, true);
    if (beside.state == beside.OFF) return;
    float part = beside.time > 0.0f ? (now() - beside.start) / beside.time : 1.0f;
    if (part >= 1.0f || part < 0.0f) {
        if (beside.state == beside.LEAVING) beside.state = beside.OFF;
        return;
    }
    part = part * part * (3.0f - 2.0f * part);
    for (int i = 0; i < 3; ++i) {
        view->place[i] = beside.before.place[i] + (view->place[i] - beside.before.place[i]) * part;
        view->angles[i] = turned(beside.before.angles[i], view->angles[i], part);
    }
}
}  // namespace

// Step of C_CameraManager::Update between the camera in use and the final place.
ORIGINAL(38555360, void, __fastcall, (void* manager, void*, View* view));
REPLACE(38555360, void, __fastcall, (void* manager, void*, View* view)) {
    void* entity = on ? client_38054ef0(number) : nullptr;
    const int first = entity && handle_of(entity) == handle ? attachment(entity, from) : 0;
    float place[3], angles[3], target[3], unused[3];
    if (first > 0 && place_of(entity, first, place, angles)) {
        const int second = to[0] ? attachment(entity, to) : 0;
        if (second > 0 && place_of(entity, second, target, unused)) {
            const float forward[3] = {target[0] - place[0], target[1] - place[1], target[2] - place[2]};
            client_38973c90(forward, angles);
        }
        for (int i = 0; i < 3; ++i) view->place[i] = place[i], view->angles[i] = angles[i];
    }
    place_beside(view);
    shown = *view;
    original_38555360(manager, nullptr, view);
}
