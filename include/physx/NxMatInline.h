// The SDK's inline NxMat33 / NxMat34 members (declared in NxMat33.h / NxMat34.h). An inline expands only after
// its definition, so a unit includes this file where it starts to use them.
#ifndef PHYSX_NXMATINLINE_H
#define PHYSX_NXMATINLINE_H

#include "physx/NxMat33.h"
#include "physx/NxMat34.h"
#include "physx/NxVecOps.h"

inline void NxMat33::id()
{
    m[0][0] = 1.0f;
    m[0][1] = 0.0f;
    m[0][2] = 0.0f;
    m[1][0] = 0.0f;
    m[1][1] = 1.0f;
    m[1][2] = 0.0f;
    m[2][0] = 0.0f;
    m[2][1] = 0.0f;
    m[2][2] = 1.0f;
}

inline void NxMat33::zero()
{
    m[0][0] = 0.0f;
    m[0][1] = 0.0f;
    m[0][2] = 0.0f;
    m[1][0] = 0.0f;
    m[1][1] = 0.0f;
    m[1][2] = 0.0f;
    m[2][0] = 0.0f;
    m[2][1] = 0.0f;
    m[2][2] = 0.0f;
}

inline void NxMat33::setColumn(int col, const NxVec3& v)
{
    m[0][col] = v.x;
    m[1][col] = v.y;
    m[2][col] = v.z;
}

inline const NxMat33& NxMat33::operator+=(const NxMat33& s)
{
    m[0][0] += s.m[0][0];
    m[0][1] += s.m[0][1];
    m[0][2] += s.m[0][2];
    m[1][0] += s.m[1][0];
    m[1][1] += s.m[1][1];
    m[1][2] += s.m[1][2];
    m[2][0] += s.m[2][0];
    m[2][1] += s.m[2][1];
    m[2][2] += s.m[2][2];
    return *this;
}

inline NxMat33::NxMat33(NxMatrixType type)
{
    switch (type) {
    case NX_ZERO_MATRIX:
        zero();
        break;
    case NX_IDENTITY_MATRIX:
        id();
        break;
    }
}

inline void NxMat33::setTransposed(const NxMat33& other)
{
    if (&other != this) {
        m[0][0] = other.m[0][0];
        m[0][1] = other.m[1][0];
        m[0][2] = other.m[2][0];
        m[1][0] = other.m[0][1];
        m[1][1] = other.m[1][1];
        m[1][2] = other.m[2][1];
        m[2][0] = other.m[0][2];
        m[2][1] = other.m[1][2];
        m[2][2] = other.m[2][2];
    } else {
        f32 t = m[1][0];
        m[1][0] = other.m[0][1];
        m[0][1] = t;
        t = m[2][0];
        m[2][0] = other.m[0][2];
        m[0][2] = t;
        t = m[2][1];
        m[2][1] = other.m[1][2];
        m[1][2] = t;
    }
}

inline void NxMat33::multiplyByTranspose(const NxVec3& src, NxVec3& dst) const
{
    f32 x = m[0][0] * src.x + m[1][0] * src.y + m[2][0] * src.z;
    f32 y = m[0][1] * src.x + m[1][1] * src.y + m[2][1] * src.z;
    f32 z = m[0][2] * src.x + m[1][2] * src.y + m[2][2] * src.z;
    dst.x = x;
    dst.y = y;
    dst.z = z;
}

// transpose(m) * v by value (the SDK's NxMat33 operator%: a named destination, then multiplyByTranspose)
inline NxVec3 nxMatTransposeTimes(const NxMat33& m, const NxVec3& v)
{
    NxVec3 dest;
    m.multiplyByTranspose(v, dest);
    return dest;
}

