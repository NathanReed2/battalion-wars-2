// NpBoxShape.cpp: the box shape implementation: constructor, destructor and its members.

#include "physx/NxBounds3.h"
#include "physx/NxBox.h"
#include "physx/NxMat33.h"
#include "physx/NxMat34.h"
#include "physx/NxRay.h"
#include "physx/NxSphere.h"
#include "physx/NxUserAllocator.h"
#include "physx/NxVec3.h"
#include "physx/NpActor.h"
#include "physx/NpShapeDesc.h"
#include "physx/NpBoxShape.h"
#include "physx/Shape.h"
#include "physx/px_types.h"

extern "C" bool trylock__7NxMutexFv(u32 lock); // FPU.cpp, returns true
extern "C" bool unlock__7NxMutexFv(u32 lock); // FPU.cpp
#include "physx/NxMutexTryLock.h"

extern "C" char* getName(void* key);            // NpPhysicsSDK.cpp
extern "C" void setName__12NpPhysicsSDKFPCvPCc(void* key, char* name); // NpPhysicsSDK.cpp

// the actor implementation's pose
extern "C" NxMat34 npActorGetActor2World_API(NpActor* actor);
// Actor.cpp: product of two poses; mass properties of a box
extern "C" void PxAddBoxMassProperties(void* out, f32 factor, NxVec3* sizes, NxMat34* matrix); // Actor.cpp

// NpScene.cpp: the shape members of the NpShape base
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
extern "C" void saveToDesc__7NpShapeCFR11NxShapeDescPv(const NpShape&, NpShapeDesc&, u32 id);          // the common fields into a description
extern "C" void loadFromDesc__7NpShapeFRC11NxShapeDescPPv(NpShape&, const NpShapeDesc*, u32* id);    // the common fields from a description

// The box shape's description: the base's type fields are the box dimensions
class NpBoxShapeDesc : public NpShapeDesc {
};

inline void NpBoxShape::operator delete(void* block)
{
    gPxAllocator->free(block);
}

void NpBoxShape::setNvShape(Shape* shape)
{
    mCoreShape = shape;
    NxShapeInterface::mNvShape = shape;
}

NxActor* NpBoxShape::getActor()
{
    return mActor;
}

int NpBoxShape::getType()
{
    return mCoreShape->getShapeType();
}

void NpBoxShape::setGroup(u16 id)
{
    API_LOCK(lock, *this);
    mCoreShape->setGroup(id);
}

u16 NpBoxShape::getGroup()
{
    return mCoreShape->getGroup();
}

void NpBoxShape::getWorldBounds(NxBounds3& bounds)
{
    mCoreShape->getWorldBounds(&bounds);
}

// sets (on) or clears the flag bits in the core shape's flags. The trigger bits (7) are tested first; that
// test reads the flags without using them
void NpBoxShape::setFlag(int flag, int on)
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

bool NpBoxShape::getFlag(int flag) const
{
    return (mCoreShape->getFlags() & flag) != 0;
}

void NpBoxShape::setLocalPose(NxMat34& matrix)
{
    API_LOCK(lock, *this);
    setLocalPose__7NpShapeFRC7NxMat34(*this, &matrix);
}

void NpBoxShape::setLocalPosition(NxVec3& vector)
{
    API_LOCK(lock, *this);
    setLocalPosition__7NpShapeFRC6NxVec3(*this, &vector);
}

void NpBoxShape::setLocalOrientation(NxMat33& matrix3)
{
    API_LOCK(lock, *this);
    setLocalOrientation__7NpShapeFRC7NxMat33(*this, &matrix3);
}

void NpBoxShape::setGlobalPose(NxMat34& matrix)
{
    API_LOCK(lock, *this);
    setGlobalPose__7NpShapeFRC7NxMat34(*this, &matrix);
}

void NpBoxShape::setGlobalPosition(const NxVec3& vector)
{
    API_LOCK(lock, *this);
    setGlobalPosition__7NpShapeFRC6NxVec3(*this, &vector);
}

void NpBoxShape::setGlobalOrientation(const NxMat33& matrix3)
{
    API_LOCK(lock, *this);
    setGlobalOrientation__7NpShapeFRC7NxMat33(*this, &matrix3);
}

void NpBoxShape::setMaterial(u16 index)
{
    API_LOCK(lock, *this);
    mCoreShape->setMaterial(index);
}

u16 NpBoxShape::getMaterial()
{
    return mCoreShape->getMaterial();
}

void NpBoxShape::setSkinWidth(f32 amount)
{
    API_LOCK(lock, *this);
    mCoreShape->setSkinWidth(amount);
}

f32 NpBoxShape::getSkinWidth()
{
    return mCoreShape->getSkinWidth();
}

