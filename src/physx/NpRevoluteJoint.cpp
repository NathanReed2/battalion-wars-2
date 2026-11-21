// NpRevoluteJoint: the revolute joint.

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
#include "physx/NvJointRevoluteDesc.h"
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

// Shape base (embedded in each shape), NpScene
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

// Joint base (embedded in each joint), NpJoint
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

// The growth's other form (freeActorId): the copy with the end bound first, through its own pointer
// (as Joint's copyEndFirst / reserveB / pushBackB)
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

// Revolute joint

// The core joint (NpJoint::mCoreJoint) is called through the table of Joint (as NpD6Joint's D6 joint).
static inline NvJoint* coreOf(NpRevoluteJoint& joint)
{
    return (NvJoint*)joint.NpJoint::mCoreJoint;
}

inline void NpRevoluteJoint::operator delete(void* block)
{
    gPxAllocator->free(block);
}
NpRevoluteJoint::NpRevoluteJoint(u32 description)
{
    NxJoint::appData = 0;
    NpJoint::mCoreJoint = 0;
    NxJoint::userData = description;
}

NpRevoluteJoint::~NpRevoluteJoint()
{
    if (NpJoint::mCoreJoint) {
        coreOf(*this)->release();
    }
}

void NpRevoluteJoint::getActors(NxActor** first, NxActor** second)
{
    *first = NpJoint::mActor0;
    *second = NpJoint::mActor1;
}

void NpRevoluteJoint::setGlobalAnchor(const NxVec3& anchor)
{
    API_LOCK(lock, *this);
    setGlobalAnchor__7NpJointFRC6NxVec3(*this, anchor);
}

void NpRevoluteJoint::setGlobalAxis(const NxVec3& axis)
{
    API_LOCK(lock, *this);
    npJointSetGlobalAxis(*this, axis);
}

int NpRevoluteJoint::getType()
{
    return coreOf(*this)->getType();
}

void NpRevoluteJoint::setBreakable(f32 first, f32 second)
{
    setBreakable__7NpJointFff(*this, first, second);
}

void NpRevoluteJoint::getBreakable(f32& first, f32& second)
{
    coreOf(*this)->getBreakable(first, second);
}

int NpRevoluteJoint::getState()
{
    return coreOf(*this)->getState();
}

void NpRevoluteJoint::setLimitPoint(NxVec3& point, int flag)
{
    API_LOCK(lock, *this);
    coreOf(*this)->setLimitPoint(point, flag);
    wakeUp();
}

bool NpRevoluteJoint::getLimitPoint(NxVec3& point)
{
    return coreOf(*this)->getLimitPoint(point) != 0;
}

bool NpRevoluteJoint::addLimitPlane(NxVec3& first, NxVec3& second)
{
    return addLimitPlane__7NpJointFRC6NxVec3RC6NxVec3(*this, first, second) != 0;
}

void NpRevoluteJoint::resetLimitPlaneIterator()
{
    API_LOCK(lock, *this);
    coreOf(*this)->resetLimitPlaneIterator();
}

bool NpRevoluteJoint::hasMoreLimitPlanes()
{
    return coreOf(*this)->hasMoreLimitPlanes() != 0;
}

bool NpRevoluteJoint::getNextLimitPlane(NxVec3& vectorOut, f32& scalarOut)
{
    return coreOf(*this)->getNextLimitPlane(vectorOut, scalarOut) != 0;
}

char* NpRevoluteJoint::getName()
{
    return ::getName(NpJoint::mCoreJoint);
}

void NpRevoluteJoint::setName(char* name)
{
    API_LOCK(lock, *this);
    setName__12NpPhysicsSDKFPCvPCc(NpJoint::mCoreJoint, name);
}

void NpRevoluteJoint::purgeLimitPlanes()
{
    API_LOCK(lock, *this);
    NpJoint::mLimitPlaneCount = 0;
    coreOf(*this)->purgeLimitPlanes();
}

NxVec3 NpRevoluteJoint::getGlobalAnchor()
{
    NxVec3 anchor;
    getGlobalAnchor__7NpJointCFR6NxVec3(*this, &anchor);
    return anchor;
}

NxVec3 NpRevoluteJoint::getGlobalAxis() const
{
    NxVec3 axis;
    getGlobalAxis__7NpJointCFR6NxVec3(*this, &axis);
    return axis;
}

NxScene* NpRevoluteJoint::getScene()
{
    return getNpScene__7NpJointFv(*this);
}

