// NpCapsuleShape: the capsule shape implementation: constructor, destructor and the methods.

#include "physx/NxBounds3.h"
#include "physx/NxBox.h"
#include "physx/NxCapsule.h"
#include "physx/NxMat33.h"
#include "physx/NxMat34.h"
#include "physx/NxRay.h"
#include "physx/NxSphere.h"
#include "physx/NxUserAllocator.h"
#include "physx/NxVec3.h"
#include "physx/NpCapsuleShape.h"
#include "physx/NpShapeDesc.h"
#include "physx/Shape.h"
#include "physx/px_types.h"

extern "C" bool trylock__7NxMutexFv(u32 lock); // FPU, returns true
extern "C" bool unlock__7NxMutexFv(u32 lock); // FPU
#include "physx/NxMutexTryLock.h"

extern "C" char* getName(void* key);            // NpPhysicsSDK.cpp
extern "C" void setName__12NpPhysicsSDKFPCvPCc(void* key, char* name); // NpPhysicsSDK.cpp

// Actor.cpp: mass properties of a cylinder
extern "C" void PxAddCylinderMassProperties(void* out, f32 factor, f32 size, f32 halfLength, int direction, NxMat34* matrix);

// NpScene: the shape methods of the secondary base
extern "C" void setLocalPose__7NpShapeFRC7NxMat34(NpShape& shape, NxMat34* matrix);
extern "C" void setLocalPosition__7NpShapeFRC6NxVec3(NpShape& shape, NxVec3* vector);
extern "C" void setLocalOrientation__7NpShapeFRC7NxMat33(NpShape& shape, NxMat33* matrix3);
extern "C" void setGlobalPose__7NpShapeFRC7NxMat34(NpShape& shape, NxMat34* matrix);
extern "C" void setGlobalPosition__7NpShapeFRC6NxVec3(NpShape& shape, const NxVec3* vector);
extern "C" void setGlobalOrientation__7NpShapeFRC7NxMat33(NpShape& shape, const NxMat33* matrix3);
extern "C" NxMat34 getLocalPose__7NpShapeCFv(const NpShape& shape);
extern "C" NxVec3 getLocalPosition__7NpShapeCFv(const NpShape& shape);
extern "C" NxMat33 getLocalOrientation__7NpShapeCFv(const NpShape& shape);
extern "C" NxMat34 getGlobalPose__7NpShapeCFv(const NpShape& shape);
extern "C" NxVec3 getGlobalPosition__7NpShapeCFv(const NpShape& shape);
extern "C" NxMat33 getGlobalOrientation__7NpShapeCFv(const NpShape& shape);
extern "C" void setCCDSkeleton(NpShape& shape, NxCCDSkeleton* other);
extern "C" void saveToDesc__7NpShapeCFR11NxShapeDescPv(const NpShape&, NpShapeDesc&, u32 id);     // the common fields into a description
extern "C" void loadFromDesc__7NpShapeFRC11NxShapeDescPPv(NpShape&, const NpShapeDesc*, u32* id);    // the common fields from a description

// The capsule shape's description: the fields after the base's are the radius, the height
// and the flags word
class NpCapsuleShapeDesc : public NpShapeDesc {
};

inline void NpCapsuleShape::operator delete(void* block)
{
    gPxAllocator->free(block);
}

void NpCapsuleShape::setNvShape(Shape* shape)
{
    mCoreShape = shape;
    NxShapeInterface::mNvShape = shape;
}

NxActor* NpCapsuleShape::getActor()
{
    return mActor;
}

int NpCapsuleShape::getType()
{
    return mCoreShape->getShapeType();
}

void NpCapsuleShape::setGroup(u16 id)
{
    API_LOCK(lock, *this);
    mCoreShape->setGroup(id);
}

u16 NpCapsuleShape::getGroup()
{
    return mCoreShape->getGroup();
}

void NpCapsuleShape::getWorldBounds(NxBounds3& bounds)
{
    mCoreShape->getWorldBounds(&bounds);
}

// sets (on) or clears the flag bits in the core shape's flags. The trigger bits (7) are tested first; that
// test reads the flags without using them
void NpCapsuleShape::setFlag(int flag, int on)
{
    API_LOCK(lock, *this);
    if ((flag & 7) && (!on || (mCoreShape->getFlags() & 7)) && !on) {
        mCoreShape->getFlags();
    }
    if (on) {
        mCoreShape->setFlags(flag | mCoreShape->getFlags());
    } else {
        mCoreShape->setFlags(~flag & mCoreShape->getFlags());
    }
}

bool NpCapsuleShape::getFlag(int flag) const
{
    return (mCoreShape->getFlags() & flag) != 0;
}

void NpCapsuleShape::setLocalPose(NxMat34& matrix)
{
    API_LOCK(lock, *this);
    setLocalPose__7NpShapeFRC7NxMat34(*this, &matrix);
}

void NpCapsuleShape::setLocalPosition(NxVec3& vector)
{
    API_LOCK(lock, *this);
    setLocalPosition__7NpShapeFRC6NxVec3(*this, &vector);
}

void NpCapsuleShape::setLocalOrientation(NxMat33& matrix3)
{
    API_LOCK(lock, *this);
    setLocalOrientation__7NpShapeFRC7NxMat33(*this, &matrix3);
}

void NpCapsuleShape::setGlobalPose(NxMat34& matrix)
{
    API_LOCK(lock, *this);
    setGlobalPose__7NpShapeFRC7NxMat34(*this, &matrix);
}

void NpCapsuleShape::setGlobalPosition(const NxVec3& vector)
{
    API_LOCK(lock, *this);
    setGlobalPosition__7NpShapeFRC6NxVec3(*this, &vector);
}

