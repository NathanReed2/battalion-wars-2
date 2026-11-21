// Vector operations over the kuju_ps.h helpers.
#ifndef GAME_VEC_OPS_H
#define GAME_VEC_OPS_H

#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/kuju_ps.h"

// |x| as a float (__fabsf)
inline f32 absf(f32 x) {
    return __fabsf(x);
}

// v * s, all four
inline sVector4 scaled(const sVector4& v, f32 s) {
    return psScale4(v, s);
}

// v *= s, all four, in place
inline void scaleInPlace(sVector4* v, f32 s) {
    psScaleVec4(v, v, s);
}

// out = v * s, all four
inline void scaleVec(sVector4* out, const sVector4* v, f32 k) {
    psScaleVec4(out, v, k);
}

// 16-byte copy as two float pairs
inline void copyVector(void* dst, const void* src) {
    psCopyVec4(dst, src);
}

// the vector assignment: the value copied by pairs
inline void assign(sVector4& dst, const sVector4& src) {
    psCopyVec4(&dst, &src);
}

inline void assignVec4(sVector4* dst, const sVector4& src) {
    psCopyVec4(dst, &src);
}

// the whole 4 x 4 matrix copied by pairs
inline void copyMatrix(void* dst, const void* src) {
    psCopyMtx44(dst, src);
}

// d.xyz = a.xyz + b.xyz
inline void sumVec3(void* d, const void* a, const void* b) {
    psAddVec3(d, a, b);
}

// a.xyz += b.xyz, a.w kept
inline void addVec3To(sVector4* a, const sVector4& b) {
    psAddVec3ToA(a, &b);
}

// d.xyz = v turned by m's rows, d.w = v.w
inline void turnByRows(void* d, const void* v, const void* m) {
    psXformDir(d, v, m);
}

// d.xyz = v turned by m's rows, d.w = v.w (w written after)
inline void turnDirection(void* d, const void* v, const void* m) {
    psXformDirWAfter(d, v, m);
}

// The inverse of a rigid matrix of four rows: the rotation transposed (w 0), the translation turned back and negated
// (w copied)
inline void invertRigid(sVector4* inverse, const sVector4* m) {
    inverse[0].x = m[0].x;
    inverse[0].y = m[1].x;
    inverse[0].z = m[2].x;
    inverse[0].w = 0.0f;
    inverse[1].x = m[0].y;
    inverse[1].y = m[1].y;
    inverse[1].z = m[2].y;
    inverse[1].w = 0.0f;
    inverse[2].x = m[0].z;
    inverse[2].y = m[1].z;
    inverse[2].z = m[2].z;
    inverse[2].w = 0.0f;
    psXformDirWAfterHigh(&inverse[3], &m[3], inverse);
    inverse[3].x = -inverse[3].x;
    inverse[3].y = -inverse[3].y;
    inverse[3].z = -inverse[3].z;
}

// invertRigid with the translation's address named before the turn
inline void invertRigidCut(sVector4* inverse, const sVector4* m) {
    inverse[0].x = m[0].x;
    inverse[0].y = m[1].x;
    inverse[0].z = m[2].x;
    inverse[0].w = 0.0f;
    inverse[1].x = m[0].y;
    inverse[1].y = m[1].y;
    inverse[1].z = m[2].y;
    inverse[1].w = 0.0f;
    inverse[2].x = m[0].z;
    inverse[2].y = m[1].z;
    inverse[2].z = m[2].z;
    inverse[2].w = 0.0f;
    const sVector4* translation = &m[3];
    psCutPad(translation);
    psXformDirWAfterHigh(&inverse[3], translation, inverse);
    inverse[3].x = -inverse[3].x;
    inverse[3].y = -inverse[3].y;
    inverse[3].z = -inverse[3].z;
}

// inverse = the inverse of the rigid matrix m (invertRigid)
inline void rigidInverse(sVector4* inverse, const sVector4* m) {
    invertRigid(inverse, m);
}

// |a - b|^2 over xyz
inline f32 distanceSq(const sVector4* a, const sVector4* b) {
    return psDistSq3(a, b);
}

// v.x * v.x + v.z * v.z: the squared length on the ground plane
inline f32 lengthSqXZ(const sVector4& v) {
    return v.x * v.x + v.z * v.z;
}

// v turned about y by the angle of s / c
inline void turnXZ(sVector4& v, f32 s, f32 c) {
    f32 x = v.x;
    f32 z = v.z;
    v.z = c * z - s * x;
    v.x = s * z + c * x;
}

// v.xyz divided by a length, 0 when the length is 1e-6 or less; w kept
inline void divideByLength(sVector4& v, f32 length) {
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
        v.z *= scale;
    } else {
        v.x = v.y = v.z = 0.0f;
    }
}

// x clamped to lo .. hi by the differences (hi - x, then r - lo), each select an if on r
inline f32 clampByOd(f32 x, f32 lo, f32 hi) {
    f32 r;
    f32 d = hi - x;
    if (d >= 0.0f) {
        r = x;
    } else {
        r = hi;
    }
    d = r - lo;
    if (d < 0.0f) {
        r = lo;
    }
    return r;
}

// x clamped to 0 .. 1 (clampByOd)
inline f32 unitClamp(f32 x) {
    return clampByOd(x, 0.0f, 1.0f);
}

#endif
