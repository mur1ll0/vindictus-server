// Conditions of the rope hook in server.dll: the names the action tables use, with the numbers both DLLs share.
#include "../../client-native/include/rope_conditions.h"
#include "server169.h"

SERVER(407f4800, int, __fastcall, (void* map, void*, const rope::ByName* entry));   // As_Cond_*: number of a name
SERVER(407f4870, int, __fastcall, (void* map, void*, const rope::ById* entry));     // As_Cond_*: name of a number
SERVER_DATA(40f5d430, unsigned char);
SERVER_DATA(40f5d44c, unsigned char);
SERVER(40834880, void, __fastcall, (rope::Masks* masks, void*, int more));
SERVER(4083b5d0, int, __fastcall, (void* map, void*, const rope::ByName* entry));   // COND_*: number of a name

ORIGINAL(407f5480, int, __cdecl, (void));
REPLACE(407f5480, int, __cdecl, (void)) {
    const int answer = original_407f5480();
    for (const rope::ByName& condition : rope::ANIMATION_CONDITIONS) {
        const rope::ById number = {condition.id, condition.name};
        server_407f4800(&data_40f5d430, nullptr, &condition);
        server_407f4870(&data_40f5d44c, nullptr, &number);
    }
    return answer;
}

// Constructor of the conditions of a player.
ORIGINAL(4083c6a0, void*, __fastcall, (void* self, void*));
REPLACE(4083c6a0, void*, __fastcall, (void* self, void*)) {
    void* answer = original_4083c6a0(self, nullptr);
    rope::extend(&client::field<rope::Masks>(self, 0x191c), server_40834880);
    for (const rope::ByName& condition : rope::CONDITIONS) server_4083b5d0(&client::field<unsigned char>(self, 0x1930), nullptr, &condition);
    return answer;
}
