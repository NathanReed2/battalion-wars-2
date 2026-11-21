// The screen rectangle cSprite::draw reports.
#ifndef GAME_SSPRITEBOUNDS_H
#define GAME_SSPRITEBOUNDS_H

#include "game/gtypes.h"
#include "game/net/sVec2.h"

struct sSpriteBounds {
  u8 mValid;                   // set to 1 by draw
  sVec2 mMin;
  sVec2 mMax;
};

#endif