inline void NxMat33::multiply(const NxMat33& left, const NxMat33& right)
{
    f32 a00 = left.m[0][0] * right.m[0][0] + left.m[0][1] * right.m[1][0] + left.m[0][2] * right.m[2][0];
    f32 a01 = left.m[0][0] * right.m[0][1] + left.m[0][1] * right.m[1][1] + left.m[0][2] * right.m[2][1];
    f32 a02 = left.m[0][0] * right.m[0][2] + left.m[0][1] * right.m[1][2] + left.m[0][2] * right.m[2][2];
    f32 a10 = left.m[1][0] * right.m[0][0] + left.m[1][1] * right.m[1][0] + left.m[1][2] * right.m[2][0];
    f32 a11 = left.m[1][0] * right.m[0][1] + left.m[1][1] * right.m[1][1] + left.m[1][2] * right.m[2][1];
    f32 a12 = left.m[1][0] * right.m[0][2] + left.m[1][1] * right.m[1][2] + left.m[1][2] * right.m[2][2];
    f32 a20 = left.m[2][0] * right.m[0][0] + left.m[2][1] * right.m[1][0] + left.m[2][2] * right.m[2][0];
    f32 a21 = left.m[2][0] * right.m[0][1] + left.m[2][1] * right.m[1][1] + left.m[2][2] * right.m[2][1];
    f32 a22 = left.m[2][0] * right.m[0][2] + left.m[2][1] * right.m[1][2] + left.m[2][2] * right.m[2][2];
    m[0][0] = a00;
    m[0][1] = a01;
    m[0][2] = a02;
    m[1][0] = a10;
    m[1][1] = a11;
    m[1][2] = a12;
    m[2][0] = a20;
    m[2][1] = a21;
    m[2][2] = a22;
}

// transpose(left) * right
inline void NxMat33::multiplyTransposeLeft(const NxMat33& left, const NxMat33& right)
{
    f32 a00 = left.m[0][0] * right.m[0][0] + left.m[1][0] * right.m[1][0] + left.m[2][0] * right.m[2][0];
    f32 a01 = left.m[0][0] * right.m[0][1] + left.m[1][0] * right.m[1][1] + left.m[2][0] * right.m[2][1];
    f32 a02 = left.m[0][0] * right.m[0][2] + left.m[1][0] * right.m[1][2] + left.m[2][0] * right.m[2][2];
    f32 a10 = left.m[0][1] * right.m[0][0] + left.m[1][1] * right.m[1][0] + left.m[2][1] * right.m[2][0];
    f32 a11 = left.m[0][1] * right.m[0][1] + left.m[1][1] * right.m[1][1] + left.m[2][1] * right.m[2][1];
    f32 a12 = left.m[0][1] * right.m[0][2] + left.m[1][1] * right.m[1][2] + left.m[2][1] * right.m[2][2];
    f32 a20 = left.m[0][2] * right.m[0][0] + left.m[1][2] * right.m[1][0] + left.m[2][2] * right.m[2][0];
    f32 a21 = left.m[0][2] * right.m[0][1] + left.m[1][2] * right.m[1][1] + left.m[2][2] * right.m[2][1];
    f32 a22 = left.m[0][2] * right.m[0][2] + left.m[1][2] * right.m[1][2] + left.m[2][2] * right.m[2][2];
    m[0][0] = a00;
    m[0][1] = a01;
    m[0][2] = a02;
    m[1][0] = a10;
    m[1][1] = a11;
    m[1][2] = a12;
    m[2][0] = a20;
    m[2][1] = a21;
    m[2][2] = a22;
}

// left * transpose(right)
inline void NxMat33::multiplyTransposeRight(const NxMat33& left, const NxMat33& right)
{
    f32 a00 = left.m[0][0] * right.m[0][0] + left.m[0][1] * right.m[0][1] + left.m[0][2] * right.m[0][2];
    f32 a01 = left.m[0][0] * right.m[1][0] + left.m[0][1] * right.m[1][1] + left.m[0][2] * right.m[1][2];
    f32 a02 = left.m[0][0] * right.m[2][0] + left.m[0][1] * right.m[2][1] + left.m[0][2] * right.m[2][2];
    f32 a10 = left.m[1][0] * right.m[0][0] + left.m[1][1] * right.m[0][1] + left.m[1][2] * right.m[0][2];
    f32 a11 = left.m[1][0] * right.m[1][0] + left.m[1][1] * right.m[1][1] + left.m[1][2] * right.m[1][2];
    f32 a12 = left.m[1][0] * right.m[2][0] + left.m[1][1] * right.m[2][1] + left.m[1][2] * right.m[2][2];
    f32 a20 = left.m[2][0] * right.m[0][0] + left.m[2][1] * right.m[0][1] + left.m[2][2] * right.m[0][2];
    f32 a21 = left.m[2][0] * right.m[1][0] + left.m[2][1] * right.m[1][1] + left.m[2][2] * right.m[1][2];
    f32 a22 = left.m[2][0] * right.m[2][0] + left.m[2][1] * right.m[2][1] + left.m[2][2] * right.m[2][2];
    m[0][0] = a00;
    m[0][1] = a01;
    m[0][2] = a02;
    m[1][0] = a10;
    m[1][1] = a11;
    m[1][2] = a12;
    m[2][0] = a20;
    m[2][1] = a21;
    m[2][2] = a22;
}

