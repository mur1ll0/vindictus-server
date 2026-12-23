// Bones that grow and shrink with the animation (AE_SCALE_BONE_* of the NA): each DLL keeps what is running and applies it
// where it builds the bones; the server also stretches the box of a blow by `reach` (NA client 1801d2480, server 1801cff60).
#pragma once
#include "anim_events.h"

namespace bone_scale {

struct Scale {
    void* owner;
    int handle, bone;
    char name[64];
    float from[3], to[3], start, duration, reach;
    bool only;     // The bones that hang from this one keep their size.
    bool settled;  // The last size was already given to who draws it.

    void at(float now, float (&size)[3]) const {
        float part = duration > 0.0f ? (now - start) / duration : 1.0f;
        part = part < 0.01f ? 0.01f : part > 1.0f ? 1.0f : part;
        for (int i = 0; i < 3; ++i) size[i] = from[i] + (to[i] - from[i]) * part;
    }
    bool over(float now) const { return now >= start + duration; }
    bool idle() const { return to[0] == 1.0f && to[1] == 1.0f && to[2] == 1.0f && reach == 1.0f; }
};

class Running {
  public:
    // AE_SCALE_BONE_ONCE and _ONLY: bone, three sizes, seconds, reach. AE_SCALE_BONE_RESET: bone, seconds.
    bool take(void* owner, int handle, int bone, int event, const anim_event::Words& words, float now) {
        const bool reset = event == anim_event::SCALE_BONE_RESET;
        if (bone < 0 || bone >= MOST_BONES || words.count() != (reset ? 2 : 6)) return false;
        Scale* s = find(owner, handle, bone);
        float size[3] = {1.0f, 1.0f, 1.0f};
        if (s) s->at(now, size);
        else s = place();
        s->owner = owner, s->handle = handle, s->bone = bone;
        int used = 0;
        for (const char* name = words.text(0); name[used] && used < 63; ++used) s->name[used] = name[used];
        s->name[used] = 0;
        for (int i = 0; i < 3; ++i) s->from[i] = size[i], s->to[i] = reset ? 1.0f : words.number(1 + i);
        s->start = now;
        s->duration = words.number(reset ? 1 : 4);
        s->reach = reset ? 1.0f : words.number(5);
        if (!reset) s->only = event == anim_event::SCALE_BONE_ONCE_ONLY;
        s->settled = false;
        return true;
    }
    Scale* find(void* owner, int handle, int bone) {
        for (int i = 0; i < count_; ++i)
            if (scales_[i].owner == owner && scales_[i].handle == handle && scales_[i].bone == bone) return scales_ + i;
        return nullptr;
    }
    int count() const { return count_; }
    Scale& operator[](int i) { return scales_[i]; }
    void drop(int i) {
        const int last = --count_;
        if (i != last) client::copy(scales_ + i, scales_ + last, sizeof(Scale));
    }

    static constexpr int MOST_BONES = 128;

  private:
    Scale* place() {
        if (count_ < MOST) return scales_ + count_++;
        Scale* oldest = scales_;
        for (Scale& s : scales_)
            if (s.start < oldest->start) oldest = &s;
        return oldest;
    }
    static constexpr int MOST = 256;
    Scale scales_[MOST];
    int count_;
};

// What the client does with one of the events.
void event(void* entity, int id, const anim_event::Words& words);

}  // namespace bone_scale
