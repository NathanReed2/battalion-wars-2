// NpPlaneShape: the plane shape.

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

extern "C" bool trylock__7NxMutexFv(u32 lock); // FPU.cpp; returns true
extern "C" bool unlock__7NxMutexFv(u32 lock); // FPU.cpp
#include "physx/NxMutexTryLock.h"

extern "C" char* getName(const void* key);              // NpPhysicsSDK.cpp: name table lookup
extern "C" void setName__12NpPhysicsSDKFPCvPCc(void* key, char* name);   // Observable.cpp: name table store

// Shape base (NpShape, part of each Np shape), NpScene.cpp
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

// Joint base (NpJoint, part of each Np joint)
extern "C" void getGlobalAxis__7NpJointCFR6NxVec3(const NpJoint&, NxVec3* result);
extern "C" void getGlobalAnchor__7NpJointCFR6NxVec3(NpJoint&, NxVec3* result);
extern "C" void setGlobalAnchor__7NpJointFRC6NxVec3(NpJoint&, const NxVec3&);
extern "C" void npJointSetGlobalAxis(NpJoint&, const NxVec3&);
extern "C" void setBreakable__7NpJointFff(NpJoint&, f32, f32);
extern "C" int addLimitPlane__7NpJointFRC6NxVec3RC6NxVec3(NpJoint&, NxVec3&, NxVec3&);
extern "C" NxScene* getNpScene__7NpJointFv(NpJoint&);
extern "C" void loadFromDesc__7NpJointFRC11NxJointDescR11NvJointDescRC19NvJointRevoluteDesc(NpJoint&, const NpJointDesc&, NvJointDesc&, const void* typed); // the description load
extern "C" void saveToDesc__7NpJointFR11NxJointDescPv(NpJoint&, NpJointDesc&, u32 user);                            // the description save

// The array's size and capacity through accessors (the SDK's NxArray size() / capacity())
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

// Plane shape

void NpPlaneShape::setNvShape(Shape* core)
{
    mCoreShape = core;
    NxShapeInterface::mNvShape = core;
}

NxActor* NpPlaneShape::getActor()
{
    return mActor;
}

int NpPlaneShape::getType()
{
    return mCoreShape->getShapeType();
}

void NpPlaneShape::setGroup(u16 id)
{
    API_LOCK(lock, *this);
    mCoreShape->setGroup(id);
}

u16 NpPlaneShape::getGroup()
{
    return mCoreShape->getGroup();
}

void NpPlaneShape::getWorldBounds(NxBounds3& out)
{
    mCoreShape->getWorldBounds(&out);
}

