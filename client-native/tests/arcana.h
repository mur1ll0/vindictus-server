// The battle against npc_arcana in the patched client: the key of the minigame, the shooting, its camera and the keys of who can only
// kick. Part of classes.cpp, before habitant(): it plays on the cameras of the DLL, which that test replaces.
#pragma once
#include <map>

namespace shooting {
static std::map<unsigned, std::string> before;
static void stand(unsigned address, void* with) {
    before.emplace(address, std::string(reinterpret_cast<char*>(image + (address - 0x38000000)), 5));
    answer(address, with);
}
static std::string did;
static unsigned char memory[2][0x1b40], *monster;
static int made, born[2];
static void* __cdecl give_memory(int bytes) { return bytes == 0x1b40 && made < 2 ? memory[made++] : nullptr; }
static void* __fastcall construct(void* self, void*) { return self; }
static void __fastcall begin(void*, void*, int entity, int serial) { born[0] = entity, born[1] = serial; }
static std::vector<void*> entities;
static void* __fastcall first_entity(void*, void*) { return entities.empty() ? nullptr : entities[0]; }
static void* __fastcall next_entity(void*, void*, void* one) {
    for (size_t i = 0; i + 1 < entities.size(); ++i) if (entities[i] == one) return entities[i + 1];
    return nullptr;
}
static int __fastcall find(void*, void*, const char* name) { return std::strcmp(name, "center") ? -1 : 6; }
static bool __fastcall where(void*, void*, int which, float* place, float* angles) { return place[0] = float(which), place[1] = 7, place[2] = 8, angles[0] = angles[1] = angles[2] = 0, true; }
static int __fastcall play(void*, void*, const char* effect, void* entity, const float* place) {
    did += std::string(effect) + (entity == monster ? " boss " : " ? ") + std::to_string(int(place[0] + place[1] + place[2])) + ";";
    return 1;
}
static void* handler_methods[] = {reinterpret_cast<void*>(play)};
static void** effect_handler = handler_methods;
static void* __cdecl handler() { return &effect_handler; }
static void __fastcall set_option(void*, void*, int value) { did += "option " + std::to_string(value) + ";"; }
static void __fastcall client_command(void*, void*, const char* text) { did += std::string(text); }
static bool bullet_time;
static bool __fastcall has(void*, void*, int condition) { return bullet_time && condition == 0xe; }
static int __fastcall one(void*, void*) { return 1; }
static void __fastcall show_hints(void*, void*, bool on) { did += on ? "hints;" : "no hints;"; }
// The usual view asks the settings of the game, which are not there.
static void* __fastcall usual_view(float* view, void*) { return std::memset(view, 0, 36), view[6] = 60, view[7] = 200, view; }
static void* cameras;
static void* __cdecl camera_manager() { return cameras; }
static bool __fastcall no(void*, void*) { return false; }
static float stood[3];
static float* __fastcall stands_at(void*, void*) { return stood; }
static int cursor[2];
static void* __fastcall find_cursor(void*, void*, const char*) { return cursor; }
static void __fastcall where_is_cursor(void*, void*, int* x, int* y) { *x = cursor[0], *y = cursor[1]; }
static bool __fastcall action(void*, void*, int) { return true; }
static float* __fastcall steepest(void*, void*, float* out, float, float, float) { return out[0] = out[1] = out[2] = 0, out; }
static float __fastcall no_limit(void*, void*, float) { return 100; }
static void* pointing_methods[128];
static void** pointing = pointing_methods;
static void* __cdecl devices() { return &pointing; }
static void __cdecl ignore(int) {}
static unsigned long long held;
static unsigned long long __fastcall buttons_held(void*, void*, int) { return held; }
// The last function of ours that a command calls: what it does with arguments that no command gives can only be asked there.
static unsigned char* last_called(unsigned char* dll, const char* name) {
    unsigned char *at = nullptr, *found = nullptr;
    for (Command* c = *reinterpret_cast<Command**>(dll + 0xfcb4fc); c && !at; c = c->next)
        if (c->name && !std::strcmp(c->name, name)) at = static_cast<unsigned char*>(reinterpret_cast<void**>(c)[6]);
    for (int i = 0; at && i < 0x200 && !(at[i] == 0xc3 && (at[i + 1] == 0xcc || !at[i + 1])); ++i)
        if (at[i] == 0xe8 || at[i] == 0xe9)
            if (auto* to = at + i + 5 + *reinterpret_cast<int*>(at + i + 1); to > at - 0x8000 && to < at + 0x8000) found = to;
    return found;
}
}  // namespace shooting

