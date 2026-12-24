// A monster that leaves the battle for a while is no longer the target the players keep (NA 180668160): the scars of Lynn
// (180655d50) and the mana spear of Arisha (1806d32a0). The other two classes the NA asks are not in the 1.69.
#include "../include/aessidhe.h"
#include "../include/arcana.h"

namespace {
using server::field;
using server::method;
constexpr int CLASS_NAME = 9;
struct Scars {  // An entry of the list of Lynn
    unsigned target;
    unsigned char rest_[0x1a];
    unsigned short next;
};
static_assert(sizeof(Scars) == 0x20);
constexpr unsigned SCARS = 0x3bd0, FIRST_SCARS = 0x3bdc, SPEAR_TARGET = 0x3bd4, SPEAR_ON = 0x3be8;
constexpr unsigned short LAST = 0xffff;
}  // namespace

SERVER(40594010, void, __fastcall, (void* lynn, void*));     // Drops the entries without a target
SERVER(40590a90, void, __fastcall, (void* lynn, void*));     // Counter over the player
SERVER(40564e50, void, __fastcall, (void* arisha, void*));   // Lets go of the target
SERVER(40994755, int, __cdecl, (const char* a, const char* b));

static void forget_scars(void* lynn, unsigned target, int number) {
    auto* list = field<Scars*>(lynn, SCARS);
    for (unsigned short i = field<unsigned short>(lynn, FIRST_SCARS); list && i != LAST; i = list[i].next) {
        if (list[i].target != target) continue;
        list[i].target = arcana::NOBODY;
        server_40594010(lynn, nullptr);
        arcana::tell(lynn, "cc_lynn_scar_delete %d", number);
        server_40590a90(lynn, nullptr);
        return;
    }
}

void aessidhe::release_locked(void* monster) {
    const unsigned target = rope::handle_of(monster);
    const int number = npc::ask<int>(npc::data_40d6ee50, arcana::INDEX_OF_EDICT, field<void*>(monster, arcana::EDICT));
    for (int i = 1; i <= npc::most_players(); ++i) {
        void* player = npc::player_at(i);
        if (!player) continue;
        const char* name = method<const char*(__fastcall*)(void*, void*)>(player, CLASS_NAME)(player, nullptr);
        if (!server_40994755(name, "CHeroesPlayerLynn")) forget_scars(player, target, number);
        else if (!server_40994755(name, "CHeroesPlayerArisha") && field<bool>(player, SPEAR_ON) && field<unsigned>(player, SPEAR_TARGET) == target)
            server_40564e50(player, nullptr);
    }
}