void NpPlaneShape::setFlag(int bits, int on)
{
    API_LOCK(lock, *this);
    if (bits & 7) {
        // the test of the trigger bits (7) is kept, its two branches compiled to nothing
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

bool NpPlaneShape::getFlag(int bits) const
{
    return (mCoreShape->getFlags() & bits) != 0;
}

void NpPlaneShape::setLocalPose(NxMat34& pose)
{
    API_LOCK(lock, *this);
    setLocalPose__7NpShapeFRC7NxMat34(*this, pose);
}

void NpPlaneShape::setLocalPosition(NxVec3& vector)
{
    API_LOCK(lock, *this);
    setLocalPosition__7NpShapeFRC6NxVec3(*this, vector);
}

void NpPlaneShape::setLocalOrientation(NxMat33& rotation)
{
    API_LOCK(lock, *this);
    setLocalOrientation__7NpShapeFRC7NxMat33(*this, rotation);
}

void NpPlaneShape::setGlobalPose(NxMat34& pose)
{
    API_LOCK(lock, *this);
    setGlobalPose__7NpShapeFRC7NxMat34(*this, pose);
}

void NpPlaneShape::setGlobalPosition(const NxVec3& vector)
{
    API_LOCK(lock, *this);
    setGlobalPosition__7NpShapeFRC6NxVec3(*this, vector);
}

void NpPlaneShape::setGlobalOrientation(const NxMat33& rotation)
{
    API_LOCK(lock, *this);
    setGlobalOrientation__7NpShapeFRC7NxMat33(*this, rotation);
}

void NpPlaneShape::setMaterial(u16 index)
{
    API_LOCK(lock, *this);
    mCoreShape->setMaterial(index);
}

u16 NpPlaneShape::getMaterial()
{
    return mCoreShape->getMaterial();
}

void NpPlaneShape::setSkinWidth(f32 amount)
{
    API_LOCK(lock, *this);
    mCoreShape->setSkinWidth(amount);
}

f32 NpPlaneShape::getSkinWidth()
{
    return mCoreShape->getSkinWidth();
}

void NpPlaneShape::setCCDSkeleton(NxCCDSkeleton* object)
{
    API_LOCK(lock, *this);
    ::setCCDSkeleton(*this, object);
}

NxCCDSkeleton* NpPlaneShape::getCCDSkeleton()
{
    if (mCoreShape->getCCDSkeleton()) {
        return ((NxCCDSkeleton*)mCoreShape->getCCDSkeleton())->getNxCCDSkeleton();
    }
    return 0;
}

char* NpPlaneShape::getName()
{
    return ::getName(this);
}

void NpPlaneShape::setName(char* name)
{
    API_LOCK(lock, *this);
    setName__12NpPhysicsSDKFPCvPCc(this, name);
}

NxMat34 NpPlaneShape::getLocalPose() const
{
    return getLocalPose__7NpShapeCFv(*this);
}

NxVec3 NpPlaneShape::getLocalPosition()
{
    return getLocalPosition__7NpShapeCFv(*this);
}

NxMat33 NpPlaneShape::getLocalOrientation()
{
    return getLocalOrientation__7NpShapeCFv(*this);
}

NxMat34 NpPlaneShape::getGlobalPose()
{
    return getGlobalPose__7NpShapeCFv(*this);
}

NxVec3 NpPlaneShape::getGlobalPosition() const
{
    return getGlobalPosition__7NpShapeCFv(*this);
}

NxMat33 NpPlaneShape::getGlobalOrientation() const
{
    return getGlobalOrientation__7NpShapeCFv(*this);
}

inline void NpPlaneShape::operator delete(void* block)
{
    gPxAllocator->free(block);
}

bool NpPlaneShape::raycast(NxRay& ray, int flags, NxRaycastHit& dest, int mask, f32 limit)
{
    return mCoreShape->raycast(&ray, limit, flags, &dest, mask);
}

bool NpPlaneShape::checkOverlapSphere(NxSphere& sphere)
{
    return mCoreShape->checkOverlapSphere(&sphere);
}

bool NpPlaneShape::checkOverlapOBB(NxBox& box)
{
    return mCoreShape->checkOverlapOBB(&box);
}

bool NpPlaneShape::checkOverlapAABB(NxBounds3& area)
{
    return mCoreShape->checkOverlapAABB(&area);
}

bool NpPlaneShape::checkOverlapCapsule(NxCapsule& capsule)
{
    return mCoreShape->checkOverlapCapsule(&capsule);
}

void NpPlaneShape::setGroupsMask(NxGroupsMask& groups)
{
    API_LOCK(lock, *this);
    mCoreShape->setGroupsMask(&groups);
}

NxGroupsMask NpPlaneShape::getGroupsMask()
{
    return mCoreShape->getGroupsMask();
}

NpPlaneShape::NpPlaneShape()
{
}

NpPlaneShape::~NpPlaneShape()
{
}

// The plane's description as saveToDesc fills it: the shape description with the plane (normal, d) after
// the common fields
struct NpPlaneShapeDesc : public NpShapeDesc {
};

// the plane into the description (d negated), then the shape's common fields
void NpPlaneShape::saveToDesc(NpPlaneShapeDesc& desc) const
{
    API_LOCK(lock, *this);
    NxPlane plane = mCoreShape->getPlaneEquation();
    desc.paramX = plane.normal.x;
    desc.paramY = plane.normal.y;
    desc.paramZ = plane.normal.z;
    desc.paramW = -plane.distance;
    saveToDesc__7NpShapeCFR11NxShapeDescPv(*this, desc, NxPlaneShape::userData);
}

void NpPlaneShape::setPlane(const NxVec3& direction, f32 distance)
{
    API_LOCK(lock, *this);
    NxPlane plane;
    plane.normal.x = direction.x;
    plane.normal.y = direction.y;
    plane.normal.z = direction.z;
    plane.distance = -distance;
    mCoreShape->setPlaneEquation(&plane);
}

// the shape's common fields from the description, then its name
bool NpPlaneShape::loadDesc(const NpShapeDesc* desc)
{
    loadFromDesc__7NpShapeFRC11NxShapeDescPPv(*this, desc, &this->NxPlaneShape::userData);
    setName__12NpPhysicsSDKFPCvPCc(this, (char*)desc->userDataAndName[1]);
    return true;
}

bool NpPlaneShape::addTensorContribution(void*) const
{
    return false;
}

NxPlane NpPlaneShape::getPlane() const
{
    NxPlane plane = mCoreShape->getPlaneEquation();
    plane.distance = -plane.distance;
    return plane;
}