void NpRevoluteJoint::setNvJoint(CoreJoint* core)
{
    NpJoint::mCoreJoint = core;
    NxJoint::appData = (u32)core;
}

void NpRevoluteJoint::loadFromDesc(const NpRevoluteJointDesc& desc)
{
    API_LOCK(lock, *this);
    NxJoint::userData = desc.userData;
    NvJointDesc common;
    NvJointRevoluteDesc revolute;
    revolute.limit = desc.limit;
    revolute.motor = desc.motor;
    revolute.spring = desc.spring;
    revolute.projectionMode = desc.projectionMode;
    revolute.projectionDistance = desc.projectionDistance;
    revolute.projectionAngle = desc.projectionAngle;
    revolute.flags = desc.flags;
    loadFromDesc__7NpJointFRC11NxJointDescR11NvJointDescRC19NvJointRevoluteDesc(*this, desc, common, &revolute);
}

void NpRevoluteJoint::saveToDesc(NpRevoluteJointDesc& desc)
{
    saveToDesc__7NpJointFR11NxJointDescPv(*this, desc, NxJoint::userData);
    coreOf(*this)->getLimits(desc.limit);
    coreOf(*this)->getMotor(desc.motor);
    coreOf(*this)->getSpring(desc.spring);
    coreOf(*this)->getProjection(desc.projectionDistance, desc.projectionAngle);
    desc.flags = coreOf(*this)->getFlags();
    desc.projectionMode = coreOf(*this)->getProjectionMode();
}

void NpRevoluteJoint::setFlags(int flags)
{
    API_LOCK(lock, *this);
    coreOf(*this)->setFlags(flags);
    wakeUp();
}

int NpRevoluteJoint::getFlags()
{
    return coreOf(*this)->getFlags();
}

void NpRevoluteJoint::setProjectionMode(int mode)
{
    API_LOCK(lock, *this);
    coreOf(*this)->setProjectionMode(mode);
}

int NpRevoluteJoint::getProjectionMode()
{
    return coreOf(*this)->getProjectionMode();
}

void NpRevoluteJoint::setLimits(const NxJointLimitPairDesc& values)
{
    API_LOCK(lock, *this);
    coreOf(*this)->setLimits(values);
    wakeUp();
}

bool NpRevoluteJoint::getLimits(NxJointLimitPairDesc& values)
{
    return coreOf(*this)->getLimits(values) != 0;
}

void NpRevoluteJoint::setMotor(const NxMotorDesc& motor)
{
    API_LOCK(lock, *this);
    coreOf(*this)->setMotor(motor);
    wakeUp();
}

bool NpRevoluteJoint::getMotor(NxMotorDesc& motor)
{
    return coreOf(*this)->getMotor(motor) != 0;
}

void NpRevoluteJoint::setSpring(NxSpringDesc& values)
{
    API_LOCK(lock, *this);
    coreOf(*this)->setSpring(values);
    wakeUp();
}

bool NpRevoluteJoint::getSpring(NxSpringDesc& values)
{
    return coreOf(*this)->getSpring(values) != 0;
}

f32 NpRevoluteJoint::getAngle()
{
    return coreOf(*this)->getAngle();
}

// the bodies' velocities bound to const references
f32 NpRevoluteJoint::getVelocity()
{
    NxVec3 axis;
    NxVec3 velocity;
    velocity.x = 0.0f;
    velocity.y = 0.0f;
    velocity.z = 0.0f;
    BodyState* body0 = NpJoint::mActor0 ? static_cast<NpActor*>(NpJoint::mActor0)->mCoreActor.mpBody : 0;
    BodyState* body1 = NpJoint::mActor1 ? static_cast<NpActor*>(NpJoint::mActor1)->mCoreActor.mpBody : 0;
    if (body0) {
        const NxVec3& velocity0 = body0->getAngVel();
        velocity.x = velocity0.x;
        velocity.y = velocity0.y;
        velocity.z = velocity0.z;
    }
    if (body1) {
        const NxVec3& velocity1 = body1->getAngVel();
        velocity.x -= velocity1.x;
        velocity.y -= velocity1.y;
        velocity.z -= velocity1.z;
    }
    getGlobalAxis__7NpJointCFR6NxVec3(*this, &axis);
    return axis.x * velocity.x + axis.y * velocity.y + axis.z * velocity.z;
}

void NpRevoluteJoint::onJointChanged()
{
}
