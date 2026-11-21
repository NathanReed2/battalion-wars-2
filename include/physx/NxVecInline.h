// The SDK's inline NxVec3 operators and normalize (declared in NxVec3.h).
#ifndef PHYSX_NXVECINLINE_H
#define PHYSX_NXVECINLINE_H

#include "physx/NxVec3.h"
#include "physx/px_libc.h"
#include "physx/NxMath.h"

inline NxVec3 NxVec3::operator*(f32 f) const
{
    return NxVec3(x * f, y * f, z * f);
}

inline NxVec3 NxVec3::operator-(const NxVec3& v) const
{
    return NxVec3(x - v.x, y - v.y, z - v.z);
}

inline NxVec3& NxVec3::operator*=(f32 f)
{
    x *= f;
    y *= f;
    z *= f;
    return *this;
}

inline NxVec3 NxVec3::operator+(const NxVec3& v) const
{
    return NxVec3(x + v.x, y + v.y, z + v.z);
}

inline NxVec3& NxVec3::operator-=(const NxVec3& v)
{
    x -= v.x;
    y -= v.y;
    z -= v.z;
    return *this;
}

inline NxVec3& NxVec3::operator+=(const NxVec3& v)
{
    x += v.x;
    y += v.y;
    z += v.z;
    return *this;
}

inline NxVec3 NxVec3::operator/(f32 f) const
{
    f = 1.0f / f;
    return NxVec3(x * f, y * f, z * f);
}

inline f32 NxVec3::dot(const NxVec3& v) const
{
    return x * v.x + y * v.y + z * v.z;
}

inline f32 NxVec3::magnitudeSquared() const
{
    return x * x + y * y + z * z;
}

inline f32 NxVec3::magnitude() const
{
    return NxMath::sqrt(x * x + y * y + z * z);
}

inline f32 NxVec3::normalize()
{
    f32 m = magnitude();
    if (m) {
        const f32 il = 1.0f / m;
        x *= il;
        y *= il;
        z *= il;
    }
    return m;
}

// left x right
inline void NxVec3::cross(const NxVec3& left, const NxVec3& right)
{
    f32 a = left.y * right.z - left.z * right.y;
    f32 b = left.z * right.x - left.x * right.z;
    f32 c = left.x * right.y - left.y * right.x;
    x = a;
    y = b;
    z = c;
}

// the SDK's global scalar * vector
inline NxVec3 operator*(f32 f, const NxVec3& v)
{
    return NxVec3(f * v.x, f * v.y, f * v.z);
}

#endif
