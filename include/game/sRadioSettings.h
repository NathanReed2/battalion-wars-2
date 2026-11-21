// The radio settings of one player.
#ifndef GAME_SRADIOSETTINGS_H
#define GAME_SRADIOSETTINGS_H

#include "game/sRadioKind.h"

class cSample;

struct sRadioSettings {
  sRadioKind mKinds[8];
  cSample** mLines[8];     // per kind, the samples of its variants
};

#endif
