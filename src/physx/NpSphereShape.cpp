// NpSphereShape: the sphere shape.

#include "physx/NxQuatOps.h"
#include "physx/Joint.h"
#include "physx/NxBounds3.h"
#include "physx/NxBox.h"
#include "physx/NxCapsule.h"
#include "physx/NxMat33.h"
#include "physx/NxMat34.h"
#include "physx/NxPlane.h"
#include "physx/NxRay.h"
#include "physx/NxSphere.h"
#include "physx/NxUserAllocator.h"
#include "physx/NxVec3.h"
#include "physx/NpActor.h"
#include "physx/NpInternalThread.h"
#include "physx/NpShapeDesc.h"
#include "physx/NpJointDesc.h"
#include "physx/NxSceneDesc.h"
#include "physx/NxActorDesc.h"
#include "physx/NxShapeDesc.h"
#include "physx/NpMaterial.h"
#include "physx/NpPhysicsSDK.h"
#include "physx/NpPlaneShape.h"
#include "physx/NpRevoluteJoint.h"
#include "physx/NpD6Joint.h"
#include "physx/NvJointD6Desc.h"
#include "physx/NxMatInline.h"
#include "physx/NpScene.h"
#include "physx/NxCCDSkeleton.h"
#include "physx/NpSphereShape.h"
#include "physx/PhysicsThread.h"
#include "physx/BodyState.h"
#include "physx/Material.h"
#include "physx/Shape.h"
#include "physx/Scene.h"
#include "physx/px_libc.h"
#include "physx/px_types.h"
#include "physx/NpSceneStats.h"

extern "C" bool trylock__7NxMutexFv(u32 lock); // FPU, returns true
extern "C" bool unlock__7NxMutexFv(u32 lock); // FPU
#include "physx/NxMutexTryLock.h"

extern "C" char* getName(const void* key);              // NpPhysicsSDK.cpp: name table lookup
extern "C" void setName__12NpPhysicsSDKFPCvPCc(void* key, char* name);   // Observable: name table store

// Shape base (NpShape), NpScene
extern "C" void setLocalPose__7NpShapeFRC7NxMat34(NpShape&, const NxMat34&);
extern "C" void setLocalPosition__7NpShapeFRC6NxVec3(NpShape&, NxVec3&);
extern "C" void setLocalOrientation__7NpShapeFRC7NxMat33(NpShape&, const NxMat33&);
extern "C" void setGlobalPose__7NpShapeFRC7NxMat34(NpShape&, const NxMat34&);
extern "C" void setGlobalPosition__7NpShapeFRC6NxVec3(NpShape&, const NxVec3&);
extern "C" void setGlobalOrientation__7NpShapeFRC7NxMat33(NpShape&, const NxMat33&);
extern "C" NxMat34 getLocalPose__7NpShapeCFv(const NpShape&);
extern "C" NxVec3 getLocalPosition__7NpShapeCFv(const NpShape&);
extern "C" NxMat33 getLocalOrientation__7NpShapeCFv(const NpShape&);
extern "C" NxMat34 getGlobalPose__7NpShapeCFv(const NpShape&); // below
extern "C" NxVec3 getGlobalPosition__7NpShapeCFv(const NpShape&); // below
extern "C" NxMat33 getGlobalOrientation__7NpShapeCFv(const NpShape&); // below
extern "C" void setCCDSkeleton(NpShape&, NxCCDSkeleton*);
extern "C" void saveToDesc__7NpShapeCFR11NxShapeDescPv(const NpShape&, NpShapeDesc&, u32 id);          // the common fields into a description
extern "C" void loadFromDesc__7NpShapeFRC11NxShapeDescPPv(NpShape&, const NpShapeDesc*, u32* id);    // the common fields from a description
extern "C" NxMat34 npActorGetActor2World_API(NpActor* actor); // NpActor: the actor's pose
extern "C" NxMat33 multiply(const NxMat33& first, const NxMat33& second); // Actor.cpp: the product

// Joint base (NpJoint)
extern "C" void getGlobalAxis__7NpJointCFR6NxVec3(const NpJoint&, NxVec3* result);
extern "C" void getGlobalAnchor__7NpJointCFR6NxVec3(NpJoint&, NxVec3* result);
extern "C" void setGlobalAnchor__7NpJointFRC6NxVec3(NpJoint&, const NxVec3&);
extern "C" void npJointSetGlobalAxis(NpJoint&, const NxVec3&);
extern "C" void setBreakable__7NpJointFff(NpJoint&, f32, f32);
extern "C" int addLimitPlane__7NpJointFRC6NxVec3RC6NxVec3(NpJoint&, NxVec3&, NxVec3&);
extern "C" NxScene* getNpScene__7NpJointFv(NpJoint&);
extern "C" void loadFromDesc__7NpJointFRC11NxJointDescR11NvJointDescRC19NvJointRevoluteDesc(NpJoint&, const NpJointDesc&, NvJointDesc&, const void* typed); // the description load
extern "C" void saveToDesc__7NpJointFR11NxJointDescPv(NpJoint&, NpJointDesc&, u32 user);                            // the description save

