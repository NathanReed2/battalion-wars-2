// ContactBoxCapsule.cpp: box-capsule contacts.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/NxVecInline.h" // the SDK's NxVec3 operators as inlines
#include "physx/JointBodies.h" // bodiesFixed

static inline void add(NxVec3& result, const NxVec3& a, const NxVec3& b)
{
    result.x = a.x + b.x;
    result.y = a.y + b.y;
    result.z = a.z + b.z;
}
bool intersectBoxCapsule(const NxBox& box, const NxCapsule& capsule);

// The box-box contact routine's 3x3, row major
class ROT {
public:
    ROT() {}
    // member by member
    ROT& operator=(const ROT& o)
    {
        m[0][0] = o.m[0][0];
        m[0][1] = o.m[0][1];
        m[0][2] = o.m[0][2];
        m[1][0] = o.m[1][0];
        m[1][1] = o.m[1][1];
        m[1][2] = o.m[1][2];
        m[2][0] = o.m[2][0];
        m[2][1] = o.m[2][1];
        m[2][2] = o.m[2][2];
        return *this;
    }
    ROT(f32 m00, f32 m01, f32 m02, f32 m10, f32 m11, f32 m12, f32 m20, f32 m21, f32 m22)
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

    // the rows
    ROT(const IceMaths::Point& r0, const IceMaths::Point& r1, const IceMaths::Point& r2)
    {
        m[0][0] = r0.x;
        m[0][1] = r0.y;
        m[0][2] = r0.z;
        m[1][0] = r1.x;
        m[1][1] = r1.y;
        m[1][2] = r1.z;
        m[2][0] = r2.x;
        m[2][1] = r2.y;
        m[2][2] = r2.z;
    }

  f32 m[3][3];
};

// R times v (each row of R against v)
static inline IceMaths::PointValue operator*(const ROT& R, const IceMaths::PointValue& v)
{
    return IceMaths::PointValue(v.x * R.m[0][0] + v.y * R.m[0][1] + v.z * R.m[0][2],
                                v.x * R.m[1][0] + v.y * R.m[1][1] + v.z * R.m[1][2],
                                v.x * R.m[2][0] + v.y * R.m[2][1] + v.z * R.m[2][2]);
}

// v times R (each column of R against v)
static inline IceMaths::PointValue operator*(const IceMaths::Point& v, const ROT& R)
{
    return IceMaths::PointValue(v.x * R.m[0][0] + v.y * R.m[1][0] + v.z * R.m[2][0],
                                v.x * R.m[0][1] + v.y * R.m[1][1] + v.z * R.m[2][1],
                                v.x * R.m[0][2] + v.y * R.m[1][2] + v.z * R.m[2][2]);
}
extern "C" IceMaths::Point __ml__8IceMathsFfRCQ28IceMaths5Point(const IceMaths::Point& p, f32 s);                    // s * p, below
extern "C" int PxRaySlabRange(f32* boxMin, f32* boxMax, f32* start, f32* heading, f32* tNear, f32* tFar); // FPU

static inline bool iceNearZero(const IceMaths::Point& p)
{
    if (fabsf(p.x) > 1e-6 || fabsf(p.y) > 1e-6 || fabsf(p.z) > 1e-6) {
        return false;
    }
    return true;
}

static inline bool iceSameSide(const IceMaths::Point& a, const IceMaths::Point& b)
{
    return (a | b) >= 0.0f;
}

// The SDK's NxVec3::setMagnitude
static inline void vecSetMagnitude(NxVec3& v, f32 length)
{
    f32 m = PxFastSqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (m) {
        f32 newLength = length / m;
        v.x *= newLength;
        v.y *= newLength;
        v.z *= newLength;
    }
}

// A box edge's ends moved 0.01 further out each way
static inline void edgeExtend(NxVec3& p0, NxVec3& p1)
{
    NxVec3 d(p1.x - p0.x, p1.y - p0.y, p1.z - p0.z);
    vecSetMagnitude(d, 0.01f);
    p0.x -= d.x;
    p0.y -= d.y;
    p0.z -= d.z;
    p1.x += d.x;
    p1.y += d.y;
    p1.z += d.z;
}

// The SDK's NxSegment::computePoint(pt, t) into a point
static inline void segComputePointInto(const NxSegment& segment, NxVec3& point, f32 t)
{
    point = nxVecPlus(segment.start, nxScaledBy(t, nxVecMinus(segment.end, segment.start)));
}

