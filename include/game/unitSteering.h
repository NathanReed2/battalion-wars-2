// The functions of unitSteering.cpp that other files call.
#ifndef GAME_UNITSTEERING_H
#define GAME_UNITSTEERING_H

#include "game/gtypes.h"

struct sHitTuning;
struct sSteerState;
struct sVector4;

sHitTuning* hitGetTuning(int index);
void hitInitTunings();
void steerAround(sSteerState* state, const sVector4* direction, f32 amount);

extern "C" {
void steerDebugDrawPushes(sSteerState*);
}

#endif
