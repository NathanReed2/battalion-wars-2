// ICE maths types used by the OPCODE code.
#ifndef PHYSX_ICEMATHS_H
#define PHYSX_ICEMATHS_H

#include "physx/IceCore.h"
#include "physx/px_libc.h"

// A pool word another unit holds: FLT_MAX.

namespace IceMaths {

class Matrix4x4;

// Point's three floats without its destructor, for the locals of inlines whose own inline calls must expand
struct PointValue {
    PointValue() {}
    PointValue(f32 px, f32 py, f32 pz)
        : x(px), y(py), z(pz)
    {
    }

  f32 x;
  f32 y;
  f32 z;
};

class Point {
public:
    Point() {}
    ~Point() {}
    Point(f32 px, f32 py, f32 pz)
        : x(px), y(py), z(pz)
    {
    }

    Point(const PointValue& p)
        : x(p.x), y(p.y), z(p.z)
    {
    }

    Point& operator=(const PointValue& p)
    {
        x = p.x;
        y = p.y;
        z = p.z;
        return *this;
    }

    Point& operator=(const Point& p)
    {
        x = p.x;
        y = p.y;
        z = p.z;
        return *this;
    }

    Point& Zero()
    {
        x = y = z = 0.0f;
        return *this;
    }

    Point operator-() const;
    Point operator+(const Point& p) const;
    Point operator-(const Point& p) const;
    Point operator*(f32 s) const;
    f32 SquareMagnitude() const // inline
    {
        return x * x + y * y + z * z;
    }
    Point operator*(const Matrix4x4& mat) const;

    Point& operator-=(const Point& p)
    {
        x -= p.x;
        y -= p.y;
        z -= p.z;
        return *this;
    }

    Point& operator*=(f32 s)
    {
        x *= s;
        y *= s;
        z *= s;
        return *this;
    }

    // Dot product.
    f32 operator|(const Point& p) const { return x * p.x + y * p.y + z * p.z; }

    f32 SquareDistance(const Point& p) const
    {
        return (x - p.x) * (x - p.x) + (y - p.y) * (y - p.y) + (z - p.z) * (z - p.z);
    }

    f32 SquareDistance(const PointValue& p) const
    {
        return (x - p.x) * (x - p.x) + (y - p.y) * (y - p.y) + (z - p.z) * (z - p.z);
    }

    const f32& operator[](udword i) const { return (&x)[i]; }

  f32 x;
  f32 y;
  f32 z;
};

// Min/max box: takes the smaller of the first three floats and the larger of the last three.
class AABB {
public:
    void SetEmpty()
    {
        Point p(NX_MIN_REAL, NX_MIN_REAL, NX_MIN_REAL);
        mMin = -p;
        mMax = p;
    }

    void Add(const AABB& aabb);
    BOOL IsInside(const AABB& box) const; // this box lies inside box

    f32 MakeCube(AABB& cube) const; // the cube around the box; returns its half width

    void GetMin(Point& min) const { min = mMin; }
    void GetMax(Point& max) const { max = mMax; }
    f32 GetMin(udword axis) const { return mMin[axis]; }
    f32 GetMax(udword axis) const { return mMax[axis]; }
    f32 GetCenter(udword axis) const { return (mMax[axis] + mMin[axis]) * 0.5f; }
    void GetCenter(Point& center) const { center = (mMax + mMin) * 0.5f; }
    void GetExtents(Point& extents) const { extents = (mMax - mMin) * 0.5f; }

    void SetMinMax(const Point& min, const Point& max)
    {
        mMin = min;
        mMax = max;
    }

    void SetCenterExtents(const Point& center, const Point& extents)
    {
        mMin = center - extents;
        mMax = center + extents;
    }

    BOOL Intersect(const AABB& a) const
    {
        if (mMax.x < a.mMin.x || a.mMax.x < mMin.x || mMax.y < a.mMin.y || a.mMax.y < mMin.y || mMax.z < a.mMin.z ||
            a.mMax.z < mMin.z) {
            return FALSE;
        }
        return TRUE;
    }

    BOOL IsValid() const
    {
        if (mMin.x > mMax.x) {
            return FALSE;
        }
        if (mMin.y > mMax.y) {
            return FALSE;
        }
        if (mMin.z > mMax.z) {
            return FALSE;
        }
        return TRUE;
    }

  Point mMin;
  Point mMax;
};

class Plane {
public:
    Plane() {}
    ~Plane() {}

  Point n;
    f32 d;
};

class Ray {
public:
  Point mOrig;
  Point mDir;
};

class Segment {
public:
    Segment() {}
    Segment(const Point& p0, const Point& p1)
        : mP0(p0), mP1(p1)
    {
    }

    f32 SquareDistance(const Point& point, f32* t = 0) const;
    Point ComputeDirection() const;

