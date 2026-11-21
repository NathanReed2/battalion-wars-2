// The path tile cost cache's state (pathTileGrid reads it), its set-up hook and a zero vector with its static initialiser;
// the cache's own code is stripped.
#include "game/sVector4.h"

class cPathRequestQueue;

extern "C" {

// empty (tail-called by cPathWorld's constructor with its new request queue)
void pathTileCostCacheInit(cPathRequestQueue*) {}

}

static sVector4 sZeroVec4CostCache(0.0f, 0.0f, 0.0f, 0.0f);  // set by the static initialiser

struct sTileCostEntry;

u8 gTileCostCacheEnabled;                           // the cache is used when set
sTileCostEntry* gTileCostNextEntry;                 // the next free entry