void NpBoxShape::setCCDSkeleton(NxCCDSkeleton* other)
{
    API_LOCK(lock, *this);
    ::setCCDSkeleton(*this, other);
}

// the CCD skeleton, none without one
NxCCDSkeleton* NpBoxShape::getCCDSkeleton()
{
    if (mCoreShape->getCCDSkeleton()) {
        return ((NxCCDSkeleton*)mCoreShape->getCCDSkeleton())->getNxCCDSkeleton();
    }
    return 0;
}

char* NpBoxShape::getName()
{
    return ::getName(this);
}

void NpBoxShape::setName(char* name)
{
    API_LOCK(lock, *this);
    setName__12NpPhysicsSDKFPCvPCc(this, name);
}

NxMat34 NpBoxShape::getLocalPose() const
{
    return getLocalPose__7NpShapeCFv(*this);
}

NxVec3 NpBoxShape::getLocalPosition()
{
    return getLocalPosition__7NpShapeCFv(*this);
}

NxMat33 NpBoxShape::getLocalOrientation()
{
    return getLocalOrientation__7NpShapeCFv(*this);
}

NxMat34 NpBoxShape::getGlobalPose()
{
    return getGlobalPose__7NpShapeCFv(*this);
}

NxVec3 NpBoxShape::getGlobalPosition() const
{
    return getGlobalPosition__7NpShapeCFv(*this);
}

NxMat33 NpBoxShape::getGlobalOrientation() const
{
    return getGlobalOrientation__7NpShapeCFv(*this);
}

bool NpBoxShape::raycast(NxRay& ray, int flags, NxRaycastHit& dest, int mask, f32 limit)
{
    return mCoreShape->raycast(&ray, limit, flags, &dest, mask);
}

bool NpBoxShape::checkOverlapSphere(NxSphere& sphere)
{
    return mCoreShape->checkOverlapSphere(&sphere);
}

bool NpBoxShape::checkOverlapOBB(NxBox& box)
{
    return mCoreShape->checkOverlapOBB(&box);
}

bool NpBoxShape::checkOverlapAABB(NxBounds3& bounds)
{
    return mCoreShape->checkOverlapAABB(&bounds);
}

bool NpBoxShape::checkOverlapCapsule(NxCapsule& capsule)
{
    return mCoreShape->checkOverlapCapsule(&capsule);
}

void NpBoxShape::setGroupsMask(NxGroupsMask& mask)
{
    API_LOCK(lock, *this);
    mCoreShape->setGroupsMask(&mask);
}

NxGroupsMask NpBoxShape::getGroupsMask()
{
    return mCoreShape->getGroupsMask();
}

NpBoxShape::NpBoxShape()
{
}

NpBoxShape::~NpBoxShape()
{
}

// the description save: the dimensions, then the common fields
void NpBoxShape::saveToDesc(NpBoxShapeDesc& desc) const
{
    API_LOCK(lock, *this);
    NxVec3 dims = mCoreShape->getDimensions();
    desc.paramX = dims.x;
    desc.paramY = dims.y;
    desc.paramZ = dims.z;
    saveToDesc__7NpShapeCFR11NxShapeDescPv(*this, desc, NxShapeInterface::userData);
}

void NpBoxShape::setDimensions(NxVec3& sizes)
{
    API_LOCK(lock, *this);
    mCoreShape->setDimensions(&sizes);
}

NxVec3 NpBoxShape::getDimensions() const
{
    return mCoreShape->getDimensions();
}

// the world box
void NpBoxShape::getWorldOBB(NxBox& box) const
{
    NxMat34 world = PxMultiplyMat34(npActorGetActor2World_API(static_cast<NpActor*>(mActor)), getLocalPose());
    box.center.x = world.translation.x;
    box.center.y = world.translation.y;
    box.center.z = world.translation.z;
    box.rotation = world.rotation;
    NxVec3 sizes = mCoreShape->getDimensions();
    box.extents.x = sizes.x;
    box.extents.y = sizes.y;
    box.extents.z = sizes.z;
}

// the shape's common fields from the description, then its name
bool NpBoxShape::loadDesc(const NpShapeDesc* desc)
{
    loadFromDesc__7NpShapeFRC11NxShapeDescPPv(*this, desc, &this->NxShapeInterface::userData);
    setName__12NpPhysicsSDKFPCvPCc(this, (char*)desc->userDataAndName[1]);
    return true;
}

bool NpBoxShape::addTensorContribution(void* record) const
{
    NxMat34 localPose = getLocalPose();
    NxVec3 sizes = mCoreShape->getDimensions();
    PxAddBoxMassProperties(record, 1.0f, &sizes, &localPose);
    return true;
}

