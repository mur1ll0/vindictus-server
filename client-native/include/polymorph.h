// A player seen and played as a character of the story (NA "polymorph_csf"): one sheet of scripts/change_csf_info.txt, which
// both DLLs read by themselves. The network carries only the number of the sheet, counted from 1 in the order of the file.
#pragma once
#include "client169.h"

namespace polymorph {

constexpr const char* FILE = "scripts/change_csf_info.txt";
constexpr int STATS = 25, TEXT = 64, MOST_BASES = 4, HEALTH = 8, STAMINA = 9;

struct Sheet {
    char name[TEXT] = {}, csf[128] = {}, look[TEXT] = {}, player[TEXT] = {}, guild[TEXT] = {}, portrait[TEXT] = {}, sub_weapon[TEXT] = {};
    int level = 0;
    int stats[STATS] = {};  // Numbered as the game numbers them
    void* skills = nullptr;      // Of the tree the sheet was read from
    void* quick_slots = nullptr;
};

inline void put(char* to, int size, const char* from) {
    int i = 0;
    for (; from && from[i] && i < size - 1; ++i) to[i] = from[i];
    to[i] = 0;
}

inline bool starts(const char* text, const char* with) {
    for (; *with; ++text, ++with)
        if (*text != *with) return false;
    return true;
}

// A slot and how many: "3,20".
inline bool slot_and_count(const char* text, int* slot, int* count) {
    int value[2] = {}, at = 0;
    bool digit = false;
    for (; *text; ++text) {
        if (*text >= '0' && *text <= '9') value[at] = value[at] * 10 + (*text - '0'), digit = true;
        else if (*text == ',' && digit && at == 0) at = 1, digit = false;
        else if (*text != ' ') return false;
    }
    *slot = value[0], *count = value[1];
    return at == 1 && digit;
}

// Keys is the KeyValues of each DLL: find(tree, name), text(tree, name, other), number(tree, name, other).
template <typename Keys>
bool read(Sheet* sheet, void* root, const char* name, int depth = 0) {
    void* own = root && name && *name ? Keys::find(root, name) : nullptr;
    if (!own || depth > MOST_BASES) return false;
    if (depth == 0) {
        *sheet = Sheet();
        sheet->stats[HEALTH] = 5000, sheet->stats[STAMINA] = 200;
    }
    // What the base says stays unless the sheet says something else.
    char base[TEXT];
    put(base, TEXT, Keys::text(own, "base", ""));
    if (*base) read<Keys>(sheet, root, base, depth + 1);
    put(sheet->name, TEXT, name);
    const auto text = [&](const char* key, char* to, int size) {
        const char* found = Keys::text(own, key, "");
        if (found && *found) put(to, size, found);
    };
    text("csfName", sheet->csf, sizeof sheet->csf);
    text("csfClass", sheet->look, TEXT);
    text("playerName", sheet->player, TEXT);
    text("guildName", sheet->guild, TEXT);
    text("portraitName", sheet->portrait, TEXT);
    text("SubWeaponType", sheet->sub_weapon, TEXT);
    sheet->level = Keys::number(own, "playerLevel", sheet->level);
    // The NA also has ATKLimitOver and DamageReflect, which the 1.69 has no number for.
    static const struct { const char* key; int stat; } NUMBERS[] = {{"ATK", 0}, {"MATK", 1}, {"DEF", 2}, {"health", HEALTH},
        {"stamina", STAMINA}, {"ATKSpeed", 14}, {"ATKAbsolute", 15}, {"Critical", 16}, {"CritFactor", 17}, {"ResCritical", 18}, {"Balance", 19}};
    for (const auto& number : NUMBERS) sheet->stats[number.stat] = Keys::number(own, number.key, sheet->stats[number.stat]);
    if (void* skills = Keys::find(own, "skill")) sheet->skills = skills;
    if (void* slots = Keys::find(own, "quickSlot")) sheet->quick_slots = slots;
    return true;
}

// Number of a sheet in the file and the other way round.
template <typename Keys>
int number_of(void* root, const char* name) {
    int number = 0;
    for (void* one = root ? Keys::first(root) : nullptr; one; one = Keys::next(one)) {
        ++number;
        if (Keys::same(Keys::name(one), name)) return number;
    }
    return 0;
}

template <typename Keys>
const char* name_of(void* root, int number) {
    for (void* one = root ? Keys::first(root) : nullptr; one; one = Keys::next(one))
        if (--number == 0) return Keys::name(one);
    return "";
}

}  // namespace polymorph
