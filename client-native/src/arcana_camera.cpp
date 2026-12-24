// The camera that stays at a point of the map (kind 13 of the NA client, 180a5c290 to 180a668b0), the one that looks at the player
// from a fixed side (kind 14, 180a5c260 to 180a66850) and what goes with both: while the player holds the same keys, they go on
// walking the way they were walking before the camera moved.
#include "../include/arcana.h"

using client::field;
using client::method;
using arcana::Point;

namespace {
struct View { Point pivot, angles; float field_of_view, distance; bool flag; };
static_assert(sizeof(View) == 36);
}  // namespace

CLIENT(380fa0c0, void*, __cdecl, (unsigned bytes));
CLIENT(3855ad40, void*, __fastcall, (View* view, void*));                                       // Usual view
CLIENT(3855ab80, void, __fastcall, (View* view, void*, float field_of_view));
CLIENT(3855e6a0, void, __fastcall, (View* view, void*, const Point* place, bool));              // Where the camera stands
CLIENT(3855e930, void, __fastcall, (View* view, void*, const Point* angles, bool));
CLIENT(3854b600, void*, __fastcall, (void* camera, void*, const char* name, View view));        // BaseCameraController_Point
CLIENT(38547ee0, void, __fastcall, (void* camera, void*, View view));                           // Its SetView
CLIENT(3854db40, void*, __fastcall, (void** holder, void*, void* camera));                      // Holds one more reference
CLIENT(385516d0, void*, __fastcall, (void* manager, void*));                                    // What goes from one camera to the other
CLIENT(385546a0, void**, __fastcall, (void* manager, void*, void** camera));                    // The one in use
CLIENT(385546c0, void, __fastcall, (void* manager, void*, int kind, int));
CLIENT(38557fa0, void, __fastcall, (void* manager, void*, int kind, float));
CLIENT(3854b6c0, bool, __fastcall, (void* camera, void*));                                      // Answers of BaseCameraController_Point
CLIENT(3854b6f0, bool, __fastcall, (void* camera, void*));
CLIENT(3854b730, bool, __fastcall, (void* camera, void*));
CLIENT(385516c0, unsigned char*, __fastcall, (void* manager, void*));                           // The camera of the screen
CLIENT(38551d80, void*, __fastcall, (void* way, void*, int flags));                             // SineDeaccelCameraTransitioner: destructor
CLIENT(3854fd60, void, __fastcall, (void* way, void*));                                         // Its end
CLIENT(385501e0, void, __fastcall, (void* way, void*, View* view));                             // And its step
CLIENT(389793a0, void, __cdecl, (const Point* angles, float* quaternion));                      // AngleQuaternion
CLIENT(389793e0, void, __cdecl, (const float* quaternion, Point* angles));                      // QuaternionAngles
CLIENT(38973950, void, __cdecl, (const Point* angles, Point* forward));                           // AngleVectors
CLIENT(38979200, void, __cdecl, (const float* from, const float* to, float part, float* out));  // QuaternionSlerp
using WayTable = void*[6];
CLIENT_DATA(38b885bc, WayTable);                                                                // From its run-time type
CLIENT_DATA(38c8f09c, unsigned char*);                                                          // Global variables
CLIENT_DATA(38fe00a0, Point);                                                                   // No place: vec3_origin
CLIENT_DATA(38fe00ac, Point);                                                                   // No angles
CLIENT(386f1b50, void*, __cdecl, (void));                                                       // The local player
CLIENT(386ace30, const Point*, __cdecl, (void));                                                // Angles of the camera
using CameraTable = void*[26];
CLIENT_DATA(38b86f3c, CameraTable);  // CamController_AllFixedCamera, the nearest the 1.69 has

