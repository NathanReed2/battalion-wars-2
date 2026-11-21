// MaterialCombiner.cpp: two shapes' materials combined (restitution, friction, anisotropic friction) by their combine
// modes.

#include "physx/NxQuatOps.h"
#include "physx/AxisConstraint.h"
#include "physx/Joint.h"
#include "physx/Material.h"
#include "physx/NearPhasePairCache.h"
#include "physx/NxMat33.h"
#include "physx/NxMat34.h"
#include "physx/NxQuat.h"
#include "physx/NxUserAllocator.h"
#include "physx/NxVec3.h"
#include "physx/NxVecOps.h"
#include "physx/PhysicsSDK.h"
#include "physx/NxContactStreamIterator.h"
#include "physx/NxShapeInterface.h"
#include "physx/Body.h"
#include "physx/CapsuleShape.h"
#include "physx/NPhaseContext.h"
#include "physx/Shape.h"
#include "physx/Scene.h"
#include "physx/SIP.h"
#include "physx/px_libc.h"
#include "physx/px_types.h"
#include "game/net/placement_new.h"
#include "physx/JointRows.h"
#include "physx/JointBodies.h" // isFixed, bodiesFixed
#include "physx/NxVecInline.h"
#include "physx/NxMatInline.h"

extern "C" void PxNormalToTangents(const NxVec3* normal, NxVec3* tangent0, NxVec3* tangent1); // Observable.cpp

// The description of the scene's material of an index; an index out of range takes the default material 0.
static inline const NxMaterialDesc& materialDesc(Scene& scene, u16 index, u32 count)
{
    if (index >= count) {
        index = 0;
    }
    return scene.mMaterials.mBegin[index]->mDesc;
}

static inline void scaleVector(NxVec3& v, f32 s)
{
    v.x *= s;
    v.y *= s;
    v.z *= s;
}

static inline int combineMode(int mode0, int mode1)
{
    return mode0 < mode1 ? mode1 : mode0;
}

static inline f32 clamp01(f32& value)
{
    if (value > 1.0f) {
        value = 1.0f;
    }
    if (value < 0.0f) {
        value = 0.0f;
    }
    return value;
}
extern "C" NxMat33 multiply(const NxMat33& first, const NxMat33& second); // Actor.cpp: the product
extern "C" f32 PxFastSqrt(f32 x);                                                            // IceContainer.cpp: the square root

// the pair's materials are the low and the high half of materials (their descriptions by reference, as
// combineFriction)
void MaterialCombiner::combineRestitution(Scene& scene, u32 materials, CombinedRestitution& result)
{
    u32 count;
    u16 index0 = materials;
    u16 index1 = materials >> 16;
    count = scene.mMaterials.mEnd - scene.mMaterials.mBegin;
    const NxMaterialDesc& desc0 = materialDesc(scene, index0, count);
    const NxMaterialDesc& desc1 = materialDesc(scene, index1, count);
    result.restitution = combine(desc0.restitution, desc1.restitution,
                                 combineMode(desc0.restitutionCombineMode, desc1.restitutionCombineMode));
    result.flags = (desc0.flags | desc1.flags) & 4;
}