extern "C" NxVec3 __ml__Q28IceMaths9Matrix3x3CFRCQ28IceMaths5Point(const NxMat33* m, const NxVec3& v);
bool intersectBoxCapsule(const NxBox& box, const NxCapsule& capsule);
ROT operator/(const ROT& a, const ROT& b);
extern "C" bool triggerBoxCapsule(BoxShape* boxShape, CapsuleShapeCore* capsule);
extern "C" bool TestAxis__FRCQ28IceMaths5PointRCQ28IceMaths7SegmentfRCQ28IceMaths3OBBPf(const IceMaths::Point& axis, const IceMaths::Segment& segment, f32 radius, const IceMaths::OBB& box, f32* depth);
extern "C" bool PxCapsuleObbSeparatedAxes(const IceMaths::Segment& segment, const IceMaths::OBB& box, f32* depth, IceMaths::Point* axis, f32 radius);
extern "C" IceMaths::Point __er__Q28IceMaths5PointCFRCQ28IceMaths5Point(const IceMaths::Point& a, const IceMaths::Point& b);
extern "C" void generateVFContacts__FRC12CapsuleShapeRC8BoxShapeR18NearPhasePairCacheR13NPhaseContextRCQ28IceMaths7SegmentfRCQ28IceMaths3OBBRCQ28IceMaths5Point( CapsuleShapeCore* capsule, BoxShape* box, NearPhasePairCache* cache, void* context, const IceMaths::Segment* segment, f32 radius, const IceMaths::OBB* obb, const IceMaths::Point* normal);
extern "C" void PxBoxCapsuleEdgeContactsCrossing(CapsuleShapeCore* capsule, BoxShape* box, NearPhasePairCache* cache, void* context, const IceMaths::Segment* segment, f32 radius, const IceMaths::OBB* obb, const IceMaths::Point* normal);
extern "C" void PxBoxCapsuleEdgeContactsApart(CapsuleShapeCore* capsule, BoxShape* box, NearPhasePairCache* cache, void* context, const IceMaths::Segment* segment, f32 radius, const IceMaths::OBB* obb, const IceMaths::Point* normal);
extern "C" IceMaths::Point __ml__8IceMathsFfRCQ28IceMaths5Point(const IceMaths::Point& p, f32 s);
extern "C" void contactBoxCapsule(BoxShape* box, Shape* shape, NearPhasePairCache* cache, void* context);

// ---- the capsule-box contact pieces, ICE's Point products, intersectBoxCapsule ----

// a box against a capsule (the capsule's segment to the box under its radius)
bool intersectBoxCapsule(const NxBox& box, const NxCapsule& capsule)
{
    return segmentBoxSqrDist__FRC9NxSegmentRC6NxVec3RC6NxVec3RC7NxMat33PfP6NxVec3((const NxSegment*)&capsule, &box.center, &box.extents, &box.rotation, 0, 0) <
           capsule.radius * capsule.radius;
}

// a box shape against a capsule shape: either end's sphere in the box, else the world segment to the box under
// the radius
extern "C" bool triggerBoxCapsule(BoxShape* boxShape, CapsuleShapeCore* capsule)
{
    f32 radius = capsule->mRadius;
    NxBox box;
    NxSegment segment;
    capsuleWorldSegment(capsule, &segment);
    box.center = boxShape->mAbsPose.translation;
    box.extents = boxShape->mDimensions;
    box.rotation = boxShape->mAbsPose.rotation;
    NxSphere start;
    start.center = segment.start;
    start.radius = radius;
    if (contactSphereBox__FRC8NxSphereRC5NxBox(&start, &box)) {
        return true;
    }
    NxSphere end;
    end.center = segment.end;
    end.radius = radius;
    if (contactSphereBox__FRC8NxSphereRC5NxBox(&end, &box)) {
        return true;
    }
    return segmentBoxSqrDist__FRC9NxSegmentRC6NxVec3RC6NxVec3RC7NxMat33PfP6NxVec3(&segment, &box.center, &box.extents, &box.rotation, 0, 0) < radius * radius;
}