inline NxMat34::NxMat34(bool init)
{
    if (init) {
        translation.z = 0.0f;
        translation.y = 0.0f;
        translation.x = 0.0f;
        rotation.id();
    }
}

// The transpose written out (the alias test dest first), then M * (t * -1)
inline bool NxMat34::getInverseRT(NxMat34& dest) const
{
    NxMat33& r = dest.rotation;
    const NxMat33& o = rotation;
    if (&r != &o) {
        r.m[0][0] = o.m[0][0];
        r.m[0][1] = o.m[1][0];
        r.m[0][2] = o.m[2][0];
        r.m[1][0] = o.m[0][1];
        r.m[1][1] = o.m[1][1];
        r.m[1][2] = o.m[2][1];
        r.m[2][0] = o.m[0][2];
        r.m[2][1] = o.m[1][2];
        r.m[2][2] = o.m[2][2];
    } else {
        f32 t = r.m[1][0];
        r.m[1][0] = o.m[0][1];
        r.m[0][1] = t;
        t = r.m[2][0];
        r.m[2][0] = o.m[0][2];
        r.m[0][2] = t;
        t = r.m[2][1];
        r.m[2][1] = o.m[1][2];
        r.m[1][2] = t;
    }
    r.multiply(translation * -1.0f, dest.translation);
    return true;
}

// The SDK's: t = left.M * right.t + left.t, then M = left.M * right.M
inline void NxMat34::multiply(const NxMat34& left, const NxMat34& right)
{
    translation = nxVecPlus(nxMatTimes(left.rotation, right.translation), left.translation);
    rotation.multiply(left.rotation, right.rotation);
}

// M = left.M * right.M^T, t = left.t - M * right.t
inline void NxMat34::multiplyInverseRTRight(const NxMat34& left, const NxMat34& right)
{
    rotation.multiplyTransposeRight(left.rotation, right.rotation);
    translation = nxVecMinus(left.translation, nxMatTimes(rotation, right.translation));
}

// the SDK's: M.multiplyByTranspose(src - t, dst); the difference is the inline's own temporary
inline void NxMat34::multiplyByInverseRT(const NxVec3& src, NxVec3& dst) const
{
    rotation.multiplyByTranspose(src - translation, dst);
}

inline NxVec3 NxMat34::transform(const NxVec3& v) const
{
    NxVec3 r(rotation.m[0][0] * v.x + rotation.m[0][1] * v.y + rotation.m[0][2] * v.z,
             rotation.m[1][0] * v.x + rotation.m[1][1] * v.y + rotation.m[1][2] * v.z,
             rotation.m[2][0] * v.x + rotation.m[2][1] * v.y + rotation.m[2][2] * v.z);
    return NxVec3(r.x + translation.x, r.y + translation.y, r.z + translation.z);
}

// The SDK's NxMat34::multiplyInverseRTLeft: t = left.M % (right.t - left.t), then M = left.M^T right.M
inline void nxMultiplyInverseRTLeft(NxMat34& result, const NxMat34& left, const NxMat34& right)
{
    result.translation = nxMatTransposeTimes(left.rotation, nxVecMinus(right.translation, left.translation));
    result.rotation.multiplyTransposeLeft(left.rotation, right.rotation);
}

#endif
