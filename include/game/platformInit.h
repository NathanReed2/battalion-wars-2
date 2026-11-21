// The functions of platformInit.cpp that other files call.
#ifndef GAME_PLATFORMINIT_H
#define GAME_PLATFORMINIT_H

#include "game/gtypes.h"

extern u8 gLockedCacheEnabled;  // the locked cache is enabled

extern "C" {
void fastCastInitOnce(int, int);
void platformInit();
void platformShutDown();
}

#endif
