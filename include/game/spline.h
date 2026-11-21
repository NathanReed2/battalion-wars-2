// The functions of spline.cpp that other files call.
#ifndef GAME_SPLINE_H
#define GAME_SPLINE_H

#include "game/gtypes.h"

struct sVector4;

extern "C" {
void splineShiftPoints(sVector4* points, const sVector4* next);
}

#endif
