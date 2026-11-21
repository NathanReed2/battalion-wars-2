// The SDK's vector products as inlines, one definition for every PhysX unit (NxMatInline.h includes this).
// Each by-value operator is written as the SDK writes it: a named temp, then the member that fills it.
#ifndef PHYSX_NXVECOPS_H
#define PHYSX_NXVECOPS_H

#include "physx/NxBounds3.h"
#include "physx/NxCapsule.h"
#include "physx/NxMat33.h"
#include "physx/NxMat34.h"
#include "physx/NxSegment.h"
#include "physx/NxVec3.h"

// v * s by value
inline NxVec3 nxVecScaled(const NxVec3& v, f32 s)
{
    return NxVec3(v.x * s, v.y * s, v.z * s);
}

// s * v by value (the SDK's global scalar * vector)
inline NxVec3 nxScaledBy(f32 s, const NxVec3& v)
{
    return NxVec3(s * v.x, s * v.y, s * v.z);
}

// -v by value (the SDK's NxVec3 unary operator-)
inline NxVec3 nxVecNeg(const NxVec3& v)
{
    return NxVec3(-v.x, -v.y, -v.z);
}

// a . b (the SDK's NxVec3::dot)
inline f32 nxDot(const NxVec3& a, const NxVec3& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// |v|^2 (the SDK's NxVec3::magnitudeSquared)
inline f32 nxMagSq(const NxVec3& v)
{
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

// a - b by value
inline NxVec3 nxVecMinus(const NxVec3& a, const NxVec3& b)
{
    return NxVec3(a.x - b.x, a.y - b.y, a.z - b.z);
}

// a + b by value
inline NxVec3 nxVecPlus(const NxVec3& a, const NxVec3& b)
{
    return NxVec3(a.x + b.x, a.y + b.y, a.z + b.z);
}

// NxVec3::cross(left, right): the components into locals first (left or right may be self)
inline void nxCrossInto(NxVec3& self, const NxVec3& left, const NxVec3& right)
{
    f32 a = (left.y * right.z) - (left.z * right.y);
    f32 b = (left.z * right.x) - (left.x * right.z);
    f32 c = (left.x * right.y) - (left.y * right.x);
    self.x = a;
    self.y = b;
    self.z = c;
}

// left ^ right by value (the SDK's NxVec3::operator^)
inline NxVec3 nxCross(const NxVec3& left, const NxVec3& right)
{
    NxVec3 temp;
    nxCrossInto(temp, left, right);
    return temp;
}

inline void NxMat33::multiply(const NxVec3& src, NxVec3& dst) const
{
    f32 x = m[0][0] * src.x + m[0][1] * src.y + m[0][2] * src.z;
    f32 y = m[1][0] * src.x + m[1][1] * src.y + m[1][2] * src.z;
    f32 z = m[2][0] * src.x + m[2][1] * src.y + m[2][2] * src.z;
    dst.x = x;
    dst.y = y;
    dst.z = z;
}

// m * v by value
inline NxVec3 nxMatTimes(const NxMat33& m, const NxVec3& v)
{
    NxVec3 r;
    m.multiply(v, r);
    return r;
}

// dst = M * src + t (the SDK's NxMat34::multiply(src, dst))
inline void NxMat34::multiply(const NxVec3& src, NxVec3& dst) const
{
    dst = nxVecPlus(nxMatTimes(rotation, src), translation);
}

// m * src by value (the SDK's NxMat34 operator*: a named destination, then multiply: two levels)
inline NxVec3 nxMat34Times(const NxMat34& m, const NxVec3& src)
{
    NxVec3 dest;
    m.multiply(src, dest);
    return dest;
}

// the SDK's NxBounds3::setCenterExtents: c - e and c + e by value
inline void NxBounds3::setCenterExtents(const NxVec3& center, const NxVec3& extents)
{
    min = nxVecMinus(center, extents);
    max = nxVecPlus(center, extents);
}

// end - start by value (the SDK's NxSegment::computeDirection())
inline NxVec3 NxSegment::computeDirection() const
{
    return nxVecMinus(end, start);
}

// dir = end - start (the SDK's NxSegment::computeDirection(NxVec3&), NxCapsule's base)
inline void NxCapsule::computeDirection(NxVec3& dir) const
{
    dir = nxVecMinus(end, start);
}

#endif
