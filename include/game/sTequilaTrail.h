// What a trail node keeps in its particles' user data: a count of live segments and the segments
#ifndef GAME_STEQUILATRAIL_H
#define GAME_STEQUILATRAIL_H

#include "game/gtypes.h"
#include "game/sTequilaParticle.h"

struct sTequilaTrailSegment {
  sVector4 mPosition;
  sVector4 mSide;             // the optional side vector, used by the draw instead of the cross of the trail and the view
  sVector4 mDrift;             // moved by every step: the jitter times the node's mfDisperseRate
  f32 mfSize;                  // the size (the particle's value); 0.2 at allocation
  s32 mActive;
  s32 mHasSide;                  // 1 when it got the optional side vector
  u8 pad_3C[4];
};

struct sTequilaTrailData {
  s32 mCount;
  sTequilaTrailSegment mSegments[1];
};

// the segments of a particle's trail, none without a particle or data
inline sTequilaTrailSegment* trailSegments(sTequilaParticle* particle) {
    sTequilaTrailData* data;
    if (!particle || !(data = (sTequilaTrailData*)particle->mpUserData)) {
        return 0;
    }
    return data->mSegments;
}

#endif
