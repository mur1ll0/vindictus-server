// weapon_linkrope: the rope hook the story gives to the player. The trigger decides the anchor, the weapon throws the
// rope and carries the player. Built on the CWeaponHookshot of the 1.69, as the class of the NA is.
#pragma once
#include "hook_anchor.h"
#include "rope_player.h"

namespace rope {

struct Vector {
    float x, y, z;
};
inline Vector operator+(Vector a, Vector b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vector operator-(Vector a, Vector b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vector operator*(Vector a, float by) { return {a.x * by, a.y * by, a.z * by}; }
inline float dot(Vector a, Vector b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float root(float value) {
    __asm fld value
    __asm fsqrt
    __asm fstp value
    return value;
}
inline float cosine(float value) {
    __asm fld value
    __asm fcos
    __asm fstp value
    return value;
}
inline float length(Vector v) { return root(dot(v, v)); }
inline Vector flat(Vector v) { return {v.x, v.y, 0}; }
inline Vector unit(Vector v) {
    const float size = length(v);
    return size > 0 ? v * (1 / size) : Vector{};
}

struct Weapon {
    unsigned char base[0x8e4];  // CWeaponHookshot
    // Sent to the client (DT_WeaponLinkrope).
    bool has_next_anchor, useable, cancel_enable, direct, aim_during;
    // Of the server.
    bool continuing, aiming, firing, has_safe_point;
    float max_distance;
    float threshold;                  // Cosine of the angle an anchor can be away from the front of the player.
    unsigned target, next;            // Handles of the anchor to use now and of the one after it.
    int fire_sequence;
    int hold;                         // Attachment of the monster to pull to, or NO_BONE
    Vector safe_point;
};

constexpr float DEFAULT_DISTANCE = 500.0f, NEXT_DISTANCE = 800.0f;
constexpr int NO_BONE = -1;

Weapon* held(void* player);                   // The rope, when it is the secondary weapon of the player.
bool useable(Weapon* weapon);                 // NA virtual 564
void reset(Weapon* weapon);                   // NA virtual 567
void clear_target(Weapon* weapon);            // NA 180d3e520
void return_to_safe_point(Weapon* weapon);    // NA 180d3d110
void set(Weapon* weapon, bool Weapon::*field, bool value);
hook::Anchor* first_anchor(Weapon* weapon, void* player);
void show_target(void* player, void* target, int bone, bool now);           // NA 180d3e860

Vector origin(void* entity);
void* from_handle(unsigned handle);
unsigned handle_of(void* entity);
bool animation_condition(void* player, int id);
bool is_player(void* entity);
Vector forward_of(void* entity);
void command(void* player, const char* text);
void clear_conditions(void* player);          // COND_LINKROPE_*

}  // namespace rope
