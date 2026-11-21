// The turn-rate controller of cUnitGroupSelector, called by the movement controllers.
#ifndef GAME_TURN_RATE_H
#define GAME_TURN_RATE_H

#include "game/gtypes.h"

extern "C" f32 turnRateStep(f32 error, f32 rate, f32 accel, f32 maxRate, int snap);

#endif
