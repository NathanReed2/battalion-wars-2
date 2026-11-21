// The query record of the world query callback (built on the stack and passed to the world query with
// the callback): who the query is for, what it must not hit, how far it reaches and where the hit lands.
// The same record as sObstructionQuery (cWorldObject, cAttackOrder).
#ifndef GAME_SWORLDQUERYRECORD_H
#define GAME_SWORLDQUERYRECORD_H

#include "game/sVector4.h"

class cOrderUnit;

struct sWorldQueryRecord {
    // Every member set, as sObstructionQuery's.
    sWorldQueryRecord()
        : mpHit(0), mpIgnoreA(0), mpIgnoreB(0), mpSearcher(0), mRange(1000000.0f), mpFrom(0), mpScratch(0), mHitPoint(gOrigin),
          mFlag(0) {}

  cOrderUnit* mpHit;            // the nearest object hit (0 for none)
  cOrderUnit* mpIgnoreA;
  cOrderUnit* mpIgnoreB;
  cOrderUnit* mpSearcher;
  f32 mRange;
  const sVector4* mpFrom;
  void* mpScratch;
  u8 pad_1C[4];
  sVector4 mHitPoint;
  bool mFlag;
};

#endif
