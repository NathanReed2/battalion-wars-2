// NxVec3: three floats used as a vector (the SDK's NxVec3).
#ifndef PHYSX_NXVEC3_H
#define PHYSX_NXVEC3_H

#include "physx/px_types.h"

class NxVec3 {
public:
    // The SDK's constructors (inline)
    NxVec3() {}
    NxVec3(f32 a, f32 b, f32 c)
        : x(a), y(b), z(c)
    {
    }
    NxVec3(const NxVec3& v)
        : x(v.x), y(v.y), z(v.z)
    {
    }
    explicit NxVec3(f32 a); // the SDK's inline, out of line in Articulation.cpp
    void arrayMultiply(const NxVec3& a, const NxVec3& b); // the SDK's inline, out of line in Joint.cpp
    void cross(const NxVec3& left, const NxVec3& right);  // the SDK's inline, out of line in Joint.cpp

    // The SDK's inline operators (NxVecInline.h)
    NxVec3 operator*(f32 f) const;
    NxVec3 operator-(const NxVec3& v) const;
    NxVec3& operator*=(f32 f);
    NxVec3 operator+(const NxVec3& v) const;
    NxVec3& operator-=(const NxVec3& v);
    NxVec3& operator+=(const NxVec3& v);
    NxVec3 operator/(f32 f) const;
    f32 dot(const NxVec3& v) const;
    f32 magnitudeSquared() const;
    f32 magnitude() const;
    f32 normalize();
    // the SDK's zero
    void zero()
    {
        x = y = z = 0.0f;
    }
    // the SDK's element access (int index); const returns by value, as the SDK's NxVec3.h
    // the SDK's set: its arguments evaluated right to left
    void set(f32 _x, f32 _y, f32 _z)
    {
        x = _x;
        y = _y;
        z = _z;
    }
    // the SDK's out-parameter forms (NxVec3.h: multiply(s, a), add(a, b), subtract(a, b)): the result is written in
    // place, no by-value temporary
    void multiply(f32 s, const NxVec3& a)
    {
        set(a.x * s, a.y * s, a.z * s);
    }
    void add(const NxVec3& a, const NxVec3& b)
    {
        set(a.x + b.x, a.y + b.y, a.z + b.z);
    }
    void subtract(const NxVec3& a, const NxVec3& b)
    {
        set(a.x - b.x, a.y - b.y, a.z - b.z);
    }
    f32 operator[](int index) const
    {
        return (&x)[index];
    }
    f32& operator[](int index)
    {
        return (&x)[index];
    }

  f32 x;
  f32 y;
  f32 z;

    // the SDK's member-wise assignment: a vector inside a copied struct is copied as floats
    const NxVec3& operator=(const NxVec3& v)
    {
        x = v.x;
        y = v.y;
        z = v.z;
        return *this;
    }
};

#endif
