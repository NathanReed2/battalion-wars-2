// The hit-response curves for one kind of unit that is hit (hitRespondDefault, unitSteering).
#ifndef GAME_SHITRESPONSE_H
#define GAME_SHITRESPONSE_H

#include "game/sSteerCurve.h"

struct sHitResponse {
  sSteerCurve mPush;           // how hard the unit is pushed off along the normal
  sSteerCurve mSide;           // how hard it is steered sideways round it
};

#endif
