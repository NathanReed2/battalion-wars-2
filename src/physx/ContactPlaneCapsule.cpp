// ContactPlaneCapsule.cpp: a plane against a capsule.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/JointRows.h"
#include "physx/NxMatInline.h"
#include "physx/NxVecInline.h"

// The capsule's world segment (its end negated)
static inline void capsuleWorldSegmentOrdered(CapsuleShapeCore* shape, NxSegment* segment)
{
    shape->mAbsPose.rotation.getColumn(1, segment->end);
    capScaleIn(segment->end, shape->mHalfHeight);
    segment->start = capNegZyx(segment->end);
    capAddIn(segment->start, shape->mAbsPose.translation);
    capAddIn(segment->end, shape->mAbsPose.translation);
}

inline void NxMat33::getColumn(int col, NxVec3& v) const
{
    v.x = m[0][col];
    v.y = m[1][col];
    v.z = m[2][col];
}

static inline f32 capRadius(const CapsuleShapeCore* shape)
{
    return shape->mRadius;
}

// NxVec3::normalize, the magnitude returned
static inline f32 planeNormalize(NxVec3& v)
{
    f32 m = PxFastSqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (m) {
        const f32 il = 1.0f / m;
        v.x *= il;
        v.y *= il;
        v.z *= il;
    }
    return m;
}

// NxPlane::distance(p): p.dot(normal) + d
static inline f32 planeDistanceTo(const NxPlane& plane, const NxVec3& p)
{
    return nxDot(p, plane.normal) + plane.distance;
}

// NxSegment::computeDirection (the SDK's inline)
static inline void segComputeDirection(const NxSegment& segment, NxVec3& dir)
{
    dir = nxVecMinus(segment.end, segment.start);
}

// the plane shape's world plane
static inline const NxPlane& worldPlane(const PlaneShape* p)
{
    return p->mPlane;
}

// NxMat33 * v
inline NxVec3 NxMat33::operator*(const NxVec3& v) const
{
    f32 z, y, x;
    x = m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z;
    y = m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z;
    z = m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z;
    return NxVec3(x, y, z);
}

// a capsule touching or below a plane: either end's distance from the plane under the radius
extern "C" bool intersectPlaneCapsule__FRC9NxCapsuleRC7NxPlane(const NxCapsule* capsule, const NxPlane* plane)
{
    if (planeDistanceTo(*plane, capsule->start) < capsule->radius) {
        return true;
    }
    return planeDistanceTo(*plane, capsule->end) < capsule->radius;
}

// a plane shape against a capsule shape
extern "C" bool triggerPlaneCapsule(PlaneShape* plane, CapsuleShapeCore* capsule)
{
    NxCapsule world;
    capsuleWorldSegmentOrdered(capsule, (NxSegment*)&world);
    world.radius = capsule->mRadius;
    return intersectPlaneCapsule__FRC9NxCapsuleRC7NxPlane(&world, &plane->mPlane);
}

// a plane shape's contacts with a capsule shape: for a capsule with flag bit 0, the plane's ray test along its
// segment (one contact at the hit, depth 0); else each end within the radius of the plane (the end less the normal times
// its distance, the distance less the radius as the separation)
extern "C" void contactPlaneCapsule(PlaneShape* plane, Shape* shape, NearPhasePairCache* cache)
{
    CapsuleShapeCore* capsule = static_cast<CapsuleShapeCore*>(shape);
    f32 radius = capRadius(capsule);
    NxSegment segment;
    capsuleWorldSegment(capsule, &segment);
    if (capsule->mFlags & 1) {
        NxVec3 dir;
        segComputeDirection(segment, dir);
        f32 length = planeNormalize(dir);
        NxRay ray;
        ray.origin = segment.start;
        ray.direction = dir;
        NxRaycastHit hit;
        if (plane->raycast(&ray, length, 0, &hit, 0)) {
            cache->addContact(capsule, plane, 0.0f, hit.worldImpact, plane->mPlane.normal, 0xFFFF, 0xFFFF);
        }
    } else {
        const NxPlane& pl = plane->mPlane;
        f32 d0 = planeDistanceTo(pl, segment.start);
        f32 d1 = planeDistanceTo(pl, segment.end);
        if (d0 < radius) {
            cache->addContact(capsule, plane, d0 - radius, nxVecMinus(segment.start, nxScaledBy(d0, pl.normal)), pl.normal,
                              0xFFFF, 0xFFFF);
        }
        if (d1 < radius) {
            cache->addContact(capsule, plane, d1 - radius, nxVecMinus(segment.end, nxScaledBy(d1, worldPlane(plane).normal)),
                              worldPlane(plane).normal, 0xFFFF, 0xFFFF);
        }
    }
}
