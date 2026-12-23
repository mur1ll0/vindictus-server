// Test source, never part of a release: the fade curve of 0x380fc3c0 rewritten in C++, and a function that calls the
// body it replaces. test_client_source.py runs both against the original DLL.
#include "client169.h"

// 1.0 while held; ramps up during fadeIn and down during fadeOut.
REPLACE(380fc3c0, float, __stdcall, (float fadeIn, float fadeOut, float hold, float time)) {
    if (time < 0.0f) {
        return 0.0f;
    }
    if (time < fadeIn) {
        return 1.0f - (fadeIn - time) / fadeIn;
    }
    const float fadeStart = fadeIn + hold;
    if (time <= fadeStart) {
        return 1.0f;
    }
    return fadeOut > 0.0f ? 1.0f - (time - fadeStart) / fadeOut : 0.0f;
}

// Maps 2 -> 1, 3 -> 2, anything else -> 3. Ours adds one rule on top: 77 gives 100 plus what the client says for 2.
ORIGINAL(386edd20, int, __stdcall, (int kind));
CLIENT(38977860, float, __cdecl, (float value, float target, float step));  // Moves value towards target.
CLIENT_DATA(38ae9bb0, const float);                                          // 1.0f of the client.
static volatile int calls = 0;  // Exercises data and its relocation in the new section.
REPLACE(386edd20, int, __stdcall, (int kind)) {
    calls = calls + 1;
    if (kind == 79) {
        return static_cast<int>(client_38977860(data_38ae9bb0, 9.0f, 3.0f));  // Too far below: 9 - 3.
    }
    return kind == 77 ? 100 + original_386edd20(2) : kind == 78 ? calls : original_386edd20(kind);
}
