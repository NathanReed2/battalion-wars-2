#ifndef GAME_SREVIVESPOT_H
#define GAME_SREVIVESPOT_H

#include "game/sVector3.h"

// Where ReviveDeadUnit puts the unit back (a stack object); cStrategicInstallation::reviveUnit takes it too.
struct sReviveSpot {
  sVector3 mPosition;
  f32 mHeading;                                 // radians
};

#endif
