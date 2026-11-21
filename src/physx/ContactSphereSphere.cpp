// ContactSphereSphere.cpp: two spheres.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/JointRows.h"
#include "physx/NxMatInline.h"
#include "physx/NxVecInline.h"

// scale with the components as locals first
static inline void scaleOrdered(NxVec3& result, const NxVec3& v, f32 s)
{
    f32 x = v.x * s;
    f32 y = v.y * s;
    f32 z = v.z * s;
    result.x = x;
    result.y = y;
    result.z = z;
}

// subtract with the components computed y, x, z
static inline void subtractYxzDeclXyz(NxVec3& result, const NxVec3& a, const NxVec3& b)
{
    f32 x, y, z;
    y = a.y - b.y;
    x = a.x - b.x;
    z = a.z - b.z;
    result.x = x;
    result.y = y;
    result.z = z;
}

// the radius as an inline getter: a sum of two getters loads the right one first
static inline f32 radiusOf(const SphereShape* sphere)
{
    return sphere->mRadius;
}

static inline f32 radiusOf(const CapsuleShape* capsule)
{
    return capsule->mRadius;
}

// a sphere against a sphere
extern "C" bool intersectSphereSphere__FRC8NxSphereRC8NxSphere(const NxSphere* a, const NxSphere* b)
{
    NxVec3 d;
    subtractYxzDeclXyz(d, b->center, a->center);
    f32 distSq = d.x * d.x + d.y * d.y + d.z * d.z;
    f32 r = a->radius + b->radius;
    return distSq < r * r;
}

// two sphere shapes
extern "C" bool triggerSphereSphere(SphereShape* a, SphereShape* b)
{
    f32 centreY = b->mAbsPose.translation.y;
    NxVec3 d;
    d.x = b->mAbsPose.translation.x - a->mAbsPose.translation.x;
    d.y = centreY - a->mAbsPose.translation.y;
    d.z = b->mAbsPose.translation.z - a->mAbsPose.translation.z;
    f32 distSq = d.x * d.x + d.y * d.y + d.z * d.z;
    f32 radiusB = b->mRadius;
    f32 radiusA = a->mRadius;
    f32 r = radiusA + radiusB;
    return distSq < r * r;
}

// two sphere shapes' contact: along the centres' direction from the second, at the first's surface
extern "C" void contactSphereSphere(Shape* shapeA, Shape* shapeB, NearPhasePairCache* cache)
{
    SphereShape* a = static_cast<SphereShape*>(shapeA);
    SphereShape* b = static_cast<SphereShape*>(shapeB);
    NxVec3 d = NxVec3(b->mAbsPose.translation.x - a->mAbsPose.translation.x, b->mAbsPose.translation.y - a->mAbsPose.translation.y,
                      b->mAbsPose.translation.z - a->mAbsPose.translation.z);
    f32 r = radiusOf(a) + radiusOf(b);
    f32 lengthSq = d.x * d.x + d.y * d.y + d.z * d.z;
    if (!(lengthSq < r * r)) {
        return;
    }
    if (lengthSq <= 1e-5f) {
        return;
    }
    f32 length = PxFastSqrt(lengthSq);
    f32 inv = 1.0f / length;
    d.x *= inv;
    d.y *= inv;
    d.z *= inv;
    NxVec3 point;
    NxVec3 offset;
    f32 radius = a->mRadius;
    scaleOrdered(offset, d, radius);
    sum(point, offset, a->mAbsPose.translation);
    cache->addContact(b, a, length - r, point, d, 0xFFFF, 0xFFFF);
}