namespace {
constexpr int SET_VIEW = 3, UPDATE = 4, GET_VIEW = 5, KIND = 6, RELEASE = 21, BEGIN = 1, CLIENT_COMMAND = 7, HAS = 14, BULLET_TIME = 0xe;
constexpr unsigned VIEW = 0x128, CAMERA_SIZE = 0x174, MANAGER = 0x1958, STATE = 0x187c, SCREEN_VIEW = 0x540;

struct PointCamera {
    unsigned char base[CAMERA_SIZE];
    Point player, place, angles;  // NA +0x188
    bool follow;
};
struct AngleCamera {
    unsigned char base[CAMERA_SIZE];
    Point angles;  // NA +0x188
    float distance, height;
};
constexpr float NOTHING = 1.1920929e-07f;

float now() { return field<float>(data_38c8f09c, 0x0c); }
bool equal(const Point& a, const Point& b) { return a.x == b.x && a.y == b.y && a.z == b.z; }
Point minus(const Point& a, const Point& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
float size(const Point& a) { return client::root(a.x * a.x + a.y * a.y + a.z * a.z); }
float near_or_far(float value) { return value < 0 ? -value : value; }

View* __fastcall update(PointCamera* self, void*, void*, void* player) {  // 180a63a10
    constexpr float FIELD_OF_VIEW = 75.0f;
    constexpr int PLACE = 9;
    if (self->follow && player) {
        const Point at = *method<const Point*(__fastcall*)(void*, void*)>(player, PLACE)(player, nullptr);
        if (equal(self->player, data_38fe00a0)) self->player = at;
        const Point moved = minus(at, self->player);
        if (size(moved) >= NOTHING) {
            self->player = at;
            self->place = {self->place.x + moved.x, self->place.y + moved.y, self->place.z + moved.z};
        }
    }
    View& view = field<View>(self, VIEW);
    client_3855e6a0(&view, nullptr, &self->place, false);  // By the angles it still has: right from the second time on
    client_3855e930(&view, nullptr, &self->angles, false);
    client_3855ab80(&view, nullptr, FIELD_OF_VIEW);
    return &view;
}
bool turning;  // The mouse is at work while the view is held.
void __fastcall set_view(void* self, void*, View view) {
    if (!turning) client_38547ee0(self, nullptr, view);
}
int __fastcall kind(void*, void*) { return arcana::POINT_CAMERA; }
int __fastcall level(void*, void*) { return 3; }  // ICameraControllable 180a5f690: over the camera of the player

View* __fastcall update_angle(AngleCamera* self, void*, void*, void* player) {  // 180a638f0
    constexpr int PLACE = 9;
    View& view = field<View>(self, VIEW);
    if (player) {  // The NA places it at nowhere without one; nobody asks for that.
        const Point at = *method<const Point*(__fastcall*)(void*, void*)>(player, PLACE)(player, nullptr);
        Point ahead;
        client_38973950(&self->angles, &ahead);
        const Point place = {at.x - ahead.x * self->distance, at.y - ahead.y * self->distance, at.z + self->height - ahead.z * self->distance};
        client_3855e6a0(&view, nullptr, &place, false);
    }
    client_3855e930(&view, nullptr, &self->angles, false);
    return &view;
}
int __fastcall kind_angle(void*, void*) { return arcana::ANGLE_CAMERA; }
bool __fastcall yes(void*, void*) { return true; }  // 180a66850; the one of the point answers no (180a668b0)

void** camera_table(int which) {
    static void* tables[2][26];
    const bool angle = which == arcana::ANGLE_CAMERA;
    void** table = tables[angle];
    if (table[0]) return table;
    for (int i = 0; i < 26; ++i) table[i] = data_38b86f3c[i];
    table[SET_VIEW] = reinterpret_cast<void*>(set_view);
    table[UPDATE] = angle ? reinterpret_cast<void*>(update_angle) : reinterpret_cast<void*>(update);
    table[KIND] = angle ? reinterpret_cast<void*>(kind_angle) : reinterpret_cast<void*>(kind), table[9] = reinterpret_cast<void*>(level);
    if (angle) table[8] = reinterpret_cast<void*>(yes);
    table[11] = reinterpret_cast<void*>(client_3854b6c0), table[22] = reinterpret_cast<void*>(client_3854b6f0), table[23] = reinterpret_cast<void*>(client_3854b730);
    return table;
}

struct InUse {  // Held while it is looked at
    void* camera = nullptr;
    explicit InUse(void* manager) { client_385546a0(manager, nullptr, &camera); }
    ~InUse() {
        if (camera) method<void(__fastcall*)(void*, void*)>(camera, RELEASE)(camera, nullptr);
    }
    InUse(const InUse&) = delete;
    InUse& operator=(const InUse&) = delete;
    bool is(int which) const { return camera && method<int(__fastcall*)(void*, void*)>(camera, KIND)(camera, nullptr) == which; }
    void view(View* to) const { method<void*(__fastcall*)(void*, void*, View*)>(camera, GET_VIEW)(camera, nullptr, to); }
};

// --- The way from one camera to the other ---

// The manager of the NA has one SineDeaccelCameraTransitioner of each kind and this camera takes the third (180a56b90), whose step
// is 180a6d3f0. The 1.69 has room for one: ours, that is the usual one until it is asked for the other.
struct Way {
    struct Usual {
        void** table;
        bool running, has_to;
        View from, to;
        float time, start;
        void(__cdecl* then)();
    } usual, waiting;  // What the usual one was doing meanwhile
    bool straight, leaving;
    bool held;         // Byte 0x76 of the manager in the NA
};
static_assert(sizeof(Way::Usual) == 0x5c);

float sine(float value) {
    __asm fld value
    __asm fsin
    __asm fstp value
    return value;
}

void __fastcall end(Way* self, void*) {
    client_3854fd60(self, nullptr);
    if (!self->leaving) return;
    self->usual = self->waiting;
    self->straight = self->leaving = false;
}

void __fastcall step(Way* self, void*, View* view) {
    if (!self->straight) return client_385501e0(self, nullptr, view);
    const View& from = self->usual.from;
    if (size(minus(view->angles, from.angles)) < NOTHING && size(minus(view->pivot, from.pivot)) < NOTHING &&
        near_or_far(view->distance - from.distance) < NOTHING && near_or_far(view->field_of_view - from.field_of_view) < NOTHING)
        end(self, nullptr);
    if (!self->usual.running) return;
    const float part = (now() - self->usual.start) / self->usual.time;
    if (!(part <= 1)) return end(self, nullptr);
    float done = sine(part * 3.141592f * 0.5f);
    done = done < 0 ? 0 : done > 1 ? 1 : done;

    View shown;
    client_3855ad40(&shown, nullptr);
    Point angles = from.angles;
    if (!equal(view->angles, from.angles)) {
        float first[4], last[4], between[4];
        client_389793a0(&from.angles, first);
        client_389793a0(&view->angles, last);
        client_38979200(first, last, done, between);
        client_389793e0(between, &angles);
    }
    client_3855e930(&shown, nullptr, &angles, true);
    client_3855ab80(&shown, nullptr, (view->field_of_view - from.field_of_view) * done + from.field_of_view);
    const Point way = minus(view->pivot, from.pivot);
    shown.pivot = {way.x * done + from.pivot.x, way.y * done + from.pivot.y, way.z * done + from.pivot.z};
    client::copy(view, &shown, sizeof(View));
}

Way* way_of(void* manager) {
    static void* table[6];
    constexpr unsigned WAY = 0x20;
    constexpr int END = 2, STEP = 3, FREE = 1;
    void* usual = client_385516d0(manager, nullptr);
    if (!usual) return nullptr;
    if (*static_cast<void***>(usual) == table + 1) return static_cast<Way*>(usual);
    auto* way = static_cast<Way*>(client_380fa0c0(sizeof(Way)));
    if (!way) return nullptr;
    for (int i = 0; i < 6; ++i) table[i] = data_38b885bc[i];
    table[END + 1] = reinterpret_cast<void*>(end), table[STEP + 1] = reinterpret_cast<void*>(step);
    client::copy(&way->usual, usual, sizeof(Way::Usual));
    way->usual.table = table + 1;
    way->straight = way->leaving = way->held = false;
    client_38551d80(usual, nullptr, FREE);
    field<Way*>(manager, WAY) = way;
    return way;
}
void take_straight(Way* way) {
    way->leaving = false;
    if (way->straight) return;
    way->straight = true;
    client::copy(&way->waiting, &way->usual, sizeof(Way::Usual));
    way->usual.running = false, way->usual.then = nullptr;
}

void go_from(void* manager, const View& view, float time, void(__cdecl* then)()) {
    void* way = client_385516d0(manager, nullptr);
    if (way) method<void(__fastcall*)(void*, void*, const View*, float, const View*, void(__cdecl*)())>(way, BEGIN)(way, nullptr, &view, time, nullptr, then);
}
void run(const char* command) { method<void(__fastcall*)(void*, void*, const char*)>(data_38cd2f0c, CLIENT_COMMAND)(data_38cd2f0c, nullptr, command); }

void __cdecl is_back() {  // 180ad9d00
    void* player = client_38063690();
    if (!player) return;
    void* manager = field<void*>(player, MANAGER);
    if (Way* way = manager ? way_of(manager) : nullptr) way->leaving = true;
    arcana::set_condition(player, arcana::AS_KEEP_MOVE_ANGLE, false);
}
}  // namespace

void arcana::hold_view(void* player, bool on) {
    void* manager = field<void*>(player, MANAGER);
    if (Way* way = manager ? way_of(manager) : nullptr) way->held = on;
}

template <typename Fill>
static void go_to(void* player, float time, int which, Fill fill) {
    void *state = field<void*>(player, STATE), *manager = field<void*>(player, MANAGER);
    if (!manager || (state && method<bool(__fastcall*)(void*, void*, int)>(state, HAS)(state, nullptr, BULLET_TIME))) return;
    const InUse before(manager);
    if (!before.camera) return;
    View view;
    before.view(&view);
    if (Way* way = way_of(manager)) take_straight(way);
    go_from(manager, view, time, nullptr);
    client_385546c0(manager, nullptr, which, 0);
    {
        const InUse now(manager);
        if (now.is(which)) fill(now.camera);
    }
    arcana::set_condition(player, arcana::AS_KEEP_MOVE_ANGLE, true);
    run("cc_shooting_mode 1;");
    engine::ask_server("item_skill_useable 0;");
}

void arcana::camera_to(void* player, float time, const Point& place, const Point& angles, bool follow) {
    go_to(player, time, POINT_CAMERA, [&](void* made) {
        auto& camera = *static_cast<PointCamera*>(made);
        camera.place = place, camera.angles = angles, camera.follow = follow;
    });
}
void arcana::camera_around(void* player, float time, const Point& angles, float distance, float height) {
    go_to(player, time, ANGLE_CAMERA, [&](void* made) {
        auto& camera = *static_cast<AngleCamera*>(made);
        camera.angles = angles, camera.distance = distance, camera.height = height;
    });
}

void arcana::camera_back(void* player, float time, bool turn, int which) {
    void* manager = field<void*>(player, MANAGER);
    if (!manager) return;
    const InUse now(manager);
    if (now.is(which)) {
        View view;
        now.view(&view);
        client_38557fa0(manager, nullptr, which, 0);
        go_from(manager, view, time, is_back);
        unsigned char* screen = turn ? client_385516c0(manager, nullptr) : nullptr;
        if (screen) {
            View turned = field<View>(screen, SCREEN_VIEW);
            client_3855e930(&turned, nullptr, &view.angles, false);
            const InUse next(manager);
            if (next.camera) method<void(__fastcall*)(void*, void*, View)>(next.camera, SET_VIEW)(next.camera, nullptr, turned);
        }
    }
    run("cc_shooting_mode 0;");
    engine::ask_server("item_skill_useable 1;");
}

// Makes the camera of each kind.
ORIGINAL(3854df20, void**, __cdecl, (void** holder, int which));
REPLACE(3854df20, void**, __cdecl, (void** holder, int which)) {
    const bool angle = which == arcana::ANGLE_CAMERA;
    if (which != arcana::POINT_CAMERA && !angle) return original_3854df20(holder, which);
    void* camera = client_380fa0c0(angle ? sizeof(AngleCamera) : sizeof(PointCamera));
    if (camera) {
        View usual;
        client_3855ad40(&usual, nullptr);
        client_3854b600(camera, nullptr, "Base Camera", usual);
        *static_cast<void***>(camera) = camera_table(which);
        if (angle) {
            auto& made = *static_cast<AngleCamera*>(camera);
            made.angles = data_38fe00ac, made.distance = made.height = 0;  // The NA leaves the two numbers as the memory was.
        } else {
            auto& made = *static_cast<PointCamera*>(camera);
            made.player = made.place = data_38fe00a0, made.angles = data_38fe00ac, made.follow = false;
        }
    }
    client_3854db40(holder, nullptr, camera);
    return holder;
}

// The mouse and the stick turn the camera in use. The NA skips both while the view is held (byte 0x76 of the manager, 180a527c0): the
// place of the mouse goes on being kept, and what the stick moved waits.
CLIENT_DATA(38ca8530, int);  // Last place of the mouse, or -1
CLIENT_DATA(38ca852c, int);
ORIGINAL(38555e50, void, __fastcall, (void* manager, void*));
REPLACE(38555e50, void, __fastcall, (void* manager, void*)) {
    constexpr unsigned STICK = 0x3ce8;
    struct Moved { int across, along; };
    const Way* way = way_of(manager);
    if (!way || !way->held) return original_38555e50(manager, nullptr);
    void* player = client_38063690();
    Moved kept_for_later = {};
    if (player) kept_for_later = field<Moved>(player, STICK), field<Moved>(player, STICK) = {};
    data_38ca8530 = data_38ca852c = -1;
    turning = true;
    original_38555e50(manager, nullptr);
    turning = false;
    if (player) field<Moved>(player, STICK) = kept_for_later;
}

// --- CHeroesInput: the way a player walks follows the camera, but not while they keep that condition ---

namespace {
constexpr unsigned MOVE_ANGLES = 0xcc, SCREEN_ANGLES = 0xd8, LAST_BUTTONS = 0x110;
const Point* kept;  // Instead of the angles of the camera, the next time they are asked for
}  // namespace

ORIGINAL(386ace30, const Point*, __cdecl, (void));
REPLACE(386ace30, const Point*, __cdecl, (void)) {
    if (!kept) return original_386ace30();
    const Point* answer = kept;
    kept = nullptr;
    return answer;
}

ORIGINAL(381ed920, void, __fastcall, (void* self, void*, float time));
REPLACE(381ed920, void, __fastcall, (void* self, void*, float time)) {  // 180e86c30
    constexpr int BUTTONS = 2;
    constexpr unsigned WALK = 0x618;
    void* player = client_386f1b50();
    if (player && arcana::has_condition(player, arcana::AS_KEEP_MOVE_ANGLE)) {
        const unsigned held = static_cast<unsigned>(method<unsigned long long(__fastcall*)(void*, void*, int)>(self, BUTTONS)(self, nullptr, 0)) & WALK;
        if (held != (field<unsigned>(self, LAST_BUTTONS) & WALK)) arcana::set_condition(player, arcana::AS_KEEP_MOVE_ANGLE, false);
        if (held) kept = &field<Point>(self, MOVE_ANGLES);  // The original copies them over themselves.
    }
    original_381ed920(self, nullptr, time);
    kept = nullptr;
}

// First step of the command after the angles are in it.
ORIGINAL(381ecc60, void, __fastcall, (void* self, void*, void* command, float time, void* player, void* state, int));
REPLACE(381ecc60, void, __fastcall, (void* self, void*, void* command, float time, void* player, void* state, int more)) {
    constexpr unsigned WAY = 0x6c, AIM = 0x78;
    if (arcana::has_condition(player, arcana::AS_KEEP_MOVE_ANGLE)) field<Point>(command, WAY) = field<Point>(command, AIM) = field<Point>(self, SCREEN_ANGLES);
    original_381ecc60(self, nullptr, command, time, player, state, more);
}