// The array's size and capacity through accessors (NxArray size() / capacity())
template <class T, class A>
static inline u32 sizeOf(const NxArray<T, A>& array)
{
    return array.mEnd - array.mBegin;
}

template <class T, class A>
static inline u32 capacityOf(const NxArray<T, A>& array)
{
    return array.mBegin == 0 ? 0 : (u32)(array.mCapacityEnd - array.mBegin);
}

// The growth with the copy's end bound first, through its own pointer
template <class T>
static inline void copyEndFirst(T* to, T* last, T* first)
{
    for (T* p = first; p != last; p++) {
        *to++ = *p;
    }
}

template <class T, class A>
static inline void reserveB(NxArray<T, A>& array, u32 capacity)
{
    if (capacityOf(array) < capacity) {
        T* block = NxArray<T, A>::allocate(capacity);
        copyEndFirst(block, array.mEnd, array.mBegin);
        for (T* element = array.mBegin; element != array.mEnd; element++) {
            element->~T();
        }
        if (array.mBegin) {
            NxArray<T, A>::deallocate(array.mBegin);
        }
        array.mCapacityEnd = block + capacity;
        array.mEnd = block + (array.mEnd - array.mBegin);
        array.mBegin = block;
    }
}

template <class T, class A>
static inline void pushBackB(NxArray<T, A>& array, const T& value)
{
    if (array.mCapacityEnd <= array.mEnd) {
        reserveB(array, (sizeOf(array) + 1) * 2);
    }
    *array.mEnd = value;
    array.mEnd++;
}

struct InertiaTensorComputer; // Actor.cpp: mass properties
extern "C" void PxAddSphereMassProperties(InertiaTensorComputer* out, f32 density, f32 size, const NxMat34* pose); // Actor.cpp

inline void NpSphereShape::operator delete(void* block)
{
    gPxAllocator->free(block);
}

// Sphere shape

void NpSphereShape::setNvShape(Shape* shape)
{
    mCoreShape = shape;
    NxShapeInterface::mNvShape = shape;
}

NxActor* NpSphereShape::getActor()
{
    return mActor;
}

int NpSphereShape::getType()
{
    return mCoreShape->getShapeType();
}

void NpSphereShape::setGroup(u16 id)
{
    API_LOCK(lock, *this);
    mCoreShape->setGroup(id);
}

u16 NpSphereShape::getGroup()
{
    return mCoreShape->getGroup();
}

void NpSphereShape::getWorldBounds(NxBounds3& out)
{
    mCoreShape->getWorldBounds(&out);
}

void NpSphereShape::setFlag(int bits, int on)
{
    API_LOCK(lock, *this);
    if (bits & 7) {
        // the trigger bits (7) are tested, with nothing done in either case
        if (on && !(mCoreShape->getFlags() & 7)) {
        } else if (!on && (mCoreShape->getFlags() & 7)) {
        }
    }
    if (on) {
        mCoreShape->setFlags(bits | mCoreShape->getFlags());
    } else {
        mCoreShape->setFlags(~bits & mCoreShape->getFlags());
    }
}

bool NpSphereShape::getFlag(int bits) const
{
    return (mCoreShape->getFlags() & bits) != 0;
}

void NpSphereShape::setLocalPose(NxMat34& matrix)
{
    API_LOCK(lock, *this);
    setLocalPose__7NpShapeFRC7NxMat34(*this, matrix);
}

void NpSphereShape::setLocalPosition(NxVec3& vector)
{
    API_LOCK(lock, *this);
    setLocalPosition__7NpShapeFRC6NxVec3(*this, vector);
}

void NpSphereShape::setLocalOrientation(NxMat33& rotation)
{
    API_LOCK(lock, *this);
    setLocalOrientation__7NpShapeFRC7NxMat33(*this, rotation);
}

void NpSphereShape::setGlobalPose(NxMat34& pose)
{
    API_LOCK(lock, *this);
    setGlobalPose__7NpShapeFRC7NxMat34(*this, pose);
}

void NpSphereShape::setGlobalPosition(const NxVec3& vector)
{
    API_LOCK(lock, *this);
    setGlobalPosition__7NpShapeFRC6NxVec3(*this, vector);
}

void NpSphereShape::setGlobalOrientation(const NxMat33& rotation)
{
    API_LOCK(lock, *this);
    setGlobalOrientation__7NpShapeFRC7NxMat33(*this, rotation);
}

