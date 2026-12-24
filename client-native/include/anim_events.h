// Animation events of the NA the 1.69 does not know (AE_* names of the scripts next to the models), registered in the
// table both DLLs fill when they start. The numbers are ours: the 1.69 ends at 0x11a and gives the later ones to the
// events of each monster as they register, on both sides alike.
#pragma once
#include "client169.h"

namespace anim_event {

enum Kind : unsigned { SERVER_SIDE = 0x01, BOTH_SIDES = 0x11, WEAPON = 0x0d, CLIENT_SIDE = 0x10 };  // As the 1.69 registers its own

enum Id : int {
    WEAPON_ENABLE_ATTACK_POINTS = 0x130,
    WEAPON_DISABLE_ATTACK_POINTS,
    WEAPON_PLAY_SEQUENCE,
    ROPEDASH_MOVE_SCALE,
    SCALE_BONE_ONCE,
    SCALE_BONE_ONCE_ONLY,
    SCALE_BONE_RESET,
    TEXTURE_TRANSITION,
    ENABLE_EFFECT,
    CAMERA_BESIDE_PLAYER,
    CAMERA_LEAVE_PLAYER,
    IGNORE_STUCK_VELOCITY,
    MARK_PLAYER,
    TELEPORT_TO_MARKED,
    PROP_SET_SEQUENCE,
    SWIM_AREA_ATTACK,
};

struct Entry { const char* name; int id; unsigned kind; };
constexpr Entry EVENTS[] = {
    {"AE_WEAPON_ENABLE_ATTACK_POINTS", WEAPON_ENABLE_ATTACK_POINTS, WEAPON},
    {"AE_WEAPON_DISABLE_ATTACK_POINTS", WEAPON_DISABLE_ATTACK_POINTS, WEAPON},
    {"AE_WEAPON_PLAY_SEQUENCE", WEAPON_PLAY_SEQUENCE, WEAPON},
    {"AE_ROPEDASH_MOVE_SCALE", ROPEDASH_MOVE_SCALE, SERVER_SIDE},
    {"AE_SCALE_BONE_ONCE", SCALE_BONE_ONCE, BOTH_SIDES},
    {"AE_SCALE_BONE_ONCE_ONLY", SCALE_BONE_ONCE_ONLY, 0x05},
    {"AE_SCALE_BONE_RESET", SCALE_BONE_RESET, 0x05},
    {"AE_CL_TEXTURE_TRANSITION", TEXTURE_TRANSITION, CLIENT_SIDE},
    {"AE_CL_ENABLE_EFFECT", ENABLE_EFFECT, CLIENT_SIDE},
    {"AE_CL_ENABLE_CAM_REGULAR_DIST", CAMERA_BESIDE_PLAYER, CLIENT_SIDE},
    {"AE_CL_DISABLE_CAM_REGULAR_DIST", CAMERA_LEAVE_PLAYER, CLIENT_SIDE},
    {"AE_IGNORE_STUCK_SOLVE_VELOCITY", IGNORE_STUCK_VELOCITY, SERVER_SIDE},
    {"AE_NPC_FIND_TELEPORT_PLAYER_AND_MARK", MARK_PLAYER, SERVER_SIDE},
    {"AE_NPC_TELEPORT_TO_MARK_PLAYER", TELEPORT_TO_MARKED, SERVER_SIDE},
    {"AE_PROP_SET_SEQUENCE", PROP_SET_SEQUENCE, SERVER_SIDE},
    {"AE_RUPACITUS_SWIM_CREATE_ANIMATING_AREA_ATTACK", SWIM_AREA_ATTACK, BOTH_SIDES},
};

struct Event { int id; const char* options; };  // Start of animevent_t

// The words of the options of an event, as the NA splits them; a word is also a number (0 when it is not one).
class Words {
  public:
    explicit Words(const char* text) {
        while (text && count_ < MOST) {
            while (*text == ' ' || *text == '\t') ++text;
            if (!*text) break;
            unsigned used = 0;
            for (; *text && *text != ' ' && *text != '\t'; ++text) {
                if (used + 1 < LONGEST) words_[count_][used++] = *text;
            }
            words_[count_++][used] = 0;
        }
    }
    int count() const { return count_; }
    const char* text(int at) const { return at < count_ ? words_[at] : ""; }
    float number(int at) const {
        const char* c = text(at);
        const bool negative = *c == '-';
        if (*c == '-' || *c == '+') ++c;
        float value = 0.0f, unit = 1.0f;
        for (; *c >= '0' && *c <= '9'; ++c) value = value * 10.0f + static_cast<float>(*c - '0');
        if (*c == '.') {
            for (++c; *c >= '0' && *c <= '9'; ++c) value += static_cast<float>(*c - '0') * (unit *= 0.1f);
        }
        return negative ? -value : value;
    }
    int integer(int at) const { return client::whole(number(at)); }

  private:
    static constexpr int MOST = 12, LONGEST = 128;
    char words_[MOST][LONGEST];
    int count_ = 0;
};

// The three events of a weapon; the slots are the ones of the single-point events of each DLL.
template <int ENABLE_POINT, int DISABLE_POINT>
bool on_weapon(void* weapon, const Event* event, void(__fastcall* play_sequence)(void*, void*, const char*)) {
    if (event->id < WEAPON_ENABLE_ATTACK_POINTS || event->id > WEAPON_PLAY_SEQUENCE) return false;
    const Words words(event->options);
    if (event->id == WEAPON_PLAY_SEQUENCE) {
        play_sequence(weapon, nullptr, words.text(0));
        return true;
    }
    for (int i = 0; i < words.count(); ++i) {
        if (event->id == WEAPON_ENABLE_ATTACK_POINTS) {
            client::method<void(__fastcall*)(void*, void*, int, const char*)>(weapon, ENABLE_POINT)(weapon, nullptr, words.integer(i), nullptr);
        } else {
            client::method<void(__fastcall*)(void*, void*, int)>(weapon, DISABLE_POINT)(weapon, nullptr, words.integer(i));
        }
    }
    return true;
}

}  // namespace anim_event
