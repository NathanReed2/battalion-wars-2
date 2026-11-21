// The SDK's NxQuat / NxMat33 conversions and NxQuat members as inlines, one definition for every PhysX unit.
#ifndef PHYSX_NXQUATOPS_H
#define PHYSX_NXQUATOPS_H

#include "physx/NxMat33.h"
#include "physx/NxQuat.h"
#include "physx/NxVecOps.h"
#include "physx/px_libc.h"

// NxMat33::toQuat: the unit quaternion of a rotation, from the trace, else from its largest diagonal element
inline void nxMatToQuat(NxQuat& q, const NxMat33& m)
{
    f32 trace = m.m[0][0] + m.m[1][1] + m.m[2][2];
    if (trace >= 0.0f) {
        f32 s = PxFastSqrt(trace + 1.0f);
        q.w = 0.5f * s;
        s = 0.5f / s;
        q.x = (m.m[2][1] - m.m[1][2]) * s;
        q.y = (m.m[0][2] - m.m[2][0]) * s;
        q.z = (m.m[1][0] - m.m[0][1]) * s;
    } else {
        int i = 0;
        if (m.m[1][1] > m.m[0][0]) {
            i = 1;
        }
        if (m.m[2][2] > m.m[i][i]) {
            i = 2;
        }
        switch (i) {
        case 0: {
            f32 s = PxFastSqrt(m.m[0][0] - (m.m[1][1] + m.m[2][2]) + 1.0f);
            q.x = 0.5f * s;
            s = 0.5f / s;
            q.y = (m.m[0][1] + m.m[1][0]) * s;
            q.z = (m.m[2][0] + m.m[0][2]) * s;
            q.w = (m.m[2][1] - m.m[1][2]) * s;
            break;
        }
        case 1: {
            f32 s = PxFastSqrt(m.m[1][1] - (m.m[2][2] + m.m[0][0]) + 1.0f);
            q.y = 0.5f * s;
            s = 0.5f / s;
            q.z = (m.m[1][2] + m.m[2][1]) * s;
            q.x = (m.m[0][1] + m.m[1][0]) * s;
            q.w = (m.m[0][2] - m.m[2][0]) * s;
            break;
        }
        case 2: {
            f32 s = PxFastSqrt(m.m[2][2] - (m.m[0][0] + m.m[1][1]) + 1.0f);
            q.z = 0.5f * s;
            s = 0.5f / s;
            q.x = (m.m[2][0] + m.m[0][2]) * s;
            q.y = (m.m[1][2] + m.m[2][1]) * s;
            q.w = (m.m[1][0] - m.m[0][1]) * s;
            break;
        }
        }
    }
}

// NxQuat(m): the SDK's constructor from a rotation matrix
inline NxQuat::NxQuat(const NxMat33& m)
{
    nxMatToQuat(*this, m);
}

// NxMat33::fromQuat: the rotation of a unit quaternion
inline void nxQuatToMat(NxMat33& rotation, const NxQuat& q)
{
    f32 z, y, x, w;
    x = q.x;
    y = q.y;
    z = q.z;
    w = q.w;
    rotation.m[0][0] = 1.0f - 2.0f * (y * y) - 2.0f * (z * z);
    rotation.m[0][1] = 2.0f * (x * y) - 2.0f * (w * z);
    rotation.m[0][2] = 2.0f * (x * z) + 2.0f * (w * y);
    rotation.m[1][0] = 2.0f * (x * y) + 2.0f * (w * z);
    rotation.m[1][1] = 1.0f - 2.0f * (x * x) - 2.0f * (z * z);
    rotation.m[1][2] = 2.0f * (y * z) - 2.0f * (w * x);
    rotation.m[2][0] = 2.0f * (x * z) - 2.0f * (w * y);
    rotation.m[2][1] = 2.0f * (y * z) + 2.0f * (w * x);
    rotation.m[2][2] = 1.0f - 2.0f * (x * x) - 2.0f * (y * y);
}

// The same with its locals declared x, y, z, w
inline void nxQuatToMatXyzw(NxMat33& rotation, const NxQuat& q)
{
    f32 x = q.x;
    f32 y = q.y;
    f32 z = q.z;
    f32 w = q.w;
    rotation.m[0][0] = 1.0f - 2.0f * (y * y) - 2.0f * (z * z);
    rotation.m[0][1] = 2.0f * (x * y) - 2.0f * (w * z);
    rotation.m[0][2] = 2.0f * (x * z) + 2.0f * (w * y);
    rotation.m[1][0] = 2.0f * (x * y) + 2.0f * (w * z);
    rotation.m[1][1] = 1.0f - 2.0f * (x * x) - 2.0f * (z * z);
    rotation.m[1][2] = 2.0f * (y * z) - 2.0f * (w * x);
    rotation.m[2][0] = 2.0f * (x * z) - 2.0f * (w * y);
    rotation.m[2][1] = 2.0f * (y * z) + 2.0f * (w * x);
    rotation.m[2][2] = 1.0f - 2.0f * (x * x) - 2.0f * (y * y);
}

// NxMat33(q): fromQuat's body
inline NxMat33::NxMat33(const NxQuat& q)
{
    nxQuatToMatXyzw(*this, q);
}

// NxQuat::normalize
inline void nxQuatNormalize(NxQuat& q)
{
    const f32 mag = PxFastSqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (mag) {
        const f32 imag = 1.0f / mag;
        q.x *= imag;
        q.y *= imag;
        q.z *= imag;
        q.w *= imag;
    }
}

// NxQuat::conjugate
inline void nxQuatConjugate(NxQuat& q)
{
    q.x = -q.x;
    q.y = -q.y;
    q.z = -q.z;
}

// NxQuat::multiply(left, right): this = left * right through four locals
inline void nxQuatMultiply(NxQuat& q, const NxQuat& left, const NxQuat& right)
{
    f32 a = left.w * right.w - left.x * right.x - left.y * right.y - left.z * right.z;
    f32 b = left.w * right.x + right.w * left.x + left.y * right.z - right.y * left.z;
    f32 c = left.w * right.y + right.w * left.y + left.z * right.x - right.z * left.x;
    f32 d = left.w * right.z + right.w * left.z + left.x * right.y - right.x * left.y;
    q.w = a;
    q.x = b;
    q.y = c;
    q.z = d;
}

// NxQuat::operator*=: w, x, y in a working array, z written first
inline void nxQuatMultiplyBy(NxQuat& q, const NxQuat& r)
{
    f32 xx[4]; // the working quaternion
    xx[0] = q.w * r.w - r.x * q.x - q.y * r.y - r.z * q.z;
    xx[1] = q.w * r.x + r.w * q.x + q.y * r.z - r.y * q.z;
    xx[2] = q.w * r.y + r.w * q.y + q.z * r.x - r.z * q.x;
    q.z = q.w * r.z + r.w * q.z + q.x * r.y - r.x * q.y;
    q.w = xx[0];
    q.x = xx[1];
    q.y = xx[2];
}

// NxQuat::rot: v rotated, the SDK's (v * (w^2 - 0.5) + (qv ^ v) * w + qv * (qv | v)) * 2
inline const NxVec3 NxQuat::rot(const NxVec3& v) const
{
    NxVec3 qv(x, y, z);
    return nxVecScaled(nxVecPlus(nxVecPlus(nxVecScaled(v, w * w - 0.5f), nxVecScaled(nxCross(qv, v), w)),
                               nxVecScaled(qv, nxDot(qv, v))),
                      2.0f);
}

#endif
