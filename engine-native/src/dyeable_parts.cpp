// One list of the table DyeableParts for every item, instead of a copy in each.
//
// The 1.69 reads the table to a list of the item database (HeroesSQLiteWrapper +0x94) and then appends every row of it to the
// record of every item (422bec20): the 586 rows with the inners of the Miri (109 in the original) cost 925 MB, measured, of a
// process that has 4 GB. Nobody reads the list of a record: what takes dye is asked by name (virtual 7, 422ceaf0), which looks
// in the list of the database. The NA has one map keyed by the item class (1802fb5b0). Here the list of a record is a view of
// the one of the database, filled before any item and not changed after: the rows, their order and their count are the same.
#include "../include/engine169.h"

namespace {
struct Part { char* name; int room, grow, length; bool channels[3]; };  // A CUtlString and the channels that take dye
struct Parts { Part* memory; int room, grow, count; Part* elements; };  // CUtlVector
static_assert(sizeof(Part) == 0x14 && sizeof(Parts) == 0x14);
constexpr int VIEW = int(0x80445945);  // Growth of a view: below zero, CUtlMemory neither grows nor frees it. Ours alone.
}  // namespace

ENGINE_DATA(42e5b78c, Parts);  // The list of the database: 42e5b6f8 is the only HeroesSQLiteWrapper

// InsertBefore. The loader and the copy of a record (422a94c0) add the rows of the table one by one, from the first, to an empty
// list: it becomes a view that grows over them. A second row of an item in ItemClassInfo would add them all again to the same
// record, by the append alone (the features of a region leave one row of each, so it does not happen): a view already has them.
ORIGINAL(42296810, int, __fastcall, (Parts* list, void*, int at, const Part* part));
REPLACE(42296810, int, __fastcall, (Parts* list, void*, int at, const Part* part)) {
    const Parts& table = data_42e5b78c;
    if (list != &table && part >= table.memory && part < table.memory + table.count && at == list->count) {
        const int row = int(part - table.memory);
        if (!row && !list->memory) *list = {table.memory, table.count, VIEW, 0, table.memory};
        if (list->grow == VIEW && row <= list->count) {
            list->count += row == list->count;
            return row;
        }
    }
    if (list->grow == VIEW) {  // Any other row: the list needs rows of its own.
        const Parts view = *list;
        *list = {};
        for (int i = 0; i < view.count; ++i) original_42296810(list, nullptr, i, view.memory + i);
    }
    return original_42296810(list, nullptr, at, part);
}

// RemoveAll, which the end of a record calls before it gives the memory back: the rows of a view stay.
ORIGINAL(4229c110, void, __fastcall, (Parts* list, void*));
REPLACE(4229c110, void, __fastcall, (Parts* list, void*)) {
    if (list->grow == VIEW) *list = {};
    else original_4229c110(list, nullptr);
}
