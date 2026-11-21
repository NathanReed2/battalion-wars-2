// What the OPCODE colliders share: MSL's fabs pair (MSLFabs.h), ICE's float-as-integer macros, the
// out-of-line IceMaths copies and the out-of-line accessor copies of the AABB collider.
#ifndef PHYSX_OPCODEHELPERS_H
#define PHYSX_OPCODEHELPERS_H

#include "physx/OpcodePruner.h"

// The files that include this all work in these two namespaces.
using namespace IceMaths;
using namespace Opcode;

#include "physx/MSLFabs.h" // MSL's math.h pair

// The out-of-line accessor copies of the AABB collider (OPC_AABBCollider), called by the other colliders.
extern "C" BOOL Setup__Q26Opcode8ColliderFPCQ26Opcode9BaseModel(Collider* collider, const BaseModel* model);
extern "C" BOOL HasLeafNodes__Q26Opcode9BaseModelCFv(const BaseModel* model);
extern "C" udword IsQuantized__Q26Opcode9BaseModelCFv(const BaseModel* model);
extern "C" const void* GetTree__Q26Opcode9BaseModelCFv(const BaseModel* model);
extern "C" Point* __as__Q28IceMaths5PointFRCQ28IceMaths5Point(Point* dst, const Point* src);
extern "C" const void* GetNodes__Q26Opcode23AABBQuantizedNoLeafTreeCFv(const Collider* collider);
extern "C" const void* GetNodes__Q26Opcode14AABBNoLeafTreeCFv(const Collider* collider);
extern "C" udword HasSingleNode__Q26Opcode9BaseModelCFv(const BaseModel* model);
extern "C" IceCore::Container* Reset__Q27IceCore9ContainerFv(IceCore::Container* container);
extern "C" udword GetContactStatus__Q26Opcode8ColliderCFv(const Collider* collider);
extern "C" udword GetNbTriangles__Q26Opcode13MeshInterfaceCFv(const udword* p);
extern "C" udword GetLeafTriangles__Q26Opcode11HybridModelCFv(const udword* p);
extern "C" udword GetIndices__Q26Opcode11HybridModelCFv(const udword* p);
extern "C" udword GetNbTriangles__Q26Opcode13LeafTrianglesCFv(const udword* p);
extern "C" udword GetTriangleIndex__Q26Opcode13LeafTrianglesCFv(const udword* p);

BOOL BoxBoxOverlap(const Point& e0, const Point& c0, const Matrix3x3& r0, const Point& e1, const Point& c1,
                   const Matrix3x3& r1, BOOL fullTest);

f32 SegmentOBBSqrDist(const Segment& segment, const Point& center, const Point& extents, const Matrix3x3& rot,
                      f32* t, Point* p);

// Point's out-of-line operators, returning the destructor-free PointValue
extern "C" PointValue __pl__Q28IceMaths5PointCFRCQ28IceMaths5Point(const Point* self, const Point& p);
extern "C" PointValue __mi__Q28IceMaths5PointCFRCQ28IceMaths5Point(const Point* self, const Point& p);
extern "C" PointValue __ml__Q28IceMaths5PointCFf(const Point* self, f32 s);
static inline const Point* pointOf(const PointValue& v) { return (const Point*)&v; }

// A box as center and extents, built on the stack for the plane test.
struct CenterExtentsBox {
    void SetMinMax(const Point& min, const Point& max)
    {
        mCenter = __ml__Q28IceMaths5PointCFf(pointOf(__pl__Q28IceMaths5PointCFRCQ28IceMaths5Point(&max, min)), 0.5f);
        mExtents.x = max.x - mCenter.x;
        mExtents.y = max.y - mCenter.y;
        mExtents.z = max.z - mCenter.z;
    }

  Point mCenter;
  Point mExtents;
};

