// Heroes_PBS and Heroes_PBS_Texture_Transition: the metallic/smoothness materials of the NA client, which the 1.69
// does not have. From the NA stdshader_dx9.dll: 180035650, 180035510, 180034f60, 180034ba0, 180035100 (Heroes_PBS) and
// 180048a20, 180048b60, 180048590, 180048000, 180048790 (transition). They draw with the compiled programs of the NA,
// shaders/fxc/heroes_pbs_vs30, heroes_pbs_ps30 and pbs_tex_transition_ps30.vcs, whose file format, constant registers
// and light combinations are those of the 1.69.
#include "stdshader169.h"

using namespace shader;

namespace {

enum Kind : int { Tex, Int, Color, Vec2, Vec3, Vec4, Float = 7, Bool };
struct Parameter {
    const char* name;
    Kind kind;
    const char* initial;
    const char* help;
};

// The variables, in the order of the NA, start after the 11 of every shader.
#define SURFACE \
    {"$BUMPMAP", Tex, "", "bump map"}, {"$BUMPFRAME", Int, "0", "frame number for $bumpmap"}, \
    {"$ENVMAP", Tex, "", "envmap"}, {"$ENVMAPFRAME", Int, "0", "envmap frame number"}, \
    {"$ENVMAPTINT", Color, "[1 1 1]", "envmap tint"}, {"$ENVMAPTINT_MULTIPLIER", Float, "1.0", "For param modifier"}, \
    {"$ENVMAPBIAS", Float, "0", "envmap bias(mipmap)"}, {"$MINLIGHT", Float, "0", "minlight"}, \
    {"$COLOR_BIND_TYPE", Int, "0", ""}, {"$COLOR0", Vec4, "[1 1 1 1]", ""}, \
    {"$COLOR1", Vec4, "[1 1 1 1]", ""}, {"$COLOR2", Vec4, "[1 1 1 1]", ""}, \
    {"$RIMLIGHT_ENABLE", Bool, "0", "enables RimLight"}, {"$RIMLIGHT_EXP", Float, "8.0", "Parameters for RimLight exponenting"}, \
    {"$RIMLIGHT_BOOST", Float, "4.0", "Parameters for RimLight mutiplying"}, {"$COMPOSITE_MAP", Tex, "", "composite map"}, \
    {"$COMPOSITE_FACTOR", Float, "1.0", "Parameters for composite factor"}
enum Common : int { Base = 6, BaseFrame, BaseTransform, BumpMap = 11, BumpFrame, EnvMap, EnvMapFrame, EnvMapTint, EnvMapScale, EnvMapBias,
                    MinLight, BindType, Color0, Color1, Color2, RimLight, RimLightExp, RimLightBoost, CompositeMap, CompositeFactor, Own };

namespace pbs {
const Parameter parameters[] = {SURFACE, {"$METALLIC", Float, "0", "metallic"}, {"$SMOOTHNESS", Float, "0", "smoothness"},
                                {"$DIELECTRIC", Float, "0", "dielectric"}, {"$PBRMAP", Tex, "", "pbr map"}, {"$PBRMAPFRAME", Int, "0", ""}};
enum : int { Metallic = Own, Smoothness, Dielectric, Map, MapFrame };
}  // namespace pbs

namespace transition {
const Parameter parameters[] = {SURFACE, {"$TRANSITION_MAP", Tex, "", "transition texture"}, {"$TRANSITION_STATE", Int, "0", "transition state"},
                                {"$TRANSITION_PARAM", Vec2, "[0 0]", "transition min max radius"}, {"$TRANSITION_POINT", Vec3, "[0 0 0]", "transition start point"},
                                {"$TRANSITION_MODE", Int, "0", "transition mode"}, {"$BLEND_RATIO", Float, "0", "Parameter for texture blend"},
                                {"$METALLIC", Float, "0", "metallic"}, {"$SMOOTHNESS", Float, "0", "smoothness"}, {"$DIELECTRIC", Float, "0", "dielectric"},
                                {"$TRANSITION_METALLIC", Float, "0", "transition metallic"}, {"$TRANSITION_SMOOTHNESS", Float, "0", "transition smoothness"},
                                {"$TRANSITION_DIELECTRIC", Float, "0", "transition dielectric"}, {"$TRANSITIONPBRMAP", Tex, "", "transition pbr map"},
                                {"$TRANSITIONPBRMAPFRAME", Int, "0", ""}};
enum : int { Texture2 = Own, State, Radius, Point, Mode, Ratio, Metallic, Smoothness, Dielectric, Metallic2, Smoothness2, Dielectric2, Map, MapFrame };
}  // namespace transition

// What a material turns on, read at each pass.
struct Features {
    bool base, bump, cube, composite, map, second, test, rim;
    int mode, blend;
};

bool loaded(Variable** values, int index) { return values[index]->type() == Texture; }

void change_flags(Variable* value, unsigned off, unsigned on) { value->set((value->integer() & ~off) | on); }

// OnInitShaderParams.
void prepare(void* self, Variable** values, bool blends) {
    change_flags(values[0], 0, 0x800);  // Model.
    change_flags(values[2], 0, 2);
    change_flags(values[0], 0x40, 0);
    change_flags(values[0], 0x100000, 0);
    if (!values[BumpFrame]->defined()) values[BumpFrame]->set(0);
    if (values[0]->integer() & 0x10000) change_flags(values[0], 0, 2);
    const bool tangents = blends ? !config->no_bump() && values[BumpMap]->defined() : values[BumpMap]->defined() || values[EnvMap]->defined();
    if (tangents) change_flags(values[2], 0, 0x40);
    else change_flags(values[0], 0x400000, 0);
    stdshader_10040820(self, values);
}

// OnInitShaderInstance: the textures.
void load(void* self, Variable** values, bool blends) {
    change_flags(values[0], 0x40, 0);
    change_flags(values[0], 0x100000, 0);
    if (values[Base]->defined()) stdshader_100617d0(self, nullptr, Base);
    const auto bump = [&] {
        if ((blends && config->no_bump()) || !values[BumpMap]->defined()) return;
        stdshader_10061810(self, nullptr, BumpMap);
        change_flags(values[2], 0, 0x10);
    };
    if (values[EnvMap]->defined()) {
        if (values[0]->integer() & 0x20000) stdshader_100617d0(self, nullptr, EnvMap);  // Sphere map.
        else stdshader_10061850(self, nullptr, EnvMap);
        if (!hardware->cube_maps()) change_flags(values[0], 0, 0x20000);
    }
    bump();
    if (blends && values[transition::Texture2]->defined()) stdshader_100617d0(self, nullptr, transition::Texture2);
    const int map = blends ? transition::Map : pbs::Map;
    if (values[map]->defined()) stdshader_100617d0(self, nullptr, map);
}

Features read(void* self, Variable** values, bool blends) {
    Features on{};
    on.base = loaded(values, Base);
    on.bump = loaded(values, BumpMap);
    on.cube = loaded(values, EnvMap);
    on.composite = loaded(values, CompositeMap);
    if (blends) {
        on.second = values[transition::State]->integer() != 0;
        on.mode = values[transition::Mode]->integer();
    }
    on.bump = hardware->bump() && on.bump && !(blends && config->no_bump());
    on.test = values[0]->integer() >> 8 & 1;
    on.rim = values[RimLight]->integer() != 0;
    on.map = loaded(values, blends ? transition::Map : pbs::Map);
    if (!on.bump) on.cube = on.rim = false;
    on.blend = stdshader_10005320(self, nullptr, Base, true);
    return on;
}

// The state of the material: samplers, vertices and the static combination of the programs.
void record(void* self, Shadow* shadow, Variable** values, const Features& on, bool blends) {
    const int half_lambert = static_cast<unsigned>(values[0]->integer()) >> 27 & 1;
    if (on.base) stdshader_10061ec0(self, nullptr, Base, true);
    if (on.cube) {
        shadow->texture(1, true);
        if (hardware->hdr() == 0) shadow->srgb_read(1, true);
    }
    if (on.base) {
        shadow->texture(0, true);
        shadow->srgb_read(0, false);
    }
    if (on.map) shadow->texture(5, true);
    if (on.bump) shadow->texture(2, true);
    if (on.bump || on.rim) shadow->texture(3, true);
    shadow->texture(4, true);
    shadow->srgb_read(4, false);
    shadow->texture(6, true);
    shadow->srgb_read(6, false);
    shadow->srgb_write(true);
    const bool model = values[0]->integer() & 0x800;
    shadow->vertex_format(model ? 0x83 : 3, 1, nullptr, model ? 3 : 0, on.bump ? 4 : 0);
    const int fog = shadow->height_fog() ? 2 : 0;
    if (blends || hardware->model30()) shadow->vertex_shader("heroes_pbs_vs30", 0);
    if (hardware->model30()) {
        if (blends) shadow->pixel_shader("pbs_tex_transition_ps30", (fog + half_lambert) * 0x840 + (on.cube ? 0x420 : 0));
        else shadow->pixel_shader("heroes_pbs_ps30", (fog + half_lambert) * 0x420 + (on.rim ? 0x108 : 0) + (on.cube ? 0x210 : 0));
    }
    stdshader_100624e0();
    if (on.blend != 1 && on.blend != 3 && !on.test) shadow->alpha_writes(true);
}

void bind_colors(Dynamic* dynamic, Variable** values, int kind) {
    float color[4];
    if (kind == 2) {
        values[Color0]->vector(color, 4);
        dynamic->pixel_constant(17, color);
    } else if (kind == 1 || kind == 3) {
        for (int i = 0; i < 3; ++i) {
            values[Color0 + i]->vector(color, 4);
            for (float& part : color) part *= 2.0f;
            dynamic->pixel_constant(17 + i, color);
        }
    }
}

void surface(Dynamic* dynamic, Variable** values, int reg, int metallic, int smoothness, int dielectric) {
    const float value[4] = {values[metallic]->number(), values[smoothness]->number(), values[dielectric]->number(), 1.0f - values[dielectric]->number()};
    dynamic->pixel_constant(reg, value);
}

void minimum_light(Dynamic* dynamic, Variable** values) {
    const float value[4] = {values[MinLight]->number(), 0, 0, 0};
    dynamic->pixel_constant(28, value);
}

// One draw: textures, constants and the dynamic combination.
void draw(void* self, Dynamic* dynamic, Variable** values, const Features& on, bool blends) {
    const auto bind = [&](int sampler, int texture, int frame) { stdshader_10061890(self, nullptr, sampler, texture, frame); };
    const int map = blends ? transition::Map : pbs::Map;
    if (on.base) bind(0, Base, BaseFrame);
    if (on.cube) bind(1, EnvMap, EnvMapFrame);
    if (on.map) bind(5, map, map + 1);
    if (on.bump) {
        if (config->flat_bump()) dynamic->lightmap(2, 0);
        else bind(2, BumpMap, BumpFrame);
        dynamic->normalize_cube(3);
    }
    if (on.composite) bind(4, CompositeMap, -1);
    if (on.second) bind(6, transition::Texture2, -1);
    if (on.map) bind(5, map, -1);

    const bool height = dynamic->height_fog() && hardware->model30();
    const int lights = dynamic->lights(), fog = dynamic->fog_mode();
    dynamic->vertex_index(lights);
    const int kind = values[BindType]->integer();
    if (hardware->model30()) {
        const int extra = blends ? (on.second ? 6 : 0) + ((on.map ? 2 : 0) + on.mode) * 12 : on.map ? 6 : 0;
        dynamic->pixel_index(((on.composite ? 3 : 0) + kind + extra) * 22 + lights);
    }
    dynamic->ambient_cube(2);
    dynamic->light_constants(8);
    stdshader_100031c0(self, nullptr, 38, BaseTransform);
    stdshader_10003bb0(self, nullptr, 1);
    if (fog == 2) stdshader_10005c00(self, nullptr, 14);
    if (blends) {
        const float rim[4] = {0, values[RimLightExp]->number(), values[RimLightBoost]->number(), 0};
        dynamic->pixel_constant(24, rim);
    }
    bind_colors(dynamic, values, kind);
    if (on.composite) stdshader_100409e0(dynamic, values[CompositeFactor], 20);

    float eye[4] = {};
    dynamic->camera(eye);
    if (on.second && on.mode == 0) {  // A sphere that grows from a point: c23 = point and outer radius, c15.w = inner radius.
        float point[4] = {}, radius[2] = {};
        values[transition::Point]->vector(point, 4);
        values[transition::Radius]->vector(radius, 2);
        eye[3] = radius[0];
        point[3] = radius[1];
        dynamic->pixel_constant(23, point);
    } else if (on.second && on.mode == 1) {
        eye[3] = values[transition::Ratio]->number();
    }
    dynamic->pixel_constant(15, eye);
    dynamic->fog_constant(16, height);
    if (blends && on.cube) stdshader_10003df0(self, nullptr, 27, EnvMapTint, -1, true, values[EnvMapScale]->number());
    if (height) {
        dynamic->height_fog_range();
        dynamic->height_fog_color();
    }
    stdshader_1003f3f0(dynamic, values, fog, on.blend, on.test, 0);
    if (blends) {
        surface(dynamic, values, 25, transition::Metallic, transition::Smoothness, transition::Dielectric);
        minimum_light(dynamic, values);
        surface(dynamic, values, 26, transition::Metallic2, transition::Smoothness2, transition::Dielectric2);
    } else {
        minimum_light(dynamic, values);
        surface(dynamic, values, 23, pbs::Metallic, pbs::Smoothness, pbs::Dielectric);
    }
}

// The virtual table: that of Heroes_Armor_DX9 (100a554c), with ours in the slots a shader class defines.
constexpr int Slots = 19;
struct Class {
    const void* identity;
    void* table[Slots];
    void* object[2];
};

// Two classes for each shader, like every one of the DLL: the one a material names only sends to the one that draws.
template <bool Blends, bool Draws>
struct Shader {
    static constexpr const Parameter* parameters = Blends ? transition::parameters : pbs::parameters;
    static constexpr int count = !Draws ? 0 : Blends ? sizeof transition::parameters / sizeof(Parameter) : sizeof pbs::parameters / sizeof(Parameter);
    static const Parameter* own(int index) { return index < stdshader_10061470() ? nullptr : &parameters[index - stdshader_10061470()]; }

