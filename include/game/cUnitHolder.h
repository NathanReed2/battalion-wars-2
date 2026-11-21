// What a unit's holder query returns.
#ifndef GAME_CUNITHOLDER_H
#define GAME_CUNITHOLDER_H

#include "game/gtypes.h"

class cUnit;

class cUnitHolder {
public:
  u8 pad_00[0x90];
  cUnit* mCapturePoint;
  u8 pad_94[0x10];
  s32 mArmy;                       // cCapturePoint::getEffectiveArmy returns it as the point's army
  s32 mType;                      // hudDrawTargetMarker: 0 to 6 draw the holder's marker (hudDrawHolderTargetMarker)
};

#endif
