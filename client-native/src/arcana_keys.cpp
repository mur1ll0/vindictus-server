// The keys of who can only move and kick (m_isOnlyKickMovement of the player, sent by the server; NA 181513ab0, 181513ce0 and
// 181514a20). The attack key kicks; the ones that walk, the kick and the sprint work; the rest is refused as it goes down.
//
// The camera that looks at the player from a fixed side leaves the keys that walk, the kick, the sprint, the second attack and the
// use (180ae48e0, 181513ab0), and takes away the hints of the actions around (180deb010).
//
// The NA asks it inside KeyDown, that the command of each key calls. The 1.69 has the same KeyDown (380efba0), but the compiler
// wrote it out in every command: here they call it again, and it asks.
#include "../include/arcana.h"
#include "../include/rope_movement.h"

struct Key { int down[2], state; };
CLIENT_DATA(38d449c0, Key);   // attack
CLIENT_DATA(38d4487c, Key);   // smash
CLIENT_DATA(38d44864, Key);   // kick
CLIENT_DATA(38d44a5c, Key);   // forward
CLIENT_DATA(38d44a50, Key);   // back
CLIENT_DATA(38d44a44, Key);   // moveleft
CLIENT_DATA(38d44a38, Key);   // moveright
CLIENT_DATA(38d44a8c, Key);   // walk and sprint
CLIENT_DATA(38d44ab4, bool);  // The keys are off
CLIENT(3891d510, void, __fastcall, (void* variable, void*, int value));  // ConVar::SetValue
CLIENT_DATA(38d44e18, unsigned char);     // What +info turns on
CLIENT_DATA(38b17d18, const char);        // What +info and +function tell the server
CLIENT_DATA(38b17d34, const char);

CLIENT_DATA(38d449d8, Key);   // use
CLIENT_DATA(38d449b4, Key);   // attack2 and aim

namespace rope {  // rope_movement.cpp
Movement* movement(void* player);
Movement* add_movement(void* player);
}  // namespace rope

namespace {
constexpr int DOWN = 1;
constexpr Key LET_GO = {{0, 0}, 4};

bool only_kicks() {
    void* player = data_38d44ab4 ? nullptr : client_38063690();
    const rope::Movement* known = player ? rope::movement(player) : nullptr;
    return known && known->only_kick;
}
bool only_moves() {
    void* player = data_38d44ab4 ? nullptr : client_38063690();
    return player && arcana::only_moves(player);
}
bool allowed(const Key* key) {
    const Key* const list[] = {&data_38d44a5c, &data_38d44a50, &data_38d44a44, &data_38d44a38, &data_38d44864, &data_38d44a8c};
    for (const Key* one : list)
        if (key == one) return true;
    return false;
}
Key* instead_of(Key* key) { return key == &data_38d449c0 ? &data_38d44864 : key; }
void drop_attack() {
    if (data_38d449c0.state & DOWN) data_38d449c0 = LET_GO;
}

void let_go(Key* key) {  // KeyUp, as if the key had no number
    if (data_38d44ab4) return;
    if (only_kicks()) {
        key = instead_of(key);
        drop_attack();
    }
    *key = LET_GO;
}
void __cdecl attack_keyclear() {  // 181514a20
    Key* const keys[] = {&data_38d449c0, &data_38d4487c, &data_38d44864};
    for (Key* key : keys) let_go(key);
}

constexpr engine::Command LIST[] = {{"cl_attack_keyclear", attack_keyclear}};
engine::Commands<1> commands;
}  // namespace

void arcana::arcana_keys() { commands.add(LIST); }
void arcana::set_only_moves(void* player, bool on) {
    if (rope::Movement* known = on ? rope::add_movement(player) : rope::movement(player)) known->only_moves = on;
}
bool arcana::only_moves(void* player) {
    const rope::Movement* known = rope::movement(player);
    return known && known->only_moves;
}

// KeyDown and KeyUp of the commands that call them.
ORIGINAL(380efba0, void, __cdecl, (Key* key, bool forced, bool as_it_is));
REPLACE(380efba0, void, __cdecl, (Key* key, bool forced, bool as_it_is)) {
    if (only_kicks() && !allowed(key = instead_of(key))) return;
    if (only_moves() && !allowed(key) && key != &data_38d449d8 && key != &data_38d449b4) return;
    original_380efba0(key, forced, as_it_is);
}
ORIGINAL(380ec590, void, __cdecl, (Key* key, bool forced, bool as_it_is));
REPLACE(380ec590, void, __cdecl, (Key* key, bool forced, bool as_it_is)) {
    if (only_kicks()) {
        key = instead_of(key);
        drop_attack();
    }
    original_380ec590(key, forced, as_it_is);
}
// First step of every command that lets a key go: any of them ends an attack that began before.
ORIGINAL(380efa20, bool, __cdecl, (Key* key, bool goes_down));
REPLACE(380efa20, bool, __cdecl, (Key* key, bool goes_down)) {
    if (!goes_down && only_kicks()) drop_attack();
    return original_380efa20(key, goes_down);
}

// cl_movementkeyclear (181514b50)
REPLACE(380efb50, void, __cdecl, (void)) {
    Key* const keys[] = {&data_38d44a5c, &data_38d44a50, &data_38d44a38, &data_38d44a44};
    for (Key* key : keys) let_go(key);
}

CLIENT_DATA(38d44ab0, int);  // The 1.69 also clears it whenever the attack ends
REPLACE(380ee9f0, void, __cdecl, (void)) {  // -attack
    replace_380ec590(&data_38d449c0, false, false);
    data_38d44ab0 = 0;
}

