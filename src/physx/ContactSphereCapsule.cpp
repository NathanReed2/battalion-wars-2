// ContactSphereCapsule.cpp: a sphere against a capsule.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/JointRows.h"
#include "physx/NxMatInline.h"
#include "physx/NxVecInline.h"

// the radius as an inline getter: a sum of two getters loads the right one first
static inline f32 radiusOf(const SphereShape* sphere)
{
    return sphere->mRadius;
}

static inline f32 radiusOf(const CapsuleShape* capsule)
{
    return capsule->mRadius;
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

// NxSegment::computeDirection (the SDK's inline)
static inline void segComputeDirection(const NxSegment& segment, NxVec3& dir)
{
    dir = nxVecMinus(segment.end, segment.start);
}

// NxSegment::computePoint / computeDirection (the SDK's inlines)
static inline void segComputePoint(const NxSegment& segment, NxVec3& point, f32 t)
{
    point = nxVecPlus(segment.start, nxScaledBy(t, nxVecMinus(segment.end, segment.start)));
}

// a sphere against a capsule (the segment's squared distance to the centre against the radii's sum squared)
bool intersectSphereCapsule(const NxSphere& sphere, const NxCapsule& capsule)
{
    f32 r = sphere.radius + capsule.radius;
    return PxSegmentPointDistanceSq((const NxSegment*)&capsule, &sphere.center, 0) < r * r;
}

// a sphere shape against a capsule shape (the capsule's axis is its pose's second column, half the height long)
extern "C" bool triggerSphereCapsule(SphereShape* sphere, CapsuleShape* capsule)
{
    NxSegment segment;
    capsuleWorldSegment(capsule, segment);
    f32 r = radiusOf(sphere) + radiusOf(capsule);
    return PxSegmentPointDistanceSq(&segment, &sphere->mAbsPose.translation, 0) < r * r;
}

// a sphere shape's contacts with a capsule shape: for a capsule with flag bit 0, the sphere's ray test along
// the capsule's segment (one contact at the hit); else, the segment within the radii's sum of the centre, one contact
// on the sphere's surface towards the segment's closest point
extern "C" void contactSphereCapsule(SphereShape* sphere, Shape* shape, NearPhasePairCache* cache)
{
    CapsuleShape* capsule = static_cast<CapsuleShape*>(shape);
    NxSegment segment;
    capsuleWorldSegment(capsule, segment);
    if (capsule->mCapsuleFlags & 1) {
        NxVec3 dir;
        segComputeDirection(segment, dir);
        f32 length = planeNormalize(dir);
        NxRay ray;
        ray.origin = segment.start;
        ray.direction = dir;
        NxRaycastHit hit;
        if (sphere->raycast(&ray, length, 4, &hit, 0)) {
            cache->addContact(capsule, sphere, 0.0f, hit.worldImpact, hit.worldNormal, 0xFFFF, 0xFFFF);
        }
    } else {
        f32 capsuleRadius = capsule->mRadius;
        f32 sphereRadius = sphere->mRadius;
        f32 radii = sphereRadius + capsuleRadius;
        f32 t;
        f32 distSq = PxSegmentPointDistanceSq(&segment, &sphere->mAbsPose.translation, &t);
        if (distSq < radii * radii) {
            NxVec3 point;
            segComputePoint(segment, point, t);
            NxVec3 normal = point - sphere->mAbsPose.translation;
            if (planeNormalize(normal)) {
                point = nxVecPlus(nxVecScaled(normal, sphereRadius), sphere->mAbsPose.translation);
                cache->addContact(capsule, sphere, PxFastSqrt(distSq) - radii, point, normal, 0xFFFF, 0xFFFF);
            }
        }
    }
}