  Point mP0;
  Point mP1;
};

class Matrix3x3 {
public:
    Matrix3x3() {}
    ~Matrix3x3() {}
    Matrix3x3(const Matrix3x3& mat) { memcpy(m, &mat.m, 9 * sizeof(f32)); }
    Matrix3x3(f32 m00, f32 m01, f32 m02, f32 m10, f32 m11, f32 m12, f32 m20, f32 m21, f32 m22) // ICE's nine-float form
    {
        m[0][0] = m00;
        m[0][1] = m01;
        m[0][2] = m02;
        m[1][0] = m10;
        m[1][1] = m11;
        m[1][2] = m12;
        m[2][0] = m20;
        m[2][1] = m21;
        m[2][2] = m22;
    }

    operator Matrix4x4() const;
    Matrix3x3 operator*(const Matrix3x3& mat) const;

    void Identity()
    {
        memset(m, 0, sizeof(m));
        m[0][0] = m[1][1] = m[2][2] = 1.0f;
    }

    const Point& operator[](int row) const { return *(const Point*)m[row]; }

  f32 m[3][3];
};

class Matrix4x4 {
public:
    Matrix4x4() {}
    ~Matrix4x4() {}
    Matrix4x4(const Matrix4x4& mat) { memcpy(m, &mat.m, 16 * sizeof(f32)); }
    Matrix4x4(f32 m00, f32 m01, f32 m02, f32 m03, f32 m10, f32 m11, f32 m12, f32 m13, f32 m20, f32 m21, f32 m22,
              f32 m23, f32 m30, f32 m31, f32 m32, f32 m33)
    {
        m[0][0] = m00;
        m[0][1] = m01;
        m[0][2] = m02;
        m[0][3] = m03;
        m[1][0] = m10;
        m[1][1] = m11;
        m[1][2] = m12;
        m[1][3] = m13;
        m[2][0] = m20;
        m[2][1] = m21;
        m[2][2] = m22;
        m[2][3] = m23;
        m[3][0] = m30;
        m[3][1] = m31;
        m[3][2] = m32;
        m[3][3] = m33;
    }

    operator Matrix3x3() const;

    void GetTrans(Point& p) const
    {
        p.x = m[3][0];
        p.y = m[3][1];
        p.z = m[3][2];
    }

    Matrix4x4 operator*(const Matrix4x4& mat) const;

    void SetTrans(const Point& p)
    {
        m[3][0] = p.x;
        m[3][1] = p.y;
        m[3][2] = p.z;
    }

  f32 m[4][4];
};

void InvertPRMatrix(Matrix4x4& dest, const Matrix4x4& src);

// The shapes of the four pruner overlap queries.
class Sphere {
public:
    Sphere() {}
    Sphere(const Point& center, f32 radius)
        : mCenter(center), mRadius(radius)
    {
    }

    // All eight corners of the box inside the sphere
    BOOL Contains(const AABB& aabb) const
    {
        f32 r2 = mRadius * mRadius;
        Point max;
        aabb.GetMax(max);
        Point min;
        aabb.GetMin(min);

        Point p;
        p.x = max.x;
        p.y = max.y;
        p.z = max.z;
        if (mCenter.SquareDistance(p) >= r2) {
            return FALSE;
        }
        p.x = min.x;
        if (mCenter.SquareDistance(p) >= r2) {
            return FALSE;
        }
        p.x = max.x;
        p.y = min.y;
        if (mCenter.SquareDistance(p) >= r2) {
            return FALSE;
        }
        p.x = min.x;
        if (mCenter.SquareDistance(p) >= r2) {
            return FALSE;
        }
        p.x = max.x;
        p.y = max.y;
        p.z = min.z;
        if (mCenter.SquareDistance(p) >= r2) {
            return FALSE;
        }
        p.x = min.x;
        if (mCenter.SquareDistance(p) >= r2) {
            return FALSE;
        }
        p.x = max.x;
        p.y = min.y;
        if (mCenter.SquareDistance(p) >= r2) {
            return FALSE;
        }
        p.x = min.x;
        if (mCenter.SquareDistance(p) >= r2) {
            return FALSE;
        }
        return TRUE;
    }

  Point mCenter;
  f32 mRadius;
};

class OBB {
public:
    OBB() {}
    OBB(const Point& center, const Point& extents, const Matrix3x3& rot)
        : mCenter(center), mExtents(extents), mRot(rot)
    {
    }
    ~OBB() {}
    bool ComputePoints(Point* pts) const;
    const udword* GetEdges() const;
    BOOL IsInside(const OBB& box) const;

    // This box moved by mtx into obb.
    void Rotate(const Matrix4x4& mtx, OBB& obb) const
    {
        obb.mExtents = mExtents;
        obb.mCenter = mCenter * mtx;
        obb.mRot = mRot * Matrix3x3(mtx);
    }

  Point mCenter;
  Point mExtents;
  Matrix3x3 mRot;
};

// Capsule: a segment and a radius.
class LSS : public Segment {
public:
  f32 mRadius;
};

} // namespace IceMaths

namespace Ctc {
BOOL SegmentAABB(const IceMaths::Segment& segment, const IceMaths::Point& min, const IceMaths::Point& max);
BOOL RayAABB(const IceMaths::Ray& ray, const IceMaths::Point& min, const IceMaths::Point& max);
BOOL SphereAABB(const IceMaths::Point& center, f32 radius, const IceMaths::Point& min,
                const IceMaths::Point& max);
} // namespace Ctc

#endif
