// The list of the marketplace window, without a copy of the table DyeableParts in every item.
//
// engine.dll hangs the whole table DyeableParts on every item it loads (422bec20). The first time the marketplace window opens
// (HeroesTradePurchaseFacade virtual 1, 384e80b0) the 1.69 copies the record of every item to a list of its own, and a search
// copies the records it finds to a second one; both are kept until the game ends. The 586 rows of the table (109 in the original
// database) cost about 45 KB in each record: near 1 GB for 20,000 items, and the next map no longer fitted. The NA keeps two
// pointers per item, to the name and to the record of the engine (1814bbde0). Here a record of the window points to the list of
// the engine instead of copying it: the engine fills it once, before it hands out any item, and never changes or frees it.
#include "../include/client169.h"

namespace {
struct Part { char* name; int room, grow, length; bool channels[3]; };  // A CUtlString and the channels that take dye
struct Parts { Part* memory; int room, grow, count; Part* elements; };  // CUtlVector
static_assert(sizeof(Part) == 0x14 && sizeof(Parts) == 0x14);
constexpr int NOT_OURS = -1;  // CUtlMemory::EXTERNAL_BUFFER_MARKER: the client neither grows nor frees such a memory
}  // namespace

CLIENT(38327610, void, __fastcall, (Parts* list, void*));  // Purge: RemoveAll and gives the memory back

// CopyArray of that list. Only the copy of a record of the window (384e5b00) calls it, always with the list of the engine or
// with one that already points to it.
REPLACE(384e4490, void, __fastcall, (Parts* list, void*, Part* from, int count)) {
    client_38327610(list, nullptr);
    if (count > 0) *list = {from, count, NOT_OURS, count, from};
}

// RemoveAll: the names of a list that is not ours stay where they are, and the list is an empty one again.
ORIGINAL(38323fe0, void, __fastcall, (Parts* list, void*));
REPLACE(38323fe0, void, __fastcall, (Parts* list, void*)) {
    if (list->grow == NOT_OURS) *list = {};
    else original_38323fe0(list, nullptr);
}