    static const char* __fastcall name(void*) {
        if (Draws) return Blends ? "Heroes_PBS_Texture_Transition_DX9" : "Heroes_PBS_DX9";
        return Blends ? "Heroes_PBS_Texture_Transition" : "Heroes_PBS";
    }
    static const char* __fastcall fallback(void*, void*, Variable**) {  // The values are passed, and it is the callee that takes them off
        if (!Draws) return Shader<Blends, true>::name(nullptr);
        const int level = hardware->level();
        if (level < 70) return "VertexLitGeneric_DX6";
        if (level < 80) return "VertexLitGeneric_DX7";
        if (level < 90) return "VertexLitGeneric_DX8";
        return hardware->model30() ? nullptr : "VertexLitGeneric_DX9";
    }
    static int __fastcall size(void*) { return stdshader_10061470() + count; }
    static const char* __fastcall parameter(void*, void*, int index) { return own(index) ? own(index)->name : stdshader_10061480(index); }
    static const char* __fastcall help(void*, void*, int index) { return own(index) ? own(index)->help : stdshader_100614a0(index); }
    static int __fastcall kind(void*, void*, int index) { return own(index) ? own(index)->kind : stdshader_100614c0(index); }
    static const char* __fastcall initial(void*, void*, int index) { return own(index) ? own(index)->initial : stdshader_100614e0(index); }
    static int __fastcall flags(void*, void*, int index) { return own(index) ? 0 : stdshader_10061500(index); }
    static int __fastcall shader_flags(void*) { return 0; }
    static void __fastcall init(void* self, void*, Variable** values, const char*) {
        if (Draws) prepare(self, values, Blends);
    }
    static void __fastcall init_instance(void* self, void*, Variable** values, void*, const char*) {
        if (Draws) load(self, values, Blends);
    }
    static void __fastcall elements(void* self, void*, Variable** values, Shadow* shadow, Dynamic* dynamic) {
        if (!Draws) return;
        stdshader_1003f360(dynamic, shadow);
        const Features on = read(self, values, Blends);
        if (recording) record(self, shadow, values, on, Blends);
        else draw(self, dynamic, values, on, Blends);
        stdshader_100616e0(self);
        stdshader_1003f390(dynamic, shadow);
    }

    static void add(Class& made);
};

Class classes[4];

}  // namespace

STDSHADER_DATA(100a554c, void* const);  // Table of Heroes_Armor_DX9.

template <bool Blends, bool Draws>
void Shader<Blends, Draws>::add(Class& made) {
    copy(&made.identity, &data_100a554c - 1, sizeof(void*) * (Slots + 1));
    const auto set = [&](int slot, auto function) { made.table[slot] = reinterpret_cast<void*>(function); };
    set(0, name), set(1, fallback), set(2, size), set(6, parameter), set(7, help), set(8, kind), set(9, initial), set(14, flags), set(15, shader_flags);
    set(16, init), set(17, init_instance), set(18, elements);
    stdshader_100636b0(made.object);
    made.object[0] = made.table;
}

// An entry of the table of global constructors: ours register after the one it held (a variable of Heroes_Armor).
STDSHADER(10098110, void, __cdecl, ());
SLOT(1009eb98, void, __cdecl, ()) {
    stdshader_10098110();
    Shader<false, false>::add(classes[0]);
    Shader<false, true>::add(classes[1]);
    Shader<true, false>::add(classes[2]);
    Shader<true, true>::add(classes[3]);
}
