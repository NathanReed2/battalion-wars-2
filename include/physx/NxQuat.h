// NxQuat: a rotation quaternion, the scalar part last.
#ifndef PHYSX_NXQUAT_H
#define PHYSX_NXQUAT_H

#include "physx/px_types.h"
#include "physx/px_libc.h"
#include "physx/NxMath.h"

class NxVec3;

class NxQuat {
public:
    // The SDK's constructors (inline)
    NxQuat() {}
    NxQuat(const class NxMat33& m);                         // NxQuatOps.h (the SDK's: m.toQuat(*this))
    NxQuat(f32 ix, f32 iy, f32 iz, f32 iw)
        : x(ix), y(iy), z(iz), w(iw)
    {
    }
    NxQuat(const NxQuat& q)
        : x(q.x), y(q.y), z(q.z), w(q.w)
    {
    }

    // The SDK's inline members
    const NxVec3 rot(const NxVec3& v) const; // NxQuatOps.h
    void conjugate();
    void multiply(const NxQuat& left, const NxQuat& right);
    void negate();
    void normalize();
    f32 magnitudeSquared() const;
    void setWXYZ(f32 w, f32 x, f32 y, f32 z);
    f32 dot(const NxQuat& q) const;
    void operator*=(f32 f);
    void operator*=(const NxQuat& q);
    NxQuat operator*(const NxQuat& q) const;
    NxQuat operator!() const;                               // the conjugate

  f32 x;
  f32 y;
  f32 z;
  f32 w;

    // the SDK's member-wise assignment
    const NxQuat& operator=(const NxQuat& q)
    {
        x = q.x;
        y = q.y;
        z = q.z;
        w = q.w;
        return *this;
    }
};

// the SDK's operators (2.6.4 NxQuat.h): jointUpdateFrame's frame quaternion is !bodyQ * globalQ
inline NxQuat NxQuat::operator*(const NxQuat& q) const
{
    return NxQuat(w * q.x + q.w * x + y * q.z - q.y * z,
                  w * q.y + q.w * y + z * q.x - q.z * x,
                  w * q.z + q.w * z + x * q.y - q.x * y,
                  w * q.w - x * q.x - y * q.y - z * q.z);
}

inline NxQuat NxQuat::operator!() const
{
    return NxQuat(-x, -y, -z, w);
}

inline void NxQuat::conjugate()
{
    x = -x;
    y = -y;
    z = -z;
}

inline void NxQuat::multiply(const NxQuat& left, const NxQuat& right)
{
    f32 a = left.w * right.w - left.x * right.x - left.y * right.y - left.z * right.z;
    f32 b = left.w * right.x + right.w * left.x + left.y * right.z - right.y * left.z;
    f32 c = left.w * right.y + right.w * left.y + left.z * right.x - right.z * left.x;
    f32 d = left.w * right.z + right.w * left.z + left.x * right.y - right.x * left.y;
    w = a;
    x = b;
    y = c;
    z = d;
}

inline void NxQuat::negate()
{
    x = -x;
    y = -y;
    z = -z;
    w = -w;
}

inline f32 NxQuat::magnitudeSquared() const
{
    return x * x + y * y + z * z + w * w;
}

inline void NxQuat::normalize()
{
    const f32 mag = NxMath::sqrt(magnitudeSquared());
    if (mag) {
        const f32 imag = 1.0f / mag;
        x *= imag;
        y *= imag;
        z *= imag;
        w *= imag;
    }
}

#endif
