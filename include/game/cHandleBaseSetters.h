// The functions of cHandleBaseSetters.cpp that other files call.
#ifndef GAME_CHANDLEBASESETTERS_H
#define GAME_CHANDLEBASESETTERS_H

#include "game/gtypes.h"

class cHandleBase;
struct sVector4;

extern "C" {
void effectHandleSetOrientation(cHandleBase* handle, const sVector4* rows);  // tail call of: copies the rotation rows (mRight, mUp, mForward) into the effect
void effectHandleSetPositionXyz(cHandleBase* handle, const sVector4* position);
}

#endif
