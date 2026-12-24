// Vertices of version 5 (NA client): those of version 4, in the places the header gives, and after them a second pair of
// texture coordinates for each vertex. The 1.69 refused the file and the model had no mesh. NA 180013cd0, which keeps the
// second pair as well; nothing in the 1.69 draws with it, so here the file is one of version 4.
#include "datacache169.h"

struct VertexFile { int id, version; };

ORIGINAL(10012f00, void*, __fastcall, (void* cache, void*, const void* model, VertexFile* file));
REPLACE(10012f00, void*, __fastcall, (void* cache, void*, const void* model, VertexFile* file)) {
    if (file->id == 0x56534449 && file->version == 5) file->version = 4;  // The copy in memory, just read.
    return original_10012f00(cache, nullptr, model, file);
}
