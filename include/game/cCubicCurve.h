// Cubic curve between two keys: Hermite end conditions turned into polynomial coefficients.
#ifndef GAME_CCUBICCURVE_H
#define GAME_CCUBICCURVE_H

#include "game/sVector4.h"

// Empty base: its constructor is called, not inlined, by cCubicCurve's
class cCurveBase {
public:
    cCurveBase();
};

class cCubicCurve : public cCurveBase {
public:
    cCubicCurve();
    void setBezier(const sVector4&, const sVector4&, const sVector4&, const sVector4&);
    sVector4 position(f32) const;
    sVector4 velocity(f32) const;                                                       // derivative
    sVector4 acceleration(f32) const;                                                   // second derivative
    void fit(f32, f32, const sVector4&, const sVector4&, const sVector4&, const sVector4&);
    sVector4 positionAt(f32) const;                                                     // by time
    sVector4 velocityAt(f32) const;                                                     // by time
    sVector4 accelerationAt(f32) const;                                                 // by time

    // polynomial a t^3 + b t^2 + c t + d
  sVector4 mCubic;
  sVector4 mQuadratic;
  sVector4 mLinear;
  sVector4 mOrigin;
    // straight-line fallback
  sVector4 mStart;
  f32 mStartTime;
  u8 pad_54[4];
  sVector4 mEnd;
  f32 mEndTime;
  u8 pad_6C[4];
  sVector4 mVelocity;
  int mMode;                  // 0 straight line, 1 cubic
  f32 mTime;                  // first key's time
  f32 mDuration;
  f32 mSpeedScale;
};

extern "C" {
f32 randomFloatBelow(f32 limit);
u32 randomU32Below(u32 limit);
u8 randomByteBelow(u8 limit);
void randomTableFill(s16 count);
u16 randomU16Below(u16 limit);
}

#endif
