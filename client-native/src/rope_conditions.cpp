// Conditions of the rope hook in client.dll: the names the action tables use, with the numbers both DLLs share.
#include "../../client-native/include/rope_conditions.h"


CLIENT(387f29c0, int, __fastcall, (void* map, void*, const rope::ByName* entry));   // As_Cond_*: number of a name
CLIENT(387f2a30, int, __fastcall, (void* map, void*, const rope::ById* entry));     // As_Cond_*: name of a number
CLIENT_DATA(38fab1d8, unsigned char);
CLIENT_DATA(38fab1f4, unsigned char);
CLIENT(38895ea0, void, __fastcall, (rope::Masks* masks, void*, int more));
CLIENT(3889d030, int, __fastcall, (void* map, void*, const rope::ByName* entry));   // COND_*: number of a name

ORIGINAL(387f33c0, int, __cdecl, (void));
REPLACE(387f33c0, int, __cdecl, (void)) {
    const int answer = original_387f33c0();
    for (const rope::ByName& condition : rope::ANIMATION_CONDITIONS) {
        const rope::ById number = {condition.id, condition.name};
        client_387f29c0(&data_38fab1d8, nullptr, &condition);
        client_387f2a30(&data_38fab1f4, nullptr, &number);
    }
    return answer;
}

// Constructor of the conditions of a player.
ORIGINAL(3889dc10, void*, __fastcall, (void* self, void*));
REPLACE(3889dc10, void*, __fastcall, (void* self, void*)) {
    void* answer = original_3889dc10(self, nullptr);
    rope::extend(&client::field<rope::Masks>(self, 0x1944), client_38895ea0);
    for (const rope::ByName& condition : rope::CONDITIONS) client_3889d030(&client::field<unsigned char>(self, 0x1958), nullptr, &condition);
    return answer;
}
