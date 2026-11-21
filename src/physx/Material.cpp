// Material.cpp: a material (its descriptor's restitution, friction and anisotropy kept).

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

// to = from, read before written
static inline void set(NxVec3& to, const NxVec3& from)
{
    f32 x = from.x;
    f32 y = from.y;
    f32 z = from.z;
    to.x = x;
    to.y = y;
    to.z = z;
}

// the core material

inline void Material::operator delete(void* block)
{
    gPxAllocator->free(block);
}

inline void* Material::operator new(unsigned long size, int type)
{
    return gPxAllocator->malloc(size, type);
}

Material::Material(u16 index)
{
    mNxMaterial = 0;
    mMaterialIndex = index;
    mNextFree = 0;
}

Material::~Material()
{
    if (mDesc.spring) {
        gPxAllocator->free(mDesc.spring);
        mDesc.spring = 0;
    }
}

u16 Material::getMaterialIndex()
{
    return mMaterialIndex;
}

void Material::loadFromDesc(const NxMaterialDesc& desc)
{
    if (mDesc.spring) {
        gPxAllocator->free(mDesc.spring);
        mDesc.spring = 0;
    }
    mDesc = desc;
    if (mDesc.spring) {
        mDesc.spring = (NvMaterialSpringDesc*)gPxAllocator->malloc(sizeof(NvMaterialSpringDesc), 0);
        memcpy(mDesc.spring, desc.spring, sizeof(NvMaterialSpringDesc));
    } else {
        mDesc.spring = 0;
    }
}

// the spring block stays the material's own.
void Material::saveToDesc(NxMaterialDesc& desc) const
{
    desc = mDesc;
    desc.spring = 0;
}

void Material::setDynamicFriction(f32 value)
{
    mDesc.dynamicFriction = value;
}

f32 Material::getDynamicFriction() const
{
    return mDesc.dynamicFriction;
}

void Material::setStaticFriction(f32 value)
{
    mDesc.staticFriction = value;
}

f32 Material::getStaticFriction() const
{
    return mDesc.staticFriction;
}

void Material::setRestitution(f32 value)
{
    mDesc.restitution = value;
}

f32 Material::getRestitution() const
{
    return mDesc.restitution;
}

void Material::setDynamicFrictionV(f32 value)
{
    mDesc.dynamicFrictionV = value;
}

f32 Material::getDynamicFrictionV() const
{
    return mDesc.dynamicFrictionV;
}

void Material::setStaticFrictionV(f32 value)
{
    mDesc.staticFrictionV = value;
}

f32 Material::getStaticFrictionV() const
{
    return mDesc.staticFrictionV;
}

void Material::setDirOfAnisotropy(const NxVec3& dir)
{
    set(mDesc.dirOfAnisotropy, dir);
}

NxVec3 Material::getDirOfAnisotropy() const
{
    return mDesc.dirOfAnisotropy;
}

void Material::setFlags(u32 flags)
{
    mDesc.flags = flags;
}

u32 Material::getFlags() const
{
    return mDesc.flags;
}

void Material::setFrictionCombineMode(int mode)
{
    mDesc.frictionCombineMode = mode;
}

int Material::getFrictionCombineMode() const
{
    return mDesc.frictionCombineMode;
}

void Material::setRestitutionCombineMode(int mode)
{
    mDesc.restitutionCombineMode = mode;
}

int Material::getRestitutionCombineMode() const
{
    return mDesc.restitutionCombineMode;
}

void Material::setSpring(const NvMaterialSpringDesc& spring)
{
    if (!mDesc.spring) {
        mDesc.spring = (NvMaterialSpringDesc*)gPxAllocator->malloc(sizeof(NvMaterialSpringDesc), 0);
    }
    memcpy(mDesc.spring, &spring, sizeof(NvMaterialSpringDesc));
}

NvMaterialSpringDesc Material::getSpring() const
{
    if (mDesc.spring) {
        return *mDesc.spring;
    }
    NvMaterialSpringDesc none;
    return none;
}

void Material::setNxMaterial(NxMaterial* material)
{
    mNxMaterial = reinterpret_cast<NxMaterial*>(material);
}

NxMaterial* Material::getNxMaterial()
{
    return mNxMaterial;
}
