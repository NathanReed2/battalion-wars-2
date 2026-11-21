// What a behaviour acts on: an object (or a
// position when there is none), optionally at an offset.
// The functions set it up empty, fill it with the object, an offset and a radius (cDeathOrder's constructor
// passes its target, 0.0f and gOrigin), sets a plain position, follows an object at the stored offset.
#ifndef GAME_NET_STARGETREF_H
#define GAME_NET_STARGETREF_H

#include "game/gtypes.h"
#include "game/sVector4.h"

class cReflect;

struct sTargetRef {
  u8 mSet;                         // 1 once filled, 0 when cleared
  u8 pad_01[3];
  cReflect* mpObject;
  sVector4 mOffset;                // target position when mpObject is null
  u8 mHasOffset;                   // 0 when the offset equals gOrigin
  u8 pad_19[3];
  f32 mReachRadius;                      // the radius argument, or 0
  f32 mRadius;                     // the radius; sendOrderTo reads it back as the order's scale

    f32 radius() const { return mRadius; }
};

extern "C" {
sTargetRef* targetRefInit(sTargetRef*);
void targetRefSetObject(sTargetRef*, cReflect* object, f32 radius, const sVector4* offset);
void targetRefSetPosition(sTargetRef*, const sVector4*, f32);
void targetRefClear(sTargetRef*);
void targetRefSetPositionKeepRadius(sTargetRef*, const sVector4*);
void targetRefSetPositionToObject(sTargetRef*);
void targetRefSetObjectKeepRadius(sTargetRef*, cReflect*);
const sVector4* targetRefGetPosition(const sTargetRef*);
}

#endif
