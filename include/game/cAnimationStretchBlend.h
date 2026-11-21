// The functions of cAnimationStretchBlend.cpp that other files call.
#ifndef GAME_CANIMATIONSTRETCHBLEND_H
#define GAME_CANIMATIONSTRETCHBLEND_H

#include "game/gtypes.h"

class sKeyTimes;

class cAnimationStretchBlend;
struct sLight;

extern "C" {
void animationStretchBlendCreateFreelist(u32 count);
void animationStretchBlendDestroyFreelist();
void animationStretchBlendInit(cAnimationStretchBlend* node, f32 duration, f32 phase, f32 maxTime, f32 stretch, int animId, u32 flags);
void lightLoadToGX(sLight* light, int index);
void lightCalcViewDirection(sLight* light, f32* out);
void lightInitUnattenuated(sLight* light);
void lightMarkPositionDirty(sLight* light);
sKeyTimes* keySetCreateFromData(const u8* __restrict source);
}

#endif
