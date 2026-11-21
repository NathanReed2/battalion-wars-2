// A query for the units around a unit (the unit fills the lists).
// Four lists, each a caller-provided array with its capacity and the count the query found; the unit's own values
// set the three floats; the position is the unit's unless the caller gives one.
#ifndef GAME_SUNITSCANQUERY_H
#define GAME_SUNITSCANQUERY_H

#include "game/gtypes.h"
#include "game/sVector4.h"

class cUnit;

struct sUnitScanQuery {
  cUnit* mpUnit;
  u8 pad_04[4];
  sVector4 mPosition;              // the given position, else the unit's
  sVector4 mFacing;                 // gOrigin
  f32 mSightRange;
  f32 mSightCone;
  f32 mHearingRange;
  cUnit** mpListA;
  cUnit** mpListB;
  cUnit** mpListC;
  cUnit** mpListD;
  u32 mCountA;
  u32 mCountB;
  u32 mCountC;
  u32 mCountD;
  u32 mCapacityA;
  u32 mCapacityB;
  u32 mCapacityC;
  u32 mCapacityD;
  u32 mFlags;
  u8 mbIgnoreCone;                       // sets it to 1 before the query runs
  u8 pad_69[3];
  u32 mFoundFlags;                      // never written
};

extern "C" sUnitScanQuery* nearbyUnitQueryInit(sUnitScanQuery* query, cUnit* unit, const sVector4* position, cUnit** listA, u32 capacityA,
                                     cUnit** listB, u32 capacityB, cUnit** listC, u32 capacityC, cUnit** listD, u32 capacityD, u32 flags);

#endif
