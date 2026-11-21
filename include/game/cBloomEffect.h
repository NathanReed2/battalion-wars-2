// The functions of cBloomEffect.cpp that other files call.
#ifndef GAME_CBLOOMEFFECT_H
#define GAME_CBLOOMEFFECT_H

#include "game/gtypes.h"

class cViewer;

extern "C" {
void bloomBuildBrightnessRamp(u8 threshold, u8 smoothness);
void bloomBuildRampFromRenderParams();
void bloomDraw(cViewer* view);
}

#endif