static int arcana_battle(unsigned char* dll) {
    using namespace shooting;
    int wrong = 0, count = 0;
    auto check = [&](bool right, const char* what) { ++count; if (!right) ++wrong, std::printf("arcana: %s (%s)\n", what, did.c_str()), std::fflush(stdout); };
    auto run_with = [&](std::vector<std::string> words) { arguments = words, run(dll, words[0].c_str()); };
    auto done = [&](const char* what) { return did == what ? (did.clear(), true) : false; };
    auto near_to = [](float a, float b) { return a - b < 0.01f && b - a < 0.01f; };
    std::fflush(stdout);

    static unsigned char player[0x8000], owner[0x200], manager[0x200], screen[0x600];
    static void *player_methods[256], *state_methods[64], *state[1] = {state_methods};
    static unsigned char other[0x8000];
    static float time[64];
    void *player_before = rope_player, *globals_before = *reinterpret_cast<void**>(dll + 0xc8f09c);
    rope_player = player, *reinterpret_cast<void**>(dll + 0xc8f09c) = time;
    player_methods[9] = reinterpret_cast<void*>(stands_at), player_methods[133] = reinterpret_cast<void*>(no), state_methods[14] = reinterpret_cast<void*>(has);
    *reinterpret_cast<void***>(player) = player_methods, *reinterpret_cast<void**>(player + 0x437c) = owner;
    *reinterpret_cast<void**>(player + 0x187c) = state, *reinterpret_cast<void**>(player + 0x1958) = manager;
    stand(0x38063690, reinterpret_cast<void*>(local_player)), stand(0x386f1b50, reinterpret_cast<void*>(local_player));
    void** engine_methods = **reinterpret_cast<void****>(dll + 0xcd2f0c);
    void* command_before = engine_methods[7];
    void* tell_before = engine_methods[97];
    engine_methods[7] = reinterpret_cast<void*>(client_command), engine_methods[97] = reinterpret_cast<void*>(client_command);
    // The conditions of the Arcana are past the set of the 1.69: the functions of the client answer for them.
    auto on = [&](int condition) { return reinterpret_cast<bool(__fastcall*)(void*, void*, int)>(dll + 0x7de580)(owner, nullptr, condition); };
    auto turn = [&](int condition, bool up) { reinterpret_cast<void(__fastcall*)(void*, void*, int)>(dll + (up ? 0x7de550 : 0x7de5b0))(owner, nullptr, condition); };

    // Names of the conditions, both ways
    auto number_of = [&](const char* name) {
        const auto* names = dll + 0xfab1d8;
        for (int i = 0; i < *reinterpret_cast<const unsigned short*>(names + 0x12); ++i) {
            const auto* entry = *reinterpret_cast<unsigned char* const*>(names + 4) + i * 16 + 8;
            if (!_stricmp(*reinterpret_cast<const char* const*>(entry), name)) return *reinterpret_cast<const int*>(entry + 4);
        }
        return -1;
    };
    check(number_of("As_Cond_Only_Kick") == 0x83 && number_of("As_Cond_Do_Not_Adjust_Move_Angle_To_Cam") == 0x84, "names of the conditions");

    // The key of the minigame
    using Listener = void(__cdecl*)(unsigned, unsigned);
    auto*& listeners = *reinterpret_cast<Listener**>(dll + 0xe1c0e4);
    int &room = *reinterpret_cast<int*>(dll + 0xe1c0e8), &listening = *reinterpret_cast<int*>(dll + 0xe1c0f0), room_before = room;
    static Listener list[4];
    auto* listeners_before = listeners;
    listeners = list, room = 4, said.clear();
    run_with({"cc_arcana_minigame_start"}), check(listening == 1 && list[0], "hears the keys");
    for (unsigned buttons : {0u, 0x20u, 0x20u, 0u, 1u, 0x20u, 0u}) if (list[0]) list[0](buttons, 0);
    check(said == std::vector<std::string>{"arcana_target_input", "arcana_target_input"}, "each key let go hits the wall");
    run_with({"cc_arcana_minigame_end"}), check(listening == 0, "hears them no more");
    listeners = listeners_before, room = room_before;

    // The two network classes, and the weak point that breaks
    static void* drawn_methods[64];
    drawn_methods[35] = reinterpret_cast<void*>(find), drawn_methods[37] = reinterpret_cast<void*>(where);
    stand(0x380528b0, reinterpret_cast<void*>(give_memory)), stand(0x38740310, reinterpret_cast<void*>(construct));
    stand(unsigned(reinterpret_cast<unsigned char**>(dll + 0xbce624)[0x94 / 4] - dll) + 0x38000000, reinterpret_cast<void*>(begin));
    void* unlike[2] = {};
    for (const char* name : {"CNPC_Arcana", "CNPC_SoulAbsorb"}) {
        const Class* c = *reinterpret_cast<Class**>(dll + 0xcd3710);
        while (c && std::strcmp(c->name, name)) c = c->next;
        const bool boss = name[5] == 'A';
        check(c && !std::strcmp(c->table->name, boss ? "DT_NPC_ARCANA" : "DT_NPC_SoulAbsorb") && c->table->count == 1 && *reinterpret_cast<void**>(c->table->props + 0x28) == dll + 0xe88794, name);
        if (!c) continue;
        auto* self = reinterpret_cast<unsigned char*(__cdecl*)(int, int)>(c->create)(49, 7) - 8;
        check(self == memory[made - 1] && born[0] == 49 && born[1] == 7, "made as the engine asks");
        for (int slot : {13, 16}) check(!std::strcmp(method<const char*(__cdecl*)()>(self, slot)(), boss ? "C_NPC_Arcana" : "C_NPC_SoulAbsorb"), "its name");
        check(method<const Class*(__cdecl*)()>(self + 8, 2)() == c, "its class");
        *reinterpret_cast<void***>(self + 4) = drawn_methods;
        if (boss) monster = self;
        else unlike[0] = self;
    }
    static void* any[2];
    any[0] = dll + 0xbce624, unlike[1] = any;
    stand(0x380a5020, reinterpret_cast<void*>(first_entity)), stand(0x380a5050, reinterpret_cast<void*>(next_entity)), stand(0x3866dba0, reinterpret_cast<void*>(handler));
    entities = {unlike[1], unlike[0], monster}, did.clear();
    run_with({"cc_arcana_infighter_attack_effect"}), check(done("effects/monster/arcana/arcana_weak_debuff.efx boss 21;"), "effect of the weak point");
    entities.pop_back(), run_with({"cc_arcana_infighter_attack_effect"}), check(done(""), "neither the wall nor another boss");

    // The option to attack where the camera looks is put away meanwhile.
    stand(0x3891d510, reinterpret_cast<void*>(set_option));
    int& option = *reinterpret_cast<int*>(*reinterpret_cast<unsigned char**>(dll + 0xe1c4c0) + 0x2c);
    const int option_before = option;
    option = 1, run_with({"cc_shooting_mode", "1"}), check(done("option 0;") && on(0x83), "shooting");
    option = 0, run_with({"cc_shooting_mode", "1"}), check(done("") && on(0x83), "once");
    run_with({"cc_shooting_mode"}), check(on(0x83), "a command with no word");
    run_with({"cc_shooting_mode", "0"}), check(done("option 1;") && !on(0x83), "as the player had it");
    run_with({"cc_shooting_mode", "0"}), check(done(""), "and no more");
    option = option_before;

    // The camera, on the ones of the DLL: the usual one below, ours over it.
    std::memset(manager + 0x74, 0xff, 6);  // List of the cameras that wait to leave: empty
    cameras = manager, stand(0x38557220, reinterpret_cast<void*>(shooting::camera_manager));
    stand(0x3855ad40, reinterpret_cast<void*>(usual_view));
    stand(0x38604440, reinterpret_cast<void*>(nothing_1));  // The sight on the screen, which is not there
    static void* levels[5];
    *reinterpret_cast<void***>(manager + 0x84) = levels, *reinterpret_cast<void**>(manager + 0x1c) = screen, *reinterpret_cast<void**>(manager + 0x20) = reinterpret_cast<void*(__cdecl*)(unsigned)>(dll + 0xfa0c0)(0x5c);
    auto way = [&] { return *reinterpret_cast<unsigned char**>(manager + 0x20); };
    reinterpret_cast<void*(__fastcall*)(void*, void*)>(dll + 0x551d40)(way(), nullptr);
    void* usual = nullptr;
    reinterpret_cast<void**(__cdecl*)(void**, int)>(dll + 0x54df20)(&usual, 0);
    check(usual && method<int(__fastcall*)(void*, void*)>(usual, 6)(usual, nullptr) == 0, "the other kinds as they were");
    reinterpret_cast<float*>(screen + 0x540)[7] = 150;  // Distance of the view on the screen
    levels[1] = usual, time[3] = 10, said.clear();
    const float from[9] = {10, 20, 30, 55, 90, 40, 60, 200, 0};
    std::memcpy(static_cast<unsigned char*>(usual) + 0x128, from, 36);  // The camera of the player leans to a side
    auto used = [&] {
        void* camera = nullptr;
        reinterpret_cast<void**(__fastcall*)(void*, void*, void**)>(dll + 0x5546a0)(manager, nullptr, &camera);
        if (camera) method<void(__fastcall*)(void*, void*)>(camera, 21)(camera, nullptr);
        return camera;
    };
    bullet_time = true, run_with({"move_point_fix_view_cam_on", "1", "0", "-780", "780", "55", "90", "-0"}), check(used() == usual && done(""), "not in that state");
    bullet_time = false, said.clear(), run_with({"move_point_fix_view_cam_on", "1", "0", "-780"}), check(used() == usual && said.empty(), "eight words");
    run_with({"move_point_fix_view_cam_on", "1", "0", "-780", "780", "55", "90", "-0"});
    void* ours = used();
    check(done("cc_shooting_mode 1;") && said == std::vector<std::string>{"item_skill_useable 0;", "arcana_reconnet_shooting_mode 1;"}, "what it tells");
    check(ours && ours == levels[3] && method<int(__fastcall*)(void*, void*)>(ours, 6)(ours, nullptr) == 0xd && way()[4] && on(0x84), "the camera of kind 13, over the other");
    if (ours && ours != usual) {
        auto place_it = [&] { return method<const float*(__fastcall*)(void*, void*, void*, void*)>(ours, 4)(ours, nullptr, nullptr, player); };
        const auto* view = place_it();
        auto stands = [&](float x, float y, float z) {
            float forward[3];
            reinterpret_cast<void(__cdecl*)(const float*, float*)>(dll + 0x973950)(view + 3, forward);
            return near_to(view[0] + forward[0] * view[7], x) && near_to(view[1] + forward[1] * view[7], y) && near_to(view[2] + forward[2] * view[7], z);
        };
        check(near_to(view[3], 55) && near_to(view[4], 90) && view[6] == 75 && view[7] == 150, "where it looks, from as far as before");
        check(!stands(0, -780, 780), "the first time it is placed by the angles from before"), place_it(), check(stands(0, -780, 780), "and then where it stands");

        // The way there: the look, the lean and the opening go as a sine from one camera to the other, and the point they turn around too.
        float seen[9], goal[9];
        std::memcpy(goal, view, 36);
        auto at = [&](float when) { time[3] = when, std::memcpy(seen, goal, 36), method<void(__fastcall*)(void*, void*, float*)>(way(), 3)(way(), nullptr, seen); };
        auto part = [&](float done) {
            bool right = near_to(seen[3], 55) && near_to(seen[4], 90) && near_to(seen[5], 40 * (1 - done)) && near_to(seen[6], 60 + 15 * done) && seen[7] == 200;
            for (int i = 0; i < 3; ++i) right &= near_to(seen[i], from[i] + (goal[i] - from[i]) * done);
            return right;
        };
        at(10), check(part(0) && way()[4], "the way begins where the other camera was");
        at(10.5f), check(part(0.70710678f) && way()[4], "half the time");
        at(10.25f), check(part(0.38268343f), "a quarter of it");
        at(11), check(part(1) && way()[4], "all of it");
        at(11.01f), check(!std::memcmp(seen, goal, 36) && !way()[4], "and the view is the one of the camera"), time[3] = 10;

        // Neither the mouse nor the stick turns it, and what the stick moved waits.
        auto* last = reinterpret_cast<int*>(dll + 0xca852c);  // y, x
        auto* stick = reinterpret_cast<int*>(player + 0x3ce8);
        pointing_methods[10] = reinterpret_cast<void*>(action), pointing_methods[101] = reinterpret_cast<void*>(yes);
        stand(0x380db400, reinterpret_cast<void*>(find_cursor)), stand(0x38660dd0, reinterpret_cast<void*>(where_is_cursor));
        stand(0x389a0070, reinterpret_cast<void*>(devices)), stand(0x389a0090, reinterpret_cast<void*>(devices));
        stand(0x3878aa00, reinterpret_cast<void*>(steepest)), stand(0x3878ab00, reinterpret_cast<void*>(no_limit));
        stand(0x3872d390, reinterpret_cast<void*>(ignore)), stand(0x3872eca0, reinterpret_cast<void*>(ignore));
        auto turn = [&] { last[0] = 300, last[1] = 500, cursor[0] = 400, cursor[1] = 300, stick[0] = 50, stick[1] = 0, reinterpret_cast<void(__fastcall*)(void*, void*)>(dll + 0x555e50)(manager, nullptr); };
        turn(), check(!std::memcmp(view, goal, 36) && last[0] == 300 && last[1] == 400 && stick[0] == 50, "the mouse and the stick do not turn it");
        levels[3] = nullptr, turn();
        check(!std::memcmp(static_cast<unsigned char*>(usual) + 0x128, from, 36) || reinterpret_cast<float*>(static_cast<unsigned char*>(usual) + 0x128)[4] == 90, "nor any other camera");
        levels[3] = ours, std::memcpy(static_cast<unsigned char*>(usual) + 0x128, from, 36);

        // With the player, which the function has and no command asks for
        auto* fields = static_cast<unsigned char*>(ours);
        auto* place_kept = reinterpret_cast<float*>(fields + 0x180);
        check(place_kept[1] == -780 && place_kept[2] == 780 && !fields[0x198], "it does not follow by itself");
        stood[0] = 100, stood[1] = 200, stood[2] = 300, fields[0x198] = 1, place_it(), check(place_kept[0] == 0 && place_kept[1] == -780, "follows from where the player is");
        stood[0] = 130, stood[2] = 290, place_it(), check(stands(30, -780, 770), "goes along with him");
        fields[0x198] = 0, stood[0] = 500, place_it(), check(stands(30, -780, 770), "or not");
        place_kept[0] = 0, place_kept[2] = 780, place_it();
    }

    // The keys: who goes on holding the same ones goes on walking the same way.
    static unsigned char input[0x200];
    static void* input_methods[80];
    *reinterpret_cast<void***>(input) = input_methods, input_methods[26] = reinterpret_cast<void*>(one), input_methods[2] = reinterpret_cast<void*>(buttons_held);
    auto* looking = reinterpret_cast<float*(__cdecl*)()>(dll + 0x6ace30)();
    auto* walking = reinterpret_cast<float*>(input + 0xcc);
    auto step = [&] { reinterpret_cast<void(__fastcall*)(void*, void*, float)>(dll + 0x1ed920)(input, nullptr, 0.1f); };
    *reinterpret_cast<void**>(player + 0x187c) = nullptr;  // Only the first part
    const float looking_before = looking[1];
    walking[1] = 30, looking[1] = 90, held = 0x208, *reinterpret_cast<int*>(input + 0x110) = 0x208;
    step(), check(walking[1] == 30 && on(0x84), "the same way");
    static unsigned char command[0x200];
    auto* aimed = reinterpret_cast<float*>(command + 0x6c);
    auto* screen_angles = reinterpret_cast<float*>(input + 0xd8);
    auto order = [&] { reinterpret_cast<void(__fastcall*)(void*, void*, void*, float, void*, void*, int)>(dll + 0x1ecc60)(input, nullptr, command, 0.1f, player, state, 0); };
    screen_angles[1] = 12, aimed[1] = aimed[4] = 77, order(), check(aimed[1] == 12 && aimed[4] == 12, "and the command too");
    held = 0x400, step(), check(walking[1] == 30 && !on(0x84), "until other keys");
    step(), check(walking[1] == 90, "and then the way of the camera");
    aimed[1] = 77, order(), check(aimed[1] == 77, "the command as usual"), looking[1] = looking_before;
    *reinterpret_cast<void**>(player + 0x187c) = state;

    // Way back
    turn(0x84, true), said.clear();
    run_with({"move_point_fix_view_cam_off", "1"});
    check(done("cc_shooting_mode 0;") && said == std::vector<std::string>{"item_skill_useable 1;"}, "what it tells at the end");
    check(on(0x84) && *reinterpret_cast<void**>(way() + 0x58), "still on its way");
    float back[9];
    auto returns = [&](float when) { time[3] = when, std::memcpy(back, from, 36), method<void(__fastcall*)(void*, void*, float*)>(way(), 3)(way(), nullptr, back); };
    returns(10.5f), check(near_to(back[5], 40 * 0.70710678f) && near_to(back[6], 75 - 15 * 0.70710678f) && back[7] == 200 && on(0x84), "half the way back");
    returns(11.01f), check(!std::memcmp(back, from, 36) && !on(0x84) && !way()[4], "back: the player walks as usual"), time[3] = 10;
    said.clear(), levels[3] = nullptr, run_with({"move_point_fix_view_cam_off", "1"}), check(done("cc_shooting_mode 0;") && !way()[4], "with no camera of ours only the keys come back");

    // What the two functions have for whoever asks: a camera that goes with the player, and one that leaves the other looking its way.
    {
        const float there[3] = {0, 0, 700}, looks[3] = {40, 60, 0};
        auto* to = last_called(dll, "move_point_fix_view_cam_on");
        auto* leave = last_called(dll, "move_point_fix_view_cam_off");
        check(to && leave && to != leave, "the functions of the camera");
        if (!to || !leave) return wrong;
        std::memcpy(static_cast<unsigned char*>(usual) + 0x128, from, 36);
        reinterpret_cast<void(__cdecl*)(void*, float, const float*, const float*, bool)>(to)(player, 1, there, looks, true);
        void* following = used();
        check(following != usual && method<int(__fastcall*)(void*, void*)>(following, 6)(following, nullptr) == 0xd && static_cast<unsigned char*>(following)[0x198], "a camera that follows");
        stood[0] = stood[1] = stood[2] = 1, method<const float*(__fastcall*)(void*, void*, void*, void*)>(following, 4)(following, nullptr, nullptr, player);
        stood[2] = 21, method<const float*(__fastcall*)(void*, void*, void*, void*)>(following, 4)(following, nullptr, nullptr, player);
        check(near_to(reinterpret_cast<float*>(static_cast<unsigned char*>(following) + 0x180)[2], 720), "from where it was put");
        reinterpret_cast<void(__cdecl*)(void*, float, bool, int)>(leave)(player, 1, true, 0xd);
        levels[3] = nullptr;
        method<void(__fastcall*)(void*, void*)>(way(), 2)(way(), nullptr);
        auto* on_screen = used();
        const auto* angle = reinterpret_cast<float*>(static_cast<unsigned char*>(on_screen) + 0x128);
        check((on_screen == usual || on_screen == following) && near_to(angle[3], 40) && near_to(angle[4], 60), "the camera in use is left looking the same way");
        did.clear(), said.clear(), std::memcpy(static_cast<unsigned char*>(usual) + 0x128, from, 36);
    }

    // From now on the way is the usual one of the DLL again, and the mouse turns the camera.
    float goal[9] = {10, 20, 30, 55, 90, 0, 75, 100, 0}, seen[9];
    method<void(__fastcall*)(void*, void*, const float*, float, const float*, void*)>(way(), 1)(way(), nullptr, from, 1.0f, nullptr, nullptr);
    time[3] = 10.5f, std::memcpy(seen, goal, 36), method<void(__fastcall*)(void*, void*, float*)>(way(), 3)(way(), nullptr, seen);
    check(seen[7] < 199 && seen[7] > 101, "the usual way changes the distance"), method<void(__fastcall*)(void*, void*)>(way(), 2)(way(), nullptr), time[3] = 10;
    {
        auto* last = reinterpret_cast<int*>(dll + 0xca852c);
        auto* stick = reinterpret_cast<int*>(player + 0x3ce8);
        const auto* angle = reinterpret_cast<float*>(static_cast<unsigned char*>(usual) + 0x128);
        last[0] = 300, last[1] = 500, cursor[0] = 400, cursor[1] = 300, stick[0] = stick[1] = 0, reinterpret_cast<void(__fastcall*)(void*, void*)>(dll + 0x555e50)(manager, nullptr);
        check(angle[4] > 91 && last[1] == 400, "the mouse turns the usual camera");
        const float turned = angle[4];
        cursor[0] = last[1], stick[0] = 50, reinterpret_cast<void(__fastcall*)(void*, void*)>(dll + 0x555e50)(manager, nullptr);
        check(angle[4] < turned && stick[0] == 0, "and so does the stick");
    }

    // Only kicks: the server says so in a field of the player, and each key is refused as it goes down.
    struct Key { int down[2], state; };
    auto key = [&](unsigned address) { return reinterpret_cast<Key*>(dll + address - 0x38000000); };
    Key *attack = key(0x38d449c0), *smash = key(0x38d4487c), *kick = key(0x38d44864), *ahead = key(0x38d44a5c);
    const auto* fields = reinterpret_cast<const Table*>(dll + 0xe7ec5c);
    void(__cdecl * receive)(const void*, void*, void*) = nullptr;
    int position = -1, sheet = -1;
    for (int i = 0; i < fields->count; ++i) {
        const auto* prop = fields->props + i * 0x3c;
        if (!std::strcmp(*reinterpret_cast<const char* const*>(prop), "m_polymorphSheet")) sheet = i;
        if (!std::strcmp(*reinterpret_cast<const char* const*>(prop), "m_isOnlyKickMovement")) position = i, receive = *reinterpret_cast<decltype(receive) const*>(prop + 0x20);
    }
    check(receive && position == sheet + 1 && position == fields->count - 1, "network field, right after the sheet");
    auto arrives = [&](int value) {
        struct { const void* prop; int value; int more[4]; } data = {nullptr, value, {}};
        if (receive) receive(&data, player, nullptr);
    };
    const std::map<std::string, unsigned> refused = {
        {"+smash", 0x38d4487c}, {"+grenade1", 0x38d4487c}, {"+aim_holding", 0x38d44870}, {"+grenade2", 0x38d44870}, {"+break", 0x38d4490c}, {"+klook", 0x38d44a14}, {"+jlook", 0x38d44a80},
        {"+switch", 0x38d44a08}, {"+lockon", 0x38d449fc}, {"+lookup", 0x38d449f0}, {"+lookdown", 0x38d449e4}, {"+info", 0x38d44a98}, {"+speed", 0x38d44a98}, {"+strafe", 0x38d44a74},
        {"+attack2", 0x38d449b4}, {"+use", 0x38d449d8}, {"+jump", 0x38d449cc}, {"+quickslot1", 0x38d44990}, {"+quickslot2", 0x38d44984}, {"+quickslot3", 0x38d44978}, {"+quickslot4", 0x38d4496c},
        {"+quickslot5", 0x38d44960}, {"+quickslot6", 0x38d44954}, {"+quickslot7", 0x38d44948}, {"+quickslot8", 0x38d4493c}, {"+quickslot9", 0x38d44930}, {"+quickslot10", 0x38d44924},
        {"+bounce", 0x38d44918}, {"+quickslot_toggle", 0x38d44900}, {"+graph", 0x38d44a2c}, {"+spskill1", 0x38d448f4}, {"+spskill2", 0x38d448e8}, {"+spskill3", 0x38d448dc}, {"+spskill4", 0x38d448d0},
        {"+spskill5", 0x38d448d0}, {"+spskill6", 0x38d448d0}, {"+game_pad_item_slot_activate", 0x38d44858}, {"+padquickslotkick1", 0x38d4484c}, {"+padquickslotkick2", 0x38d44840},
        {"+padquickslotkick3", 0x38d44834}, {"+padquickslotkick4", 0x38d44828}, {"+padquickslotkick5", 0x38d4481c}, {"+autorun", 0x38d44810}, {"+function", 0x38d44804}, {"+casting1", 0x38d447f8},
        {"+casting2", 0x38d447ec}, {"+casting3", 0x38d447e0}, {"+camout", 0x38d439a8}};
    const std::map<std::string, unsigned> kept = {{"+forward", 0x38d44a5c}, {"+back", 0x38d44a50}, {"+moveleft", 0x38d44a44}, {"+moveright", 0x38d44a38}, {"+walk", 0x38d44a8c}, {"+sprint", 0x38d44a8c}, {"+kick", 0x38d44864}};
    auto press = [&](const std::string& name, unsigned button) {
        *key(button) = {}, did.clear(), run_with({name, "33"});
        return key(button)->state == 3 && key(button)->down[0] == 33;
    };
    for (const bool only : {false, true, false}) {
        arrives(only);
        for (const auto& [name, button] : refused) {
            check(press(name, button) != only, (name + (only ? " is refused" : " goes down")).c_str());
            if (name == "+info" || name == "+function") check(!did.empty(), "the rest of the command goes on"), did.clear();
            *key(button) = {};
        }
        for (const auto& [name, button] : kept) check(press(name, button), (name + " goes down").c_str()), *key(button) = {};
        *attack = *kick = {}, press("+attack", 0x38d449c0);
        check((only ? kick : attack)->state == 3 && !(only ? attack : kick)->state, only ? "attack kicks" : "attack attacks");
        run_with({"-attack", "33"}), check(!((only ? kick : attack)->state & 1) && !(only ? kick : attack)->down[0], "until it is let go"), *attack = *kick = {};
    }
    for (const auto& [address, button] : std::map<unsigned, unsigned>{{0x380efcd0, 0x38d44a68}, {0x380f00d0, 0x38d449a8}, {0x380f01d0, 0x38d4499c}, {0x380f2100, 0x38d448c4}, {0x380f2200, 0x38d448b8}, {0x380f2300, 0x38d448ac}, {0x380f2400, 0x38d448a0}, {0x380f2500, 0x38d44894}, {0x380f2600, 0x38d44888}})
        for (const bool only : {true, false}) {
            arrives(only), arguments = {"+", "33"}, *key(button) = {}, reinterpret_cast<void(__cdecl*)()>(dll + address - 0x38000000)();
            check((key(button)->state == 3) != only, "a key whose command has another name"), *key(button) = {};
        }

    // An attack that was going on ends with any key that is let go.
    arrives(0), press("+attack", 0x38d449c0), press("+forward", 0x38d44a5c), run_with({"-forward", "33"}), check(attack->state == 3, "not when he is free");
    arrives(1), press("+forward", 0x38d44a5c), run_with({"-forward", "33"}), check(attack->state == 4 && !attack->down[0] && ahead->state == 6, "the attack ends");
    // The two commands the server sends as it changes
    auto hold = [&] { for (Key* one : {attack, smash, kick, ahead}) *one = {{33, 0}, 1}; };
    hold(), run_with({"cl_attack_keyclear"}), check(attack->state == 4 && !attack->down[0] && smash->state == 4 && kick->state == 4 && ahead->state == 1, "attack keys let go");
    hold(), run_with({"cl_movementkeyclear"}), check(ahead->state == 4 && !ahead->down[0] && attack->state == 4 && smash->state == 1 && kick->state == 1, "keys that walk let go, and the attack");
    arrives(0), hold(), run_with({"cl_movementkeyclear"}), check(ahead->state == 4 && attack->state == 1, "free");
    dll[0xd44ab4] = 1, hold(), run_with({"cl_attack_keyclear"}), run_with({"cl_movementkeyclear"}), check(smash->state == 1 && ahead->state == 1, "not while the keys are off"), dll[0xd44ab4] = 0;
    for (Key* one : {attack, smash, kick, ahead}) *one = {};
    // It belongs to the object of the player: after a new map or a new connection there is another, with what the server sends.
    arrives(1), rope_player = other, check(press("+smash", 0x38d4487c), "another player object is free"), rope_player = player, *smash = {};
    check(!press("+smash", 0x38d4487c), "and this one is not"), arrives(0), *smash = {};
    did.clear();

    // The camera that looks at the player from a fixed side (the battles of the episode 9), with fewer keys meanwhile.
    levels[3] = nullptr, said.clear(), time[3] = 20, stood[0] = 1000, stood[1] = 2000, stood[2] = 300;
    turn(0x83, false), turn(0x84, false);
    static void* hint_methods[128];
    static void* hints[0x100] = {hint_methods};
    hint_methods[31] = reinterpret_cast<void*>(show_hints);
    auto refresh_hints = [&] { did.clear(), reinterpret_cast<void(__fastcall*)(void*, void*)>(dll + 0x6176e0)(hints, nullptr); };
    run_with({"angle_fix_move_cam_start", "1", "0", "270", "0", "350"}), check(said.empty() && done(""), "six numbers");
    run_with({"angle_fix_move_cam_start", "1", "15", "90", "0", "400", "80"});
    void* beside = used();
    check(done("cc_shooting_mode 1;") && said == std::vector<std::string>{"item_skill_useable 0;"} && on(0x84), "what the camera at a side tells");
    check(beside == levels[3] && beside != usual && method<int(__fastcall*)(void*, void*)>(beside, 6)(beside, nullptr) == 0xe && method<bool(__fastcall*)(void*, void*)>(beside, 8)(beside, nullptr) && way()[4], "the camera of kind 14");
    if (beside && beside != usual) {
        auto looks_from = [&](float x, float y, float z) {
            const float* view = nullptr;
            for (int i = 0; i < 2; ++i) view = method<const float*(__fastcall*)(void*, void*, void*, void*)>(beside, 4)(beside, nullptr, nullptr, player);  // By the angles from before
            float ahead[3];
            reinterpret_cast<void(__cdecl*)(const float*, float*)>(dll + 0x973950)(view + 3, ahead);
            bool right = near_to(view[3], 15) && near_to(view[4], 90) && view[6] == reinterpret_cast<float*>(screen + 0x540)[6];
            const float from[3] = {x, y, z};
            for (int i = 0; i < 3; ++i) right &= view[i] + ahead[i] * view[7] - from[i] < 0.1f && from[i] - view[i] - ahead[i] * view[7] < 0.1f;
            return right;
        };
        check(looks_from(1000, 2000 - 400 * 0.9659258f, 380 + 400 * 0.2588190f), "400 behind the way it looks, 80 above");
        stood[0] = 1050, check(looks_from(1050, 2000 - 400 * 0.9659258f, 380 + 400 * 0.2588190f), "goes along with the player");
        auto* last = reinterpret_cast<int*>(dll + 0xca852c);
        float view[9];
        std::memcpy(view, static_cast<unsigned char*>(beside) + 0x128, 36);
        last[0] = 300, last[1] = 500, cursor[0] = 400, cursor[1] = 300, reinterpret_cast<void(__fastcall*)(void*, void*)>(dll + 0x555e50)(manager, nullptr);
        check(!std::memcmp(view, static_cast<unsigned char*>(beside) + 0x128, 36) && last[1] == 400, "the mouse does not turn it");
    }
    refresh_hints(), check(done("no hints;"), "no hints of the actions around");
    for (const auto& [name, button] : refused) {
        const bool stays = name == "+attack2" || name == "+use";
        check(press(name, button) == stays, (name + " beside the camera").c_str()), *key(button) = {};
    }
    for (const auto& [name, button] : kept) check(press(name, button), (name + " beside the camera").c_str()), *key(button) = {};
    check(!press("+attack", 0x38d449c0) && !kick->state, "neither attack nor kick with the attack key"), *attack = *kick = {};
    arrives(1), check(!press("+attack", 0x38d449c0) && kick->state == 3, "it kicks if he can only kick"), *attack = *kick = {};
    check(!press("+use", 0x38d449d8), "who can only kick has not the use either"), arrives(0), *key(0x38d449d8) = {};
    did.clear(), said.clear(), run_with({"move_point_fix_view_cam_off", "1"}), check(used() == beside, "the end of the other camera does not take this one"), did.clear(), said.clear();
    run_with({"angle_fix_move_cam_end", "1"});
    check(done("cc_shooting_mode 0;") && said == std::vector<std::string>{"item_skill_useable 1;"} && used() != beside, "the camera goes back");
    check(press("+smash", 0x38d4487c), "and the keys too"), *smash = {};
    method<void(__fastcall*)(void*, void*)>(way(), 2)(way(), nullptr), check(!on(0x84), "he walks as usual"), time[3] = 10, did.clear();

    engine_methods[7] = command_before, engine_methods[97] = tell_before, rope_player = player_before, *reinterpret_cast<void**>(dll + 0xc8f09c) = globals_before;
    for (const auto& [address, bytes] : before) std::memcpy(image + (address - 0x38000000), bytes.data(), 5);
    std::printf("arcana: %d checks, %d wrong\n", count, wrong);
    return wrong;
}