// the capsule (its segment and radius) and the box projected on an axis: false when the intervals are apart,
// else true with the smaller overlap into depth when asked
extern "C" bool TestAxis__FRCQ28IceMaths5PointRCQ28IceMaths7SegmentfRCQ28IceMaths3OBBPf(const IceMaths::Point& axis, const IceMaths::Segment& segment, f32 radius,
                            const IceMaths::OBB& box, f32* depth)
{
    f32 boxMin;
    f32 min = segment.mP0 | axis;
    f32 max = segment.mP1 | axis;
    if (min > max) {
        f32 t = min;
        min = max;
        max = t;
    }
    max += radius;
    min -= radius;
    f32 center = box.mCenter | axis;
    f32 extent = box.mExtents.x * fabsf(box.mRot[0] | axis) + box.mExtents.y * fabsf(box.mRot[1] | axis) +
                 box.mExtents.z * fabsf(box.mRot[2] | axis);
    boxMin = center - extent;
    f32 boxMax = center + extent;
    if (max < boxMin || boxMax < min) {
        return false;
    }
    if (depth) {
        f32 d0 = max - boxMin;
        f32 d1 = boxMax - min;
        *depth = d0 < d1 ? d0 : d1;
    }
    return true;
}

// a capsule (its segment and radius) against a box by separated axes: the box's axes, then the capsule's
// direction across each of them; false when one separates them, else true with the least overlap and
// its axis (turned from the box to the capsule) when asked
extern "C" bool PxCapsuleObbSeparatedAxes(const IceMaths::Segment& segment, const IceMaths::OBB& box, f32* depth, IceMaths::Point* axis,
                            f32 radius)
{
    f32 minDepth = 3.402823466e+38f;
    IceMaths::Point best;
    IceMaths::Point center = (segment.mP1 + segment.mP0) * 0.5f;
    IceMaths::Point offset = center - box.mCenter;
    IceMaths::Point dir = segment.mP1 - segment.mP0;
    iceNormalize(dir);
    for (u32 i = 0; i < 3; i++) {
        f32 d;
        if (!TestAxis__FRCQ28IceMaths5PointRCQ28IceMaths7SegmentfRCQ28IceMaths3OBBPf(box.mRot[i], segment, radius, box, &d)) {
            return false;
        }
        if (d < minDepth) {
            minDepth = d;
            best = box.mRot[i];
        }
    }
    for (u32 i = 0; i < 3; i++) {
        IceMaths::Point cross = __er__Q28IceMaths5PointCFRCQ28IceMaths5Point(dir, box.mRot[i]);
        if (!iceNearZero(cross)) {
            iceNormalize(cross);
            f32 d;
            if (!TestAxis__FRCQ28IceMaths5PointRCQ28IceMaths7SegmentfRCQ28IceMaths3OBBPf(cross, segment, radius, box, &d)) {
                return false;
            }
            if (d < minDepth) {
                minDepth = d;
                best = cross;
            }
        }
    }
    if (!iceSameSide(offset, best)) {
        best.x = -best.x;
        best.y = -best.y;
        best.z = -best.z;
    }
    if (depth) {
        *depth = minDepth;
    }
    if (axis) {
        *axis = best;
    }
    return true;
}

IceMaths::Point IceMaths::Point::operator*(f32 s) const
{
    return Point(x * s, y * s, z * s);
}

