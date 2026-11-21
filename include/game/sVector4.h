// Four floats, the position type of the effect objects (the reflection system names it sVector4).
#ifndef GAME_SVECTOR4_H
#define GAME_SVECTOR4_H

#include "game/gtypes.h"

struct sVector4 {
    sVector4() {}
    sVector4(f32 px, f32 py, f32 pz, f32 pw) : x(px), y(py), z(pz), w(pw) {}
    sVector4(f32 value);  // every lane value, out of line

    // the reads inside an inline: not shared with a caller's read of the same member
    f32 getX() const { return x; }
    f32 getY() const { return y; }
    f32 getZ() const { return z; }

  f32 x;
  f32 y;
  f32 z;
  f32 w;
};

// the constructor's out-of-line copy, called where it is not inlined; spelt as its symbol, since C++ cannot call a
// constructor
extern "C" void __ct__8sVector4Fv(sVector4* v);

extern sVector4 gOrigin;
extern sVector4 gAxisY;

// Difference of two positions; w is the first operand's.
inline sVector4 operator-(const sVector4& a, const sVector4& b) {
    return sVector4(a.x - b.x, a.y - b.y, a.z - b.z, a.w);
}

// Squared length of xyz; the vector is passed by value.
inline f32 lengthSquared(sVector4 v) {
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

#endif
