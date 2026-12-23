// The second texture of an entity and the effects of its model turned on by the animation. Part of classes.cpp.
#pragma once

namespace spread {
static std::vector<std::string> set;
struct Variable { void** methods; std::string name; };
static void __fastcall number(Variable* v, void*, int value) { set.push_back(v->name + " " + std::to_string(value)); }
static std::string text(const std::string& name, std::initializer_list<float> values) {
    std::string all = name;
    for (float value : values) all += " " + std::to_string(int(value + (value < 0 ? -0.5f : 0.5f)));
    return all;
}
static void __fastcall two(Variable* v, void*, float a, float b) { set.push_back(text(v->name, {a, b})); }
static void __fastcall three(Variable* v, void*, float a, float b, float c) { set.push_back(text(v->name, {a, b, c})); }
static void* variable_methods[13];
static Variable* __fastcall variable(void*, void*, const char* name, int*) { return new Variable{variable_methods, name}; }
static int __fastcall attachment(void*, void*, const char* name) { return !std::strcmp(name, "hand_point") ? 2 : 0; }
static bool __fastcall place(void*, void*, int which, float* matrix) {
    if (which != 2) return false;
    matrix[3] = 10, matrix[7] = 20, matrix[11] = 30;
    return true;
}
static void* __fastcall no_model(void*, void*) { return nullptr; }
static std::vector<std::string> effects;
static void __fastcall effect(void*, void*, void*, bool on, bool at_once, int part, const float*) { effects.push_back(std::string(on ? "on" : "off") + (at_once ? " at once " : " ") + std::to_string(part)); }
}  // namespace spread

static int texture_transition(unsigned char* dll) {
    using namespace spread;
    int wrong = 0;
    auto check = [&](bool right, const char* what) {
        if (right) return;
        ++wrong, std::printf("texture: %s:", what);
        for (auto& line : set) std::printf(" [%s]", line.c_str());
        std::printf("\n");
    };
    static void *methods[8], *drawn_methods[40], *material_methods[50];
    static unsigned char monster[0x4000], globals[64];
    *reinterpret_cast<void**>(monster) = methods, *reinterpret_cast<void**>(monster + 4) = drawn_methods;
    drawn_methods[9] = reinterpret_cast<void*>(no_model), drawn_methods[35] = reinterpret_cast<void*>(spread::attachment), drawn_methods[36] = reinterpret_cast<void*>(spread::place);
    variable_methods[4] = reinterpret_cast<void*>(number), variable_methods[11] = reinterpret_cast<void*>(three), variable_methods[12] = reinterpret_cast<void*>(two);
    material_methods[49] = reinterpret_cast<void*>(variable);
    void** material = material_methods;
    *reinterpret_cast<void**>(dll + 0xc8f09c) = globals;
    struct List { void**** items; int room, grows, count; };
    auto* list = reinterpret_cast<List*>(monster + 0x7e4);
    auto event = [&](int id, const char* options) {
        reinterpret_cast<void(__fastcall*)(void*, void*, const void*, const void*, int, const char*)>(dll + 0x45580)(monster, nullptr, nullptr, nullptr, id, options);
    };
    auto draw = [&](float now) {
        *reinterpret_cast<float*>(globals + 0x0c) = now;
        reinterpret_cast<int(__fastcall*)(void*, void*, int)>(dll + 0x28e10)(monster, nullptr, 1);
        set.clear();
        if (list->count) reinterpret_cast<void(__fastcall*)(void*, void*, void*)>((**list->items)[1])(*list->items, nullptr, &material);
    };
    draw(1.0f), check(set.empty() && !list->count, "nothing to change");
    event(0x137, "0.1 300 200"), check(!list->count, "without a point");
    event(0x137, "0.1 300.0 200.0 hand_point"), draw(1.5f);
    check(list->count == 1 && set == std::vector<std::string>{"$transition_state 1", "$transition_param 150 120", "$transition_point 10 20 30"}, "grows");
    set.clear(), reinterpret_cast<void(__fastcall*)(void*, void*, void*)>((**list->items)[2])(*list->items, nullptr, &material);
    check(set == std::vector<std::string>{"$transition_state 0"}, "the material goes back");
    draw(9.0f), check(set.size() == 3 && set[1] == "$transition_param 200 200", "whole");
    event(0x137, "0.1 300.0 200.0 hand_point reverse"), draw(9.5f), check(list->count == 1 && set.size() == 3 && set[1] == "$transition_param 50 20", "back");
    check(reinterpret_cast<bool(__fastcall*)(void*, void*, void*)>((**list->items)[3])(*list->items, nullptr, &material), "every material");
    reinterpret_cast<void*(__fastcall*)(void*, void*, int)>((**list->items)[0])(*list->items, nullptr, 1), list->count = 0;

    // The armor of the Furymace: the server says how much it took in, the animation from where and how far it grows.
    auto absorbed = [&](const char* on, const char* taken) { arguments = {"cc_absorb_damage", "7", on, "10000", taken}, run(dll, "cc_absorb_damage"); };
    void* boss_before = boss;
    boss = monster;
    absorbed("1", "0"), event(0x137, "0.1 300.0 100.0 hand_point"), draw(10.0f), check(list->count == 1 && set.size() == 3 && set[1] == "$transition_param 0 -10", "nothing taken in");
    absorbed("1", "5000"), draw(10.1f), check(set.size() == 3 && set[1] == "$transition_param 30 20", "grows to the amount");
    draw(12.0f), check(set.size() == 3 && set[1] == "$transition_param 50 40", "half of the damage, half of the armor");
    absorbed("0", "5000"), draw(12.1f), check(set == std::vector<std::string>{"$transition_state 0"}, "ends");
    boss = boss_before;
    reinterpret_cast<void*(__fastcall*)(void*, void*, int)>((**list->items)[0])(*list->items, nullptr, 1), list->count = 0;

    auto* of_model = static_cast<unsigned char*>(std::calloc(1, 0x20c));
    std::strcpy(reinterpret_cast<char*>(of_model), "ice_aura_blue");
    *reinterpret_cast<unsigned char**>(monster + 0x898) = of_model, *reinterpret_cast<int*>(monster + 0x8a4) = 1;
    answer(0x3802f740, reinterpret_cast<void*>(effect));
    event(0x138, "ice_aura_blue 1"), event(0x138, "ice_aura_red 1"), event(0x138, "ice_aura_blue");
    *reinterpret_cast<int*>(of_model + 0x208) = 1, event(0x138, "ice_aura_blue 1"), event(0x138, "ice_aura_blue 0 1");
    check(effects == std::vector<std::string>{"on -1", "off at once -1"}, "effects of the model");
    return wrong;
}