void NpCapsuleShape::setGlobalOrientation(const NxMat33& matrix3)
{
    API_LOCK(lock, *this);
    setGlobalOrientation__7NpShapeFRC7NxMat33(*this, &matrix3);
}

void NpCapsuleShape::setMaterial(u16 index)
{
    API_LOCK(lock, *this);
    mCoreShape->setMaterial(index);
}

u16 NpCapsuleShape::getMaterial()
{
    return mCoreShape->getMaterial();
}

void NpCapsuleShape::setSkinWidth(f32 amount)
{
    API_LOCK(lock, *this);
    mCoreShape->setSkinWidth(amount);
}

f32 NpCapsuleShape::getSkinWidth()
{
    return mCoreShape->getSkinWidth();
}

void NpCapsuleShape::setCCDSkeleton(NxCCDSkeleton* other)
{
    API_LOCK(lock, *this);
    ::setCCDSkeleton(*this, other);
}

// the CCD skeleton (the core's), none without one
NxCCDSkeleton* NpCapsuleShape::getCCDSkeleton()
{
    if (mCoreShape->getCCDSkeleton()) {
        return ((NxCCDSkeleton*)mCoreShape->getCCDSkeleton())->getNxCCDSkeleton();
    }
    return 0;
}

char* NpCapsuleShape::getName()
{
    return ::getName(this);
}

void NpCapsuleShape::setName(char* name)
{
    API_LOCK(lock, *this);
    setName__12NpPhysicsSDKFPCvPCc(this, name);
}

NxMat34 NpCapsuleShape::getLocalPose() const
{
    return getLocalPose__7NpShapeCFv(*this);
}

NxVec3 NpCapsuleShape::getLocalPosition()
{
    return getLocalPosition__7NpShapeCFv(*this);
}

NxMat33 NpCapsuleShape::getLocalOrientation()
{
    return getLocalOrientation__7NpShapeCFv(*this);
}

NxMat34 NpCapsuleShape::getGlobalPose()
{
    return getGlobalPose__7NpShapeCFv(*this);
}

NxVec3 NpCapsuleShape::getGlobalPosition() const
{
    return getGlobalPosition__7NpShapeCFv(*this);
}

NxMat33 NpCapsuleShape::getGlobalOrientation() const
{
    return getGlobalOrientation__7NpShapeCFv(*this);
}

bool NpCapsuleShape::raycast(NxRay& ray, int flags, NxRaycastHit& dest, int mask, f32 limit)
{
    return mCoreShape->raycast(&ray, limit, flags, &dest, mask);
}

bool NpCapsuleShape::checkOverlapSphere(NxSphere& sphere)
{
    return mCoreShape->checkOverlapSphere(&sphere);
}

bool NpCapsuleShape::checkOverlapOBB(NxBox& box)
{
    return mCoreShape->checkOverlapOBB(&box);
}

bool NpCapsuleShape::checkOverlapAABB(NxBounds3& bounds)
{
    return mCoreShape->checkOverlapAABB(&bounds);
}

bool NpCapsuleShape::checkOverlapCapsule(NxCapsule& capsule)
{
    return mCoreShape->checkOverlapCapsule(&capsule);
}

void NpCapsuleShape::setGroupsMask(NxGroupsMask& mask)
{
    API_LOCK(lock, *this);
    mCoreShape->setGroupsMask(&mask);
}

NxGroupsMask NpCapsuleShape::getGroupsMask()
{
    return mCoreShape->getGroupsMask();
}

NpCapsuleShape::NpCapsuleShape()
{
}

NpCapsuleShape::~NpCapsuleShape()
{
}

// the description save: the radius, the height and the flags word, then the common fields
void NpCapsuleShape::saveToDesc(NpCapsuleShapeDesc& desc) const
{
    API_LOCK(lock, *this);
    desc.paramX = mCoreShape->getRadius();
    desc.paramY = mCoreShape->getHeight();
    desc.capsuleFlags = mCoreShape->getCapsuleFlags();
    saveToDesc__7NpShapeCFR11NxShapeDescPv(*this, desc, NxShapeInterface::userData);
}

void NpCapsuleShape::setDimensions(f32 size, f32 span)
{
    API_LOCK(lock, *this);
    mCoreShape->setRadius(size);
    mCoreShape->setHeight(span);
}

void NpCapsuleShape::setRadius(f32 size)
{
    API_LOCK(lock, *this);
    mCoreShape->setRadius(size);
}

void NpCapsuleShape::setHeight(f32 span)
{
    API_LOCK(lock, *this);
    mCoreShape->setHeight(span);
}

f32 NpCapsuleShape::getRadius()
{
    return mCoreShape->getRadius();
}

f32 NpCapsuleShape::getHeight() const
{
    return mCoreShape->getHeight();
}

void NpCapsuleShape::getWorldCapsule(NxCapsule& capsule) const
{
    mCoreShape->getWorldCapsule(&capsule);
}

// the shape's common fields from the description, then its name
bool NpCapsuleShape::loadDesc(const NpShapeDesc* desc)
{
    loadFromDesc__7NpShapeFRC11NxShapeDescPPv(*this, desc, &this->NxShapeInterface::userData);
    setName__12NpPhysicsSDKFPCvPCc(this, (char*)desc->userDataAndName[1]);
    return true;
}

bool NpCapsuleShape::addTensorContribution(void* record) const
{
    f32 size = mCoreShape->getRadius();
    NxMat34 localPose = getLocalPose();
    PxAddCylinderMassProperties(record, 1.0f, size, 0.5f * mCoreShape->getHeight() + size, 1, &localPose);
    return true;
}
