// The functions of scriptBindings.cpp that other files call.
#ifndef GAME_SCRIPTBINDINGS_H
#define GAME_SCRIPTBINDINGS_H

#include "game/gtypes.h"

class cViewer;

void showOutOfBoundsMessage(int player);

void setGlobeView(const cViewer* camera);

extern u8 gShowTimer;  // non-zero while the clock offset can be set
void setTimer(f32 seconds);

f32 timerRemaining(int localClock);

#endif