void NpSphereShape::setMaterial(u16 index)
{
    API_LOCK(lock, *this);
    mCoreShape->setMaterial(index);
}

u16 NpSphereShape::getMaterial()
{
    return mCoreShape->getMaterial();
}

void NpSphereShape::setSkinWidth(f32 amount)
{
    API_LOCK(lock, *this);
    mCoreShape->setSkinWidth(amount);
}

f32 NpSphereShape::getSkinWidth()
{
    return mCoreShape->getSkinWidth();
}

void NpSphereShape::setCCDSkeleton(NxCCDSkeleton* skeleton)
{
    API_LOCK(lock, *this);
    ::setCCDSkeleton(*this, skeleton);
}

NxCCDSkeleton* NpSphereShape::getCCDSkeleton()
{
    if (mCoreShape->getCCDSkeleton()) {
        return ((NxCCDSkeleton*)mCoreShape->getCCDSkeleton())->getNxCCDSkeleton();
    }
    return 0;
}

char* NpSphereShape::getName()
{
    return ::getName(this);
}

void NpSphereShape::setName(char* name)
{
    API_LOCK(lock, *this);
    setName__12NpPhysicsSDKFPCvPCc(this, name);
}

NxMat34 NpSphereShape::getLocalPose() const
{
    return getLocalPose__7NpShapeCFv(*this);
}

NxVec3 NpSphereShape::getLocalPosition()
{
    return getLocalPosition__7NpShapeCFv(*this);
}

NxMat33 NpSphereShape::getLocalOrientation()
{
    return getLocalOrientation__7NpShapeCFv(*this);
}

NxMat34 NpSphereShape::getGlobalPose()
{
    return getGlobalPose__7NpShapeCFv(*this);
}

NxVec3 NpSphereShape::getGlobalPosition() const
{
    return getGlobalPosition__7NpShapeCFv(*this);
}

NxMat33 NpSphereShape::getGlobalOrientation() const
{
    return getGlobalOrientation__7NpShapeCFv(*this);
}

bool NpSphereShape::raycast(NxRay& ray, int flags, NxRaycastHit& dest, int mask, f32 limit)
{
    return mCoreShape->raycast(&ray, limit, flags, &dest, mask);
}

bool NpSphereShape::checkOverlapSphere(NxSphere& sphere)
{
    return mCoreShape->checkOverlapSphere(&sphere);
}

bool NpSphereShape::checkOverlapOBB(NxBox& box)
{
    return mCoreShape->checkOverlapOBB(&box);
}

bool NpSphereShape::checkOverlapAABB(NxBounds3& area)
{
    return mCoreShape->checkOverlapAABB(&area);
}

bool NpSphereShape::checkOverlapCapsule(NxCapsule& capsule)
{
    return mCoreShape->checkOverlapCapsule(&capsule);
}

void NpSphereShape::setGroupsMask(NxGroupsMask& groups)
{
    API_LOCK(lock, *this);
    mCoreShape->setGroupsMask(&groups);
}

NxGroupsMask NpSphereShape::getGroupsMask()
{
    return mCoreShape->getGroupsMask();
}

NpSphereShape::NpSphereShape()
{
}

NpSphereShape::~NpSphereShape()
{
}

// The sphere shape's description: the radius after the common fields
class NpSphereShapeDesc : public NpShapeDesc {
};

// the description save: the radius, then the common fields
void NpSphereShape::saveToDesc(NpSphereShapeDesc& desc) const
{
    API_LOCK(lock, *this);
    desc.paramX = mCoreShape->getRadius();
    saveToDesc__7NpShapeCFR11NxShapeDescPv(*this, desc, NxShapeInterface::userData);
}

void NpSphereShape::setRadius(f32 size)
{
    API_LOCK(lock, *this);
    mCoreShape->setRadius(size);
}

f32 NpSphereShape::getRadius()
{
    return mCoreShape->getRadius();
}

void NpSphereShape::getWorldSphere(NxSphere& sphere) const
{
    mCoreShape->computeWorldSphere(&sphere);
}

// the shape's common fields from the description, then its name
bool NpSphereShape::loadDesc(const NpShapeDesc* desc)
{
    loadFromDesc__7NpShapeFRC11NxShapeDescPPv(*this, desc, &this->NxShapeInterface::userData);
    setName__12NpPhysicsSDKFPCvPCc(this, (char*)desc->userDataAndName[1]);
    return true;
}

bool NpSphereShape::addTensorContribution(void* record) const
{
    const NxMat34& localPose = getLocalPose();
    PxAddSphereMassProperties((InertiaTensorComputer*)record, 1.0f, mCoreShape->getRadius(), &localPose);
    return true;
}