// The averages chained (`a = b = 0.5f * (a + b)`); tangent0 scaled in place.
void MaterialCombiner::combineFriction(Scene& scene, Shape** shapes, u32 materials, f32 scale, const NxVec3& normal,
                                       CombinedMaterial& result, NxVec3& tangent0, NxVec3& tangent1)
{
    u16 index0 = materials;
    u16 index1 = materials >> 16;
    u32 count = scene.mMaterials.mEnd - scene.mMaterials.mBegin;
    const NxMaterialDesc& desc0 = materialDesc(scene, index0, count);
    const NxMaterialDesc& desc1 = materialDesc(scene, index1, count);
    result.flags = (desc0.flags | desc1.flags) & 0x30;
    if (scale > 0.0f) {
        if ((desc0.flags & 1) || (desc1.flags & 1)) {
            // the more anisotropic material decides
            if (desc1.flags == 0) {
                combineAnisotropicFriction(*shapes[0], desc0, desc1, scale, result);
            } else if (desc0.flags == 0) {
                combineAnisotropicFriction(*shapes[1], desc1, desc0, scale, result);
            } else {
                f32 spread0 = fabsf(desc0.dynamicFriction - desc0.dynamicFrictionV);
                f32 spread1 = fabsf(desc1.dynamicFriction - desc1.dynamicFrictionV);
                if (spread0 > spread1) {
                    combineAnisotropicFriction(*shapes[0], desc0, desc1, scale, result);
                } else {
                    combineAnisotropicFriction(*shapes[1], desc1, desc0, scale, result);
                }
            }
            tangent0 = nxCross(result.dirOfAnisotropy, normal);
            f32 length = PxFastSqrt(nxDot(tangent0, tangent0));
            if (length > 0.01f) {
                f32 inverse = 1.0f / length;
                scaleVector(tangent0, inverse);
                tangent1 = nxCross(normal, tangent0);
                result.flags |= 1;
            } else {
                PxNormalToTangents(&normal, &tangent0, &tangent1);
                result.staticFriction = result.staticFrictionV = 0.5f * (result.staticFriction + result.staticFrictionV);
                result.dynamicFriction = result.dynamicFrictionV = 0.5f * (result.dynamicFriction + result.dynamicFrictionV);
            }
        } else {
            f32 dynamicFriction = gPhysicsParameterValues[5] * combine(desc0.dynamicFriction, desc1.dynamicFriction,
                                                            combineMode(desc0.frictionCombineMode, desc1.frictionCombineMode));
            result.dynamicFriction = dynamicFriction;
            if (dynamicFriction > 1.0f) {
                result.dynamicFriction = 1.0f;
            }
            if (result.dynamicFriction < 0.0f) {
                result.dynamicFriction = 0.0f;
            }
            f32 staticFriction = gPhysicsParameterValues[6] * combine(desc0.staticFriction, desc1.staticFriction,
                                                           combineMode(desc0.frictionCombineMode, desc1.frictionCombineMode));
            if (staticFriction < result.dynamicFriction) {
                staticFriction = result.dynamicFriction;
            }
            staticFriction = scale * staticFriction;
            result.dynamicFrictionV = result.dynamicFriction;
            result.staticFriction = staticFriction;
            result.staticFrictionV = staticFriction;
            if (0.0f == staticFriction + result.dynamicFriction) {
                result.flags |= 0x10;
            }
            PxNormalToTangents(&normal, &tangent0, &tangent1);
        }
    } else {
        result.flags |= 0x10;
    }
}

// anisotropic's direction in world space through shape's pose; other's frictions averaged when it is
// anisotropic too.
void MaterialCombiner::combineAnisotropicFriction(const Shape& shape, const NxMaterialDesc& anisotropic,
                                                  const NxMaterialDesc& other, f32 scale, CombinedMaterial& result)
{
    f32 otherStatic;
    f32 otherDynamic;
    if (other.flags & 1) {
        otherDynamic = 0.5f * (other.dynamicFriction + other.dynamicFrictionV);
        otherStatic = 0.5f * (other.staticFriction + other.staticFrictionV);
    } else {
        otherDynamic = other.dynamicFriction;
        otherStatic = other.staticFriction;
    }
    shape.mAbsPose.rotation.multiply(anisotropic.dirOfAnisotropy, result.dirOfAnisotropy);
    int mode = combineMode(anisotropic.frictionCombineMode, other.frictionCombineMode);
    result.dynamicFriction = gPhysicsParameterValues[5] * combine(anisotropic.dynamicFriction, otherDynamic, mode);
    result.dynamicFrictionV = gPhysicsParameterValues[5] * combine(anisotropic.dynamicFrictionV, otherDynamic, mode);
    clamp01(result.dynamicFriction);
    clamp01(result.dynamicFrictionV);
    f32 staticFriction = gPhysicsParameterValues[6] * combine(anisotropic.staticFriction, otherStatic, mode);
    f32 staticFrictionV = gPhysicsParameterValues[6] * combine(anisotropic.staticFrictionV, otherStatic, mode);
    if (staticFriction < result.dynamicFriction) {
        staticFriction = result.dynamicFriction;
    }
    if (staticFrictionV < result.dynamicFrictionV) {
        staticFrictionV = result.dynamicFrictionV;
    }
    result.staticFriction = scale * staticFriction;
    result.staticFrictionV = scale * staticFrictionV;
}

f32 MaterialCombiner::combine(f32 a, f32 b, int mode)
{
    switch (mode) {
    case NX_CM_AVERAGE:
        return 0.5f * (a + b);
    case NX_CM_MIN:
        return a >= b ? b : a;
    case NX_CM_MULTIPLY:
        return a * b;
    default:  // NX_CM_MAX
        return a >= b ? a : b;
    }
}
