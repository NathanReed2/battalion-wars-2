// ContactPlaneSphere.cpp: a plane against a sphere.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/JointRows.h"
#include "physx/NxMatInline.h"
#include "physx/NxVecInline.h"

// a sphere shape touching or below a plane shape (the plane's normal . centre + d - radius <= 0)
extern "C" bool triggerPlaneSphere(const PlaneShape* plane, const SphereShape* sphere)
{
    const NxVec3& c = sphere->mAbsPose.translation;
    const NxVec3& n = plane->mPlane.normal;
    f32 radius = sphere->mRadius;
    return c.x * n.x + c.y * n.y + c.z * n.z + plane->mPlane.distance - radius <= 0.0f;
}

// a sphere shape's contact with a plane shape: the deepest point (the centre less the normal times the radius)
// and the plane's normal, with no materials
extern "C" void contactPlaneSphere(PlaneShape* plane, SphereShape* sphere, NearPhasePairCache* cache)
{
    const NxVec3& c = sphere->mAbsPose.translation;
    const NxVec3& n = plane->mPlane.normal;
    f32 r = sphere->mRadius;
    f32 separation = nxDot(c, n) + plane->mPlane.distance - r;
    if (separation <= 0.0f) {
        NxVec3 point = nxVecMinus(c, nxVecScaled(n, r));
        cache->addContact(sphere, plane, separation, point, plane->mPlane.normal, 0xFFFF, 0xFFFF);
    }
}
