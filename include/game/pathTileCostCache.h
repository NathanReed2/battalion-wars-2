// The functions of pathTileCostCache.cpp that other files call.
#ifndef GAME_PATHTILECOSTCACHE_H
#define GAME_PATHTILECOSTCACHE_H

#include "game/gtypes.h"

class cPathRequestQueue;

extern "C" {
void pathTileCostCacheInit(cPathRequestQueue*);  // empty (pathTileCostCache.cpp)
}

#endif
