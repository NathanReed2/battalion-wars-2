// The frame a particle's position is relative to: a translation, the
// rotation rows, and the segment array of the trail nodes.
#ifndef GAME_STEQUILAFRAME_H
#define GAME_STEQUILAFRAME_H

#include "game/gtypes.h"
#include "game/sVector4.h"

struct sTequilaParticle;
// Where the frame was, and the position drawn between that and mTranslation
struct sTequilaMotion {
  f32 mPrevious[4];            // mPrevious[2] == 10000 when there is none
  f32 mRows[3][4];             // a second copy of the rotation, the identity at birth
  f32 mRender[4];
};
struct sTequilaFrame {
  sVector4 mTranslation;
  sVector4 mRow[3];            // the rotation, one row per 0x10
    union {
        u8 mMotionBytes[0x50];
        sTequilaMotion mMotion;
    };
  u8* mpSegments;              // mCount entries of 0x20 bytes
  s32 mCount;
  u8 mPosition[0x10];
    union {
        void* mpRotationSet;
        s32 mRotationSet;               // 1 once the rotation rows were written
    };
  s32 mUsers;                  // 1 while in use
  sTequilaParticle* mpChild;
  f32 mTimeStamp;                  // -1 while unset (tequilaFrameSetTranslation)
  sTequilaFrame* mpNextListed;   // the list link
  u16 mStopRequest;
  u16 mFlags;
  f32 mIntensity[4];           // by channel number, 1.0 at birth
};

#endif
