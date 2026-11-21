// ContactSphereBox.cpp: a sphere against a box.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/JointRows.h"
#include "physx/NxMatInline.h"
#include "physx/NxVecInline.h"

extern "C" inline f32 absInline__6NxMathFf(f32 a);                                             // NxMath::abs

extern "C" bool contactSphereBox__FRC8NxSphereRC5NxBoxR6NxVec3R6NxVec3Rf(const NxSphere* sphere, const NxBox* box, NxVec3* point, NxVec3* normal, f32* depth); // sphere into box

// NxMat33 * v
inline NxVec3 NxMat33::operator*(const NxVec3& v) const
{
    f32 z, y, x;
    x = m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z;
    y = m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z;
    z = m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z;
    return NxVec3(x, y, z);
}

// NxMath::abs
extern "C" inline f32 absInline__6NxMathFf(f32 a)
{
    return fabsf(a);
}

// a sphere against a box: the centre in the box's space clamped to the extents; inside, or the clamped point within
// the radius
extern "C" bool contactSphereBox__FRC8NxSphereRC5NxBox(const NxSphere* sphere, const NxBox* box)
{
    NxVec3 d;
    NxVec3 local;
    NxVec3 closest;
    NxVec3 diff;
    subtract(d, sphere->center, box->center);
    const NxMat33& m = box->rotation;
    local.x = m.m[0][0] * d.x + m.m[1][0] * d.y + m.m[2][0] * d.z;
    local.y = m.m[0][1] * d.x + m.m[1][1] * d.y + m.m[2][1] * d.z;
    local.z = m.m[0][2] * d.x + m.m[1][2] * d.y + m.m[2][2] * d.z;
    bool outside = false;
    if (local.x < -box->extents.x) {
        local.x = -box->extents.x;
        outside = true;
    } else if (local.x > box->extents.x) {
        outside = true;
        local.x = box->extents.x;
    }
    if (local.y < -box->extents.y) {
        local.y = -box->extents.y;
        outside = true;
    } else if (local.y > box->extents.y) {
        outside = true;
        local.y = box->extents.y;
    }
    if (local.z < -box->extents.z) {
        local.z = -box->extents.z;
        outside = true;
    } else if (local.z > box->extents.z) {
        outside = true;
        local.z = box->extents.z;
    }
    if (outside) {
        m.multiply(local, closest);
        differenceZyxDeclXyz(diff, d, closest);
        f32 radius = sphere->radius;
        if (diff.x * diff.x + diff.y * diff.y + diff.z * diff.z > radius * radius) {
            return false;
        }
    }
    return true;
}

// a sphere shape against a box shape
extern "C" bool triggerSphereBox(SphereShape* sphere, BoxShape* box)
{
    f32 radius = sphere->mRadius;
    NxSphere s;
    s.center = sphere->mAbsPose.translation;
    s.radius = radius;
    NxBox b;
    b.center = box->mAbsPose.translation;
    b.extents = box->mDimensions;
    b.rotation = box->mAbsPose.rotation;
    return contactSphereBox__FRC8NxSphereRC5NxBox(&s, &b);
}

// a sphere against a box (intersectSphereBox): the centre in the box's frame clamped to the box;
// outside it, false beyond the radius, else the box point, the normal towards the centre and the depth (distance less
// the radius); inside, the centre, the normal of the nearest face and that face's depth less the radius
extern "C" bool contactSphereBox__FRC8NxSphereRC5NxBoxR6NxVec3R6NxVec3Rf(const NxSphere* sphere, const NxBox* box, NxVec3* point, NxVec3* normal, f32* depth)
{
    NxVec3 delta = sphere->center - box->center;
    NxVec3 dRot;
    box->rotation.multiplyByTranspose(delta, dRot);
    bool outside = false;
    if (dRot.x < -box->extents.x) {
        outside = true;
        dRot.x = -box->extents.x;
    } else if (dRot.x > box->extents.x) {
        outside = true;
        dRot.x = box->extents.x;
    }
    if (dRot.y < -box->extents.y) {
        outside = true;
        dRot.y = -box->extents.y;
    } else if (dRot.y > box->extents.y) {
        outside = true;
        dRot.y = box->extents.y;
    }
    if (dRot.z < -box->extents.z) {
        outside = true;
        dRot.z = -box->extents.z;
    } else if (dRot.z > box->extents.z) {
        outside = true;
        dRot.z = box->extents.z;
    }
    if (outside) {
        *point = nxMatTimes(box->rotation, dRot);
        *normal = nxVecMinus(delta, *point);
        f32 lenSq = normal->x * normal->x + normal->y * normal->y + normal->z * normal->z;
        if (lenSq > sphere->radius * sphere->radius) {
            return false;
        }
        *depth = PxFastSqrt(lenSq);
        f32 il = 1.0f / *depth;
        normal->x *= il;
        normal->y *= il;
        normal->z *= il;
        point->x += box->center.x;
        point->y += box->center.y;
        point->z += box->center.z;
        *depth -= sphere->radius;
        return true;
    }
    NxVec3 locNorm;
    NxVec3 absRot(absInline__6NxMathFf(dRot.x), absInline__6NxMathFf(dRot.y), absInline__6NxMathFf(dRot.z));
    NxVec3 distToSurface = nxVecMinus(box->extents, absRot);
    if (distToSurface.y < distToSurface.x) {
        if (distToSurface.y < distToSurface.z) {
            locNorm.y = dRot.y > 0.0f ? 1.0f : -1.0f;
            locNorm.x = 0.0f;
            locNorm.z = 0.0f;
            *depth = -distToSurface.y;
        } else {
            locNorm.z = dRot.z > 0.0f ? 1.0f : -1.0f;
            locNorm.x = 0.0f;
            locNorm.y = 0.0f;
            *depth = -distToSurface.z;
        }
    } else {
        if (distToSurface.x < distToSurface.z) {
            locNorm.x = dRot.x > 0.0f ? 1.0f : -1.0f;
            locNorm.y = 0.0f;
            locNorm.z = 0.0f;
            *depth = -distToSurface.x;
        } else {
            locNorm.z = dRot.z > 0.0f ? 1.0f : -1.0f;
            locNorm.x = 0.0f;
            locNorm.y = 0.0f;
            *depth = -distToSurface.z;
        }
    }
    *point = sphere->center;
    *normal = nxMatTimes(box->rotation, locNorm);
    *depth -= sphere->radius;
    return true;
}

// a sphere shape's contact with a box shape
extern "C" void contactSphereBox(SphereShape* sphere, BoxShape* box, NearPhasePairCache* cache)
{
    NxBox b;
    NxVec3 point;
    NxVec3 normal;
    NxSphere s;
    f32 depth;
    f32 radius = sphere->mRadius;
    s.center = sphere->mAbsPose.translation;
    s.radius = radius;
    b.center = box->mAbsPose.translation;
    b.extents = box->mDimensions;
    b.rotation = box->mAbsPose.rotation;
    if (contactSphereBox__FRC8NxSphereRC5NxBoxR6NxVec3R6NxVec3Rf(&s, &b, &point, &normal, &depth)) {
        cache->addContact(sphere, box, depth, point, normal, 0xFFFF, 0xFFFF);
    }
}