#define COMMAND(address, key) \
    CLIENT_DATA(key, Key);    \
    REPLACE(address, void, __cdecl, (void)) { replace_380efba0(&data_##key, false, false); }

COMMAND(380f3530, 38d449c0)  // +attack 18150d710
COMMAND(380f2700, 38d4487c)  // +smash, +grenade1 181512780
COMMAND(380efcd0, 38d44a68)  // +commandermousemove 18150e0d0
COMMAND(380efdd0, 38d4490c)  // +break 18150db60
COMMAND(380efed0, 38d44a14)  // +klook 18150ee50
COMMAND(380effd0, 38d44a80)  // +jlook 18150ecb0
COMMAND(380f00d0, 38d449a8)  // +moveup 1815133e0
COMMAND(380f01d0, 38d4499c)  // +movedown 18150e110
COMMAND(380f02d0, 38d44a08)  // +switch
COMMAND(380f03d0, 38d449fc)  // +lockon 18150f0c0
COMMAND(380f0620, 38d449f0)  // +lookup 18150f340
COMMAND(380f0720, 38d449e4)  // +lookdown 18150f200
COMMAND(380f0c00, 38d44a74)  // +strafe 181512900
REPLACE(380f0d00, void, __cdecl, (void)) { replace_380efba0(&data_38d449b4, false, false); }  // +attack2, +aim 18150d490
REPLACE(380f0e00, void, __cdecl, (void)) { replace_380efba0(&data_38d449d8, false, false); }  // +use 181513520
COMMAND(380f0f00, 38d449cc)  // +jump 18150ed10
COMMAND(380f1000, 38d44990)  // +quickslot1 1815104a0
COMMAND(380f1100, 38d44984)  // +quickslot2 181510600
COMMAND(380f1200, 38d44978)  // +quickslot3 181510760
COMMAND(380f1300, 38d4496c)  // +quickslot4 1815108c0
COMMAND(380f1400, 38d44960)  // +quickslot5 181510a20
COMMAND(380f1500, 38d44954)  // +quickslot6 181510b80
COMMAND(380f1600, 38d44948)  // +quickslot7 181510ce0
COMMAND(380f1700, 38d4493c)  // +quickslot8 181510e40
COMMAND(380f1800, 38d44930)  // +quickslot9 181510fa0
COMMAND(380f1900, 38d44924)  // +quickslot10 181510340
COMMAND(380f1a00, 38d44918)  // +bounce 18150d9a0
COMMAND(380f1b00, 38d44900)  // +quickslot_toggle 181511100
COMMAND(380f1c00, 38d44a2c)  // +graph 18150ebb0
COMMAND(380f1d00, 38d448f4)  // +spskill1 181511c40
COMMAND(380f1e00, 38d448e8)  // +spskill2 181511d80
COMMAND(380f1f00, 38d448dc)  // +spskill3 181511ec0
COMMAND(380f2000, 38d448d0)  // +spskill4 to 6 181512000
COMMAND(380f2100, 38d448c4)  // Six more slots of skills 181512140 and on
COMMAND(380f2200, 38d448b8)
COMMAND(380f2300, 38d448ac)
COMMAND(380f2400, 38d448a0)
COMMAND(380f2500, 38d44894)
COMMAND(380f2600, 38d44888)
COMMAND(380f2800, 38d44870)  // +aim_holding, +grenade2 18150d4b0
COMMAND(380f2a00, 38d44858)  // +game_pad_item_slot_activate 18150fe40
COMMAND(380f2b00, 38d4484c)  // +padquickslotkick1 18150f6c0
COMMAND(380f2c00, 38d44840)  // +padquickslotkick2 18150f800
COMMAND(380f2d00, 38d44834)  // +padquickslotkick3 18150f940
COMMAND(380f2e00, 38d44828)  // +padquickslotkick4 and 5, that the NA does not have
COMMAND(380f2f00, 38d4481c)
COMMAND(380f3000, 38d44810)  // +autorun 18150d860
COMMAND(380f3230, 38d447f8)  // +casting1 18150dcb0
COMMAND(380f3330, 38d447ec)  // +casting2 18150ddf0
COMMAND(380f3430, 38d447e0)  // +casting3 18150df30

// Two more do something else besides, whatever happens to the key.
constexpr int TELL = 0x184 / 4;
void tell(const char* what) { client::method<void(__fastcall*)(void*, void*, const char*)>(data_38cd2f0c, TELL)(data_38cd2f0c, nullptr, what); }
CLIENT_DATA(38d44a98, Key);
REPLACE(380f0ad0, void, __cdecl, (void)) {  // +info, +speed 18150ec20
    replace_380efba0(&data_38d44a98, false, false);
    client_3891d510(&data_38d44e18, nullptr, 1);
    tell(&data_38b17d18);
}
CLIENT_DATA(38d44804, Key);
REPLACE(380f3100, void, __cdecl, (void)) {  // +function 18150ea50
    replace_380efba0(&data_38d44804, false, false);
    tell(&data_38b17d34);
}

// The hints of the actions around the player (virtual 94 of CHeroesHudContextAction)
ORIGINAL(386176e0, void, __fastcall, (void* self, void*));
REPLACE(386176e0, void, __fastcall, (void* self, void*)) {
    constexpr unsigned ANIMATION = 0x187c;
    constexpr int SHOW = 31;
    void* player = client_38063690();
    if (!player || !client::field<void*>(player, ANIMATION) || !arcana::only_moves(player)) return original_386176e0(self, nullptr);
    client::method<void(__fastcall*)(void*, void*, bool)>(self, SHOW)(self, nullptr, false);
}
