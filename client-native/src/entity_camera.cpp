// Camera held by two points of an entity: the camera manager of the NA client has it (180a57170 turns it on, 180a4ce30
// places it, inside C_CameraManager::Update) and the 1.69 one does not. The Abomination, the Eochaid and the Neit of the
// NA use it, each with its own command.
#include "../include/engine169.h"
#include "../include/entity_camera.h"

CLIENT(38054ef0, void*, __cdecl, (int entity));                                      // Entity by number
CLIENT(38557220, void*, __cdecl, (void));                                            // The camera manager
CLIENT(385546c0, void, __fastcall, (void* manager, void*, int kind, int));           // Camera of that kind
CLIENT(38557fa0, void, __fastcall, (void* manager, void*, int kind, float));         // Back from it
CLIENT(385546a0, void**, __fastcall, (void* manager, void*, void** controller));     // The one in use
CLIENT(38973c90, void, __cdecl, (const float* forward, float* angles));              // VectorAngles

namespace {
using client::method;

struct View { float place[3], angles[3], field_of_view, distance; int flags; };

constexpr int LOOK_AT = 3, MOST_ENTITIES = 2048, NAME = 48;
constexpr unsigned RENDERABLE = 4;
constexpr int HANDLE = 2, FIND_ATTACHMENT = 35, PLACE_OF_ATTACHMENT = 37;  // The last two in the table at RENDERABLE
constexpr int LOOK_AT_ENTITY = 18, RELEASE = 21;                           // Of the camera

bool on;
int number, handle;
char from[NAME], to[NAME];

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

void leave() {
    void* manager = client_38557220();
    if (!on || !manager) return;
    on = false;
    client_38557fa0(manager, nullptr, LOOK_AT, 0);
}

}  // namespace entity_camera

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
    original_38555360(manager, nullptr, view);
}
