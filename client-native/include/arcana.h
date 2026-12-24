// What the battle against npc_arcana adds to the client: its two network classes, the two conditions of the player, the keys of who
// can only kick and the camera that stays at a place.
#pragma once
#include "engine169.h"
#include "rope_conditions.h"

namespace arcana {

// The NA numbers are 0xa5 and 0x99; the 1.69 has 128 bits and the rope uses up to 0x7c.
constexpr int AS_ONLY_KICK = conditions::ONLY_KICK, AS_KEEP_MOVE_ANGLE = conditions::DO_NOT_ADJUST_MOVE_ANGLE_TO_CAM;  // condition_sets.h
constexpr rope::ByName CONDITIONS[] = {{"As_Cond_Only_Kick", AS_ONLY_KICK}, {"As_Cond_Do_Not_Adjust_Move_Angle_To_Cam", AS_KEEP_MOVE_ANGLE}};

struct Point { float x, y, z; };

// arcana.cpp
void set_condition(void* player, int condition, bool on);  // 18026b660, 1802646b0
bool has_condition(void* player, int condition);           // 1802683e0

// arcana_keys.cpp
void arcana_keys();                         // Adds its command
void set_only_moves(void* player, bool on);  // Byte 0x8516 of the player in the NA
bool only_moves(void* player);

// arcana_camera.cpp
constexpr int POINT_CAMERA = 0xd, ANGLE_CAMERA = 0xe;
// Nothing of the NA asks for the two last ones, but its functions have them: the camera goes along with the player, and the usual
// one is left looking the way this one was.
void camera_to(void* player, float time, const Point& place, const Point& angles, bool follow = false);  // 180aca740
void camera_back(void* player, float time, bool turn = false, int which = POINT_CAMERA);                  // 180ac8f30
void camera_around(void* player, float time, const Point& angles, float distance, float height);         // 180ae48e0
void hold_view(void* player, bool on);  // 180a56dd0: the mouse and the stick turn no camera

}  // namespace arcana
