// The hit-response tunables of a handler: one pair of curves per kind of unit that is hit (hitGetTuning, unitSteering).
#ifndef GAME_SHITTUNING_H
#define GAME_SHITTUNING_H

#include "game/sHitResponse.h"

struct sHitTuning {
  sHitResponse mUnit;
  sHitResponse mCharacter;
  sHitResponse mWaterVehicle;
};

#endif
