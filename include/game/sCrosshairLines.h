// The crosshair lines of the map view (sMapView), built from a position.
#ifndef GAME_SCROSSHAIRLINES_H
#define GAME_SCROSSHAIRLINES_H

#include "game/gtypes.h"
#include "game/net/sVec2.h"
#include "game/sShort2.h"

struct sCrosshairLines {
    sCrosshairLines();                               // hidden

  sVec2 mPos;
  s16 mOffsetX;
  s16 mOffsetY;
  sShort2 mFrom;
  sShort2 mTo;
  int mGapX;
  int mGapY;
  u8 mVisible;                         // the lines are drawn while set
};

#endif
