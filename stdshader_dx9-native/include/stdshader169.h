// Binding between our C++ and the stdshader_dx9.dll 1.69, base 0x10000000. Same rules as client169.h;
// `native.py --module stdshader_dx9` resolves the names from .cache/stdshader_dx9-source/v169.
//
//   STDSHADER(10061890, void, __fastcall, (void* shader, void*, int sampler, int texture, int frame));
//   STDSHADER_DATA(100cf4a0, void*);
//
// Slots of the engine interfaces are those of the 1.69, read from what Heroes_Armor (10038060, 100382a0) calls and
// checked against the tables of shaderapidx9.dll.
#pragma once
#include "../../client-native/include/client169.h"

#define STDSHADER(address, result, convention, arguments) extern "C" result convention stdshader_##address arguments
#define STDSHADER_DATA(address, type) extern "C" type data_##address

namespace shader {

using client::copy;
using client::method;

template <typename Result = void, typename... Arguments>
inline Result call(void* object, unsigned slot, Arguments... arguments) {
    return method<Result(__fastcall*)(void*, void*, Arguments...)>(object, slot)(object, nullptr, arguments...);
}

struct Variable {  // IMaterialVar.
    float number() { return call<float>(this, 3); }
    void set(int value) { call(this, 4, value); }
    int integer() { return call<int>(this, 5); }
    void vector(float* out, int count) { call(this, 16, out, count); }
    int type() { return call<int>(this, 23); }
    bool defined() { return call<bool>(this, 24); }
};
constexpr int Texture = 3;  // Type of a variable that holds a loaded texture.

struct Shadow {  // IShaderShadow: the state recorded once for each material.
    void alpha_writes(bool on) { call(this, 14, on); }
    void vertex_format(unsigned flags, int textures, int* dimensions, int weights, int user) { call(this, 23, flags, textures, dimensions, weights, user); }
    void vertex_shader(const char* name, int index) { call(this, 24, name, index); }
    void pixel_shader(const char* name, int index) { call(this, 25, name, index); }
    void srgb_write(bool on) { call(this, 28, on); }
    void srgb_read(int sampler, bool on) { call(this, 29, sampler, on); }
    void texture(int sampler, bool on) { call(this, 32, sampler, on); }
    bool height_fog() { return call<bool>(this, 51); }
};

struct Dynamic {  // IShaderDynamicAPI: what changes at each draw.
    void lightmap(int sampler, int page) { call(this, 10, sampler, page); }
    void normalize_cube(int sampler) { call(this, 12, sampler); }
    int fog_mode() { return call<int>(this, 13); }
    void pixel_constant(int reg, const float* value, int count = 1) { call(this, 40, reg, value, count, false); }
    void camera(float* out) { call(this, 42, out); }
    int lights() { return call<int>(this, 44); }
    void vertex_index(int index) { call(this, 49, index); }
    void pixel_index(int index) { call(this, 50, index); }
    void fog_constant(int reg, bool height) { call(this, 54, reg, height); }
    void ambient_cube(int reg) { call(this, 56, reg); }
    void light_constants(int reg) { call(this, 57, reg); }
    bool height_fog() { return call<bool>(this, 96); }
    void height_fog_range() { call(this, 101); }  // c32
    void height_fog_color() { call(this, 102); }  // c33
};

struct Hardware {  // IMaterialSystemHardwareConfig.
    bool cube_maps() { return call<bool>(this, 15); }
    int level() { return call<int>(this, 29); }
    int hdr() { return call<int>(this, 48); }
    bool bump() { return call<bool>(this, 50); }
    bool model30() { return call<bool>(this, 51); }
};

struct Config {  // MaterialSystem_Config_t.
    unsigned flags() { return client::field<unsigned>(this, 0x24); }
    bool no_bump() { return flags() >> 8 & 1; }
    bool flat_bump() { return client::field<bool>(this, 0x3a); }
};

}  // namespace shader

STDSHADER_DATA(100cf4a0, shader::Hardware*);
STDSHADER_DATA(100cf4a4, shader::Config*);
STDSHADER_DATA(100cf47c, shader::Shadow*);  // Set only while the state of a material is recorded.
#define hardware data_100cf4a0
#define config data_100cf4a4
#define recording data_100cf47c

// CBaseShader.
STDSHADER(100636b0, void*, __fastcall, (void* shader));  // Constructor: registers the shader in the DLL.
STDSHADER(10061470, int, __cdecl, ());                   // Variables every shader has: 11.
STDSHADER(10061480, const char*, __stdcall, (int index));
STDSHADER(100614a0, const char*, __stdcall, (int index));
STDSHADER(100614c0, int, __stdcall, (int index));
STDSHADER(100614e0, const char*, __stdcall, (int index));
STDSHADER(10061500, int, __stdcall, (int index));
STDSHADER(100616e0, void, __fastcall, (void* shader));  // Draw.
STDSHADER(100617d0, void, __fastcall, (void* shader, void*, int variable));  // Load a texture,
STDSHADER(10061810, void, __fastcall, (void* shader, void*, int variable));  // a bump map,
STDSHADER(10061850, void, __fastcall, (void* shader, void*, int variable));  // a cube map.
STDSHADER(10061890, void, __fastcall, (void* shader, void*, int sampler, int texture, int frame));
STDSHADER(10061ec0, void, __fastcall, (void* shader, void*, int texture, bool base));  // Blending of the material.
STDSHADER(100624e0, void, __cdecl, ());                                                // Fog of the pixel.
// CBaseVSShader and the helpers of the Heroes shaders.
STDSHADER(100031c0, void, __fastcall, (void* shader, void*, int reg, int transform));
STDSHADER(10003bb0, void, __fastcall, (void* shader, void*, int reg));  // Modulation, linear.
STDSHADER(10003df0, void, __fastcall, (void* shader, void*, int reg, int tint, int alpha, bool linear, float scale));
STDSHADER(10005320, int, __fastcall, (void* shader, void*, int texture, bool base));  // Kind of blending, 0 to 3.
STDSHADER(10005c00, void, __fastcall, (void* shader, void*, int reg));  // Colour of the water fog.
STDSHADER(1003f360, void, __cdecl, (shader::Dynamic* dynamic, shader::Shadow* shadow));
STDSHADER(1003f390, void, __cdecl, (shader::Dynamic* dynamic, shader::Shadow* shadow));
STDSHADER(1003f3f0, void, __cdecl, (shader::Dynamic* dynamic, shader::Variable** values, int fog, int blend, bool test, int reg));
STDSHADER(10040820, void, __cdecl, (void* shader, shader::Variable** values));  // Default of every undefined variable.
STDSHADER(100409e0, void, __cdecl, (shader::Dynamic* dynamic, shader::Variable* matrix, int reg));
