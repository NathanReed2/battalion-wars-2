// The functions of lockedCache.cpp that other files call.
#ifndef GAME_LOCKEDCACHE_H
#define GAME_LOCKEDCACHE_H

#include "game/gtypes.h"

extern "C" {
void lockedCacheClearViewStateFlag();
void lockedCacheLoadViewState();
}

extern u8 sLockedCacheViewStateLoaded;

#endif