// FALSE when the box is outside one of the planes of inClipMask; outClipMask gets the planes it crosses.
inline BOOL planesAABBOverlap(const AABB& worldBox, udword& outClipMask, udword inClipMask, const Plane* p)
{
    // the box as two Points: extents = max, then -= center
    Point center = __ml__Q28IceMaths5PointCFf(
        pointOf(__pl__Q28IceMaths5PointCFRCQ28IceMaths5Point(&worldBox.mMax, worldBox.mMin)), 0.5f);
    Point extents;
    extents = worldBox.mMax;
    extents -= center;

    udword mask = 1;
    udword tmpOutClipMask = 0;
    while (mask <= inClipMask) {
        if (inClipMask & mask) {
            // fabsf: MSL's inline
            f32 np = extents.x * fabsf(p->n.x) + extents.y * fabsf(p->n.y) + extents.z * fabsf(p->n.z);
            f32 mp = center.x * p->n.x + center.y * p->n.y + center.z * p->n.z + p->d;
            if (np < mp) {
                return FALSE;
            }
            if (-np < mp) {
                tmpOutClipMask |= mask;
            }
        }
        mask += mask;
        p++;
    }
    outClipMask = tmpOutClipMask;
    return TRUE;
}

// The box as an OBB with no rotation, tested against obb.
inline BOOL obbAABBOverlap(const OBB& obb, const AABB& box)
{
    Point center;
    center = __ml__Q28IceMaths5PointCFf(pointOf(__pl__Q28IceMaths5PointCFRCQ28IceMaths5Point(&box.mMax, box.mMin)), 0.5f);
    Point extents;
    extents = __ml__Q28IceMaths5PointCFf(pointOf(__mi__Q28IceMaths5PointCFRCQ28IceMaths5Point(&box.mMax, box.mMin)), 0.5f);
    Matrix3x3 identity;
    identity.Identity();
    return BoxBoxOverlap(obb.mExtents, obb.mCenter, obb.mRot, extents, center, identity, TRUE);
}

// The box as an OBB with no rotation, closer to the capsule's segment than its radius.
inline bool lssAABBOverlap(const LSS& capsule, const AABB& box)
{
    f32 r2 = capsule.mRadius * capsule.mRadius;
    Point center;
    center = __ml__Q28IceMaths5PointCFf(pointOf(__pl__Q28IceMaths5PointCFRCQ28IceMaths5Point(&box.mMax, box.mMin)), 0.5f);
    Point extents;
    extents = __ml__Q28IceMaths5PointCFf(pointOf(__mi__Q28IceMaths5PointCFRCQ28IceMaths5Point(&box.mMax, box.mMin)), 0.5f);
    Matrix3x3 identity;
    identity.Identity();
    return SegmentOBBSqrDist(capsule, center, extents, identity, 0, 0) < r2;
}

// Point::operator^ (the cross product)
extern "C" IceMaths::Point __er__Q28IceMaths5PointCFRCQ28IceMaths5Point(const IceMaths::Point& a, const IceMaths::Point& b);

// s * p by value (ICE's friend operator*(float, const Point&))
extern "C" IceMaths::Point __ml__8IceMathsFfRCQ28IceMaths5Point(const IceMaths::Point& p, f32 s);

// p *= mat (ICE's Point::operator*=(const Matrix4x4&)).
static inline void transformPoint(Point& p, const Matrix4x4& mat)
{
    f32 x = p.x * mat.m[0][0] + p.y * mat.m[1][0] + p.z * mat.m[2][0] + mat.m[3][0];
    f32 y = p.x * mat.m[0][1] + p.y * mat.m[1][1] + p.z * mat.m[2][1] + mat.m[3][1];
    f32 z = p.x * mat.m[0][2] + p.y * mat.m[1][2] + p.z * mat.m[2][2] + mat.m[3][2];
    p.x = x;
    p.y = y;
    p.z = z;
}

// ICE's integer compare of an absolute value against a (positive) float.
#define IR(x) ((udword&)(x))
#define AIR(x) (IR(x) & 0x7FFFFFFF)
#define GREATER(x, y) (AIR(x) > IR(y))

#endif
