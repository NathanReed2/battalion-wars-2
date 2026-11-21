// NpMaterial: the material implementation; every interface method forwards to the core material.

#include "physx/NxUserAllocator.h"
#include "physx/NpMaterial.h"
#include "physx/NpScene.h"
#include "physx/Material.h"
#include "physx/px_types.h"

extern "C" bool trylock__7NxMutexFv(u32 lock); // FPU, returns true
extern "C" bool unlock__7NxMutexFv(u32 lock); // FPU
#include "physx/NxMutexTryLock.h"

inline void NpMaterial::operator delete(void* block)
{
    gPxAllocator->free(block);
}

NpMaterial::NpMaterial(Material* core, u16 index, NpScene* scene)
    : mScene(scene)
{
    mCoreMaterial = core;
    mMaterialIndex = index;
    core->setNxMaterial(reinterpret_cast<NxMaterial*>(static_cast<NxMaterial*>(this)));
    ReadWriteMutex::mWriteLock = mScene->ReadWriteMutex::mWriteLock;
    ReadWriteMutex::mApiLock = mScene->ReadWriteMutex::mApiLock;
}

NpMaterial::~NpMaterial()
{
}

u16 NpMaterial::getMaterialIndex()
{
    return mMaterialIndex;
}

void NpMaterial::loadFromDesc(const NxMaterialDesc& desc)
{
    API_LOCK(lock, *this);
    mCoreMaterial->loadFromDesc(desc);
}

void NpMaterial::saveToDesc(NxMaterialDesc& desc) const
{
    mCoreMaterial->saveToDesc(desc);
}

NxScene* NpMaterial::getScene()
{
    return mScene;
}

void NpMaterial::setDynamicFriction(f32 value)
{
    API_LOCK(lock, *this);
    mCoreMaterial->setDynamicFriction(value);
}

f32 NpMaterial::getDynamicFriction() const
{
    return mCoreMaterial->getDynamicFriction();
}

void NpMaterial::setStaticFriction(f32 value)
{
    API_LOCK(lock, *this);
    mCoreMaterial->setStaticFriction(value);
}

f32 NpMaterial::getStaticFriction() const
{
    return mCoreMaterial->getStaticFriction();
}

void NpMaterial::setRestitution(f32 value)
{
    API_LOCK(lock, *this);
    mCoreMaterial->setRestitution(value);
}

f32 NpMaterial::getRestitution() const
{
    return mCoreMaterial->getRestitution();
}

void NpMaterial::setDynamicFrictionV(f32 value)
{
    API_LOCK(lock, *this);
    mCoreMaterial->setDynamicFrictionV(value);
}

f32 NpMaterial::getDynamicFrictionV() const
{
    return mCoreMaterial->getDynamicFrictionV();
}

void NpMaterial::setStaticFrictionV(f32 value)
{
    API_LOCK(lock, *this);
    mCoreMaterial->setStaticFrictionV(value);
}

f32 NpMaterial::getStaticFrictionV() const
{
    return mCoreMaterial->getStaticFrictionV();
}

void NpMaterial::setDirOfAnisotropy(NxVec3& block)
{
    API_LOCK(lock, *this);
    mCoreMaterial->setDirOfAnisotropy(block);
}

NxVec3 NpMaterial::getDirOfAnisotropy() const
{
    return mCoreMaterial->getDirOfAnisotropy();
}

void NpMaterial::setFlags(int value)
{
    API_LOCK(lock, *this);
    mCoreMaterial->setFlags(value);
}

int NpMaterial::getFlags() const
{
    return mCoreMaterial->getFlags();
}

void NpMaterial::setFrictionCombineMode(int value)
{
    API_LOCK(lock, *this);
    mCoreMaterial->setFrictionCombineMode(value);
}

int NpMaterial::getFrictionCombineMode()
{
    return mCoreMaterial->getFrictionCombineMode();
}

void NpMaterial::setRestitutionCombineMode(int value)
{
    API_LOCK(lock, *this);
    mCoreMaterial->setRestitutionCombineMode(value);
}

int NpMaterial::getRestitutionCombineMode()
{
    return mCoreMaterial->getRestitutionCombineMode();
}

void NpMaterial::setSpring(NvMaterialSpringDesc& block)
{
    API_LOCK(lock, *this);
    mCoreMaterial->setSpring(block);
}

NvMaterialSpringDesc NpMaterial::getSpring() const
{
    return mCoreMaterial->getSpring();
}