// a ^ b by value (ICE's Point::operator^, the cross product), out of line
extern "C" IceMaths::Point __er__Q28IceMaths5PointCFRCQ28IceMaths5Point(const IceMaths::Point& a, const IceMaths::Point& b)
{
    return IceMaths::Point(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}

// generateVFContacts(const CapsuleShape&, const BoxShape&, NearPhasePairCache&, NPhaseContext&, const
// IceMaths::Segment&, float, const IceMaths::OBB&, const IceMaths::Point&): the capsule's ends cast into the box (its
// frame) against the normal; an end within the radius gives a contact on the box's face
extern "C" void
generateVFContacts__FRC12CapsuleShapeRC8BoxShapeR18NearPhasePairCacheR13NPhaseContextRCQ28IceMaths7SegmentfRCQ28IceMaths3OBBRCQ28IceMaths5Point(
    CapsuleShapeCore* capsule, BoxShape* box, NearPhasePairCache* cache, void* context, const IceMaths::Segment* segment,
    f32 radius, const IceMaths::OBB* obb, const IceMaths::Point* normal)
{
    IceMaths::Point max = obb->mExtents;
    IceMaths::Point min = -obb->mExtents;
    IceMaths::Matrix4x4 world = obb->mRot;
    world.SetTrans(obb->mCenter);
    IceMaths::Matrix4x4 invWorld;
    InvertPRMatrix(invWorld, world);
    IceMaths::Point dir = -(const IceMaths::Point&)__ml__Q28IceMaths9Matrix3x3CFRCQ28IceMaths5Point((const NxMat33*)&obb->mRot, *(const NxVec3*)normal);
    for (u32 i = 0; i < 2; i++) {
        const IceMaths::Point& end = (&segment->mP0)[i];
        IceMaths::Point local = end * invWorld;
        f32 tNear;
        f32 tFar;
        if (PxRaySlabRange(&min.x, &max.x, &local.x, &dir.x, &tNear, &tFar) != -1 && tNear < radius) {
            IceMaths::Point point = end - __ml__8IceMathsFfRCQ28IceMaths5Point(*normal, tNear);
            cache->addContact(capsule, box, tNear - radius, (const NxVec3&)point, *(const NxVec3*)normal, 0xFFFF, 0xFFFF);
        }
    }
}

// IceMaths::Matrix4x4's inline (empty) destructor, out of line; IceDynamicPruner2's
// octree queries destroy their 4x4s with it, HeightFieldShape's __sinit registers it for sMatrix4x4

// a point through a 4x4 (rows 0 - 2 the rotation, row 3 the translation)
IceMaths::Point IceMaths::Point::operator*(const Matrix4x4& mat) const
{
    return Point(x * mat.m[0][0] + y * mat.m[1][0] + z * mat.m[2][0] + mat.m[3][0],
                 x * mat.m[0][1] + y * mat.m[1][1] + z * mat.m[2][1] + mat.m[3][1],
                 x * mat.m[0][2] + y * mat.m[1][2] + z * mat.m[2][2] + mat.m[3][2]);
}

// s * p by value (ICE's friend operator*(float, const Point&)), out of line
extern "C" IceMaths::Point __ml__8IceMathsFfRCQ28IceMaths5Point(const IceMaths::Point& p, f32 s)
{
    return IceMaths::Point(s * p.x, s * p.y, s * p.z);
}

// the edge-edge contacts against the normal: each box edge cast back along the normal onto the capsule's
// segment; a hit is a contact at the depth plus the radius
extern "C" void PxBoxCapsuleEdgeContactsCrossing(CapsuleShapeCore* capsule, BoxShape* box, NearPhasePairCache* cache, void* context,
                            const IceMaths::Segment* segment, f32 radius, const IceMaths::OBB* obb,
                            const IceMaths::Point* normal)
{
    const udword* edges = obb->GetEdges();
    IceMaths::Point pts[8];
    obb->ComputePoints(pts);
    for (u32 i = 0; i < 12; i++) {
        NxVec3 p0 = *(const NxVec3*)&pts[*edges++];
        NxVec3 p1 = *(const NxVec3*)&pts[*edges++];
        edgeExtend(p0, p1);
        NxVec3 point;
        f32 t;
        if (EdgeEdgeContact__FRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRfRQ28IceMaths5Point((const IceMaths::Point*)&p0, (const IceMaths::Point*)&p1, &-*normal, &segment->mP0, &segment->mP1, &t,
                        (IceMaths::Point*)&point)) {
            cache->addContact(capsule, box, -(radius + t), point, *(const NxVec3*)normal, 0xFFFF, 0xFFFF);
        }
    }
}

// the same along the normal itself; a hit nearer than the radius is a contact
extern "C" void PxBoxCapsuleEdgeContactsApart(CapsuleShapeCore* capsule, BoxShape* box, NearPhasePairCache* cache, void* context,
                            const IceMaths::Segment* segment, f32 radius, const IceMaths::OBB* obb,
                            const IceMaths::Point* normal)
{
    const udword* edges = obb->GetEdges();
    IceMaths::Point pts[8];
    obb->ComputePoints(pts);
    for (u32 i = 0; i < 12; i++) {
        NxVec3 p0 = *(const NxVec3*)&pts[*edges++];
        NxVec3 p1 = *(const NxVec3*)&pts[*edges++];
        edgeExtend(p0, p1);
        NxVec3 point;
        f32 t;
        if (EdgeEdgeContact__FRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRfRQ28IceMaths5Point((const IceMaths::Point*)&p0, (const IceMaths::Point*)&p1, normal, &segment->mP0, &segment->mP1, &t,
                        (IceMaths::Point*)&point) &&
            t < radius) {
            cache->addContact(capsule, box, t - radius, point, *(const NxVec3*)normal, 0xFFFF, 0xFFFF);
        }
    }
}

// a box shape's contacts with a capsule shape: a ray capsule (flag 1) casts its segment at the box (raycast,
// one contact at the hit); else, within the radius of the box, apart (the closest points' normal and
// generateVFContacts) or crossing
extern "C" void contactBoxCapsule(BoxShape* box, Shape* shape, NearPhasePairCache* cache, void* context)
{
    CapsuleShapeCore* capsule = static_cast<CapsuleShapeCore*>(shape);
    NxRaycastHit hit;
    NxBox b;
    NxSegment segment;
    NxRay ray;
    IceMaths::Segment seg;
    NxVec3 dir;
    NxVec3 boxPoint;
    NxVec3 segPoint;
    NxVec3 normal;
    IceMaths::Point axis;
    // capsuleWorldSegment's statements in place
    capColumn(capsule->mAbsPose.rotation, 1, segment.end);
    capScaleIn(segment.end, capsule->mHalfHeight);
    segment.start = capNegZyx(segment.end);
    capAddIn(segment.start, capsule->mAbsPose.translation);
    capAddIn(segment.end, capsule->mAbsPose.translation);
    if (capsule->mFlags & 1) {
        dir = segment.computeDirection();
        f32 length = PxFastSqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
        if (length) {
            const f32 il = 1.0f / length;
            dir.x *= il;
            dir.y *= il;
            dir.z *= il;
        }
        ray.origin = segment.start;
        ray.direction = dir;
        if (box->raycast(&ray, length, 4, &hit, 0)) {
            cache->addContact(capsule, box, 0.0f, hit.worldImpact, hit.worldNormal, 0xFFFF, 0xFFFF);
        }
        return;
    }
    f32 radius = capsule->mRadius;
    b.center = box->mAbsPose.translation;
    b.extents = box->mDimensions;
    b.rotation = box->mAbsPose.rotation;
    f32 t;
    f32 dist = segmentBoxSqrDist__FRC9NxSegmentRC6NxVec3RC6NxVec3RC7NxMat33PfP6NxVec3(&segment, &b.center, &b.extents, &b.rotation, &t, &boxPoint);
    if (dist >= radius * radius) {
        return;
    }
    seg.mP0 = *(const IceMaths::Point*)&segment.start;
    seg.mP1 = *(const IceMaths::Point*)&segment.end;
    IceMaths::OBB obb;
    iceFromBox(obb, &b);
    if (dist != 0.0f) {
        segComputePointInto(segment, segPoint, t);
        NxVec3 r;
        b.rotation.multiply(boxPoint, r);
        add(boxPoint, r, b.center);
        normal.subtract(segPoint, boxPoint);
        f32 m = PxFastSqrt(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
        if (m) {
            const f32 il = 1.0f / m;
            normal.x *= il;
            normal.y *= il;
            normal.z *= il;
        }
        if (!m) {
            return;
        }
        PxBoxCapsuleEdgeContactsApart(capsule, box, cache, context, &seg, radius, &obb, (const IceMaths::Point*)&normal);
        generateVFContacts__FRC12CapsuleShapeRC8BoxShapeR18NearPhasePairCacheR13NPhaseContextRCQ28IceMaths7SegmentfRCQ28IceMaths3OBBRCQ28IceMaths5Point(
            capsule, box, cache, context, &seg, radius, &obb, (const IceMaths::Point*)&normal);
    } else if (PxCapsuleObbSeparatedAxes(seg, obb, 0, &axis, radius)) {
        PxBoxCapsuleEdgeContactsCrossing(capsule, box, cache, context, &seg, radius, &obb, &axis);
        generateVFContacts__FRC12CapsuleShapeRC8BoxShapeR18NearPhasePairCacheR13NPhaseContextRCQ28IceMaths7SegmentfRCQ28IceMaths3OBBRCQ28IceMaths5Point(
            capsule, box, cache, context, &seg, radius, &obb, &axis);
    }
}
