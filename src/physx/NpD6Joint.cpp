// NpD6Joint: the D6 joint implementation: constructor, destructor, the interface methods, the
// description load and save and the drive targets.

#include "physx/Joint.h"
#include "physx/NxQuat.h"
#include "physx/NxUserAllocator.h"
#include "physx/NxVec3.h"
#include "physx/NpJointDesc.h"
#include "physx/NpD6Joint.h"
#include "physx/NvJointD6Desc.h"
#include "physx/px_types.h"

extern "C" bool trylock__7NxMutexFv(u32 lock); // FPU, returns true
extern "C" bool unlock__7NxMutexFv(u32 lock); // FPU
#include "physx/NxMutexTryLock.h"

extern "C" char* getName(void* key);            // NpPhysicsSDK.cpp
extern "C" void setName__12NpPhysicsSDKFPCvPCc(void* key, char* name); // NpPhysicsSDK

// Joint base (NpJoint)
extern "C" void getGlobalAxis__7NpJointCFR6NxVec3(const NpJoint&, NxVec3* result);
extern "C" void getGlobalAnchor__7NpJointCFR6NxVec3(NpJoint&, NxVec3* result);
extern "C" void setGlobalAnchor__7NpJointFRC6NxVec3(NpJoint&, const NxVec3&);
extern "C" void npJointSetGlobalAxis(NpJoint&, const NxVec3&);
extern "C" void setBreakable__7NpJointFff(NpJoint&, f32, f32);
extern "C" int addLimitPlane__7NpJointFRC6NxVec3RC6NxVec3(NpJoint&, NxVec3&, NxVec3&);
extern "C" NxScene* getNpScene__7NpJointFv(NpJoint&);
extern "C" void loadFromDesc__7NpJointFRC11NxJointDescR11NvJointDescRC13NvJointD6Desc(NpJoint&, const NpJointDesc&, NvJointDesc&, const void* typed); // the description load
extern "C" void saveToDesc__7NpJointFR11NxJointDescPv(NpJoint&, NpJointDesc&, u32 user);                            // the description save

// The core joint (NpJoint::mCoreJoint), called through its joint interface.
static inline NvJoint* coreOf(NpD6Joint& joint)
{
    return (NvJoint*)joint.NpJoint::mCoreJoint;
}

inline void NpD6Joint::operator delete(void* block)
{
    gPxAllocator->free(block);
}

NpD6Joint::NpD6Joint(u32 description)
{
    NxJoint::appData = 0;
    NpJoint::mCoreJoint = 0;
    NxJoint::userData = description;
}

NpD6Joint::~NpD6Joint()
{
    if (NpJoint::mCoreJoint) {
        coreOf(*this)->release();
    }
}

void NpD6Joint::getActors(NxActor** first, NxActor** second)
{
    *first = NpJoint::mActor0;
    *second = NpJoint::mActor1;
}

void NpD6Joint::setGlobalAnchor(const NxVec3& anchor)
{
    API_LOCK(lock, *this);
    setGlobalAnchor__7NpJointFRC6NxVec3(*this, anchor);
}

void NpD6Joint::setGlobalAxis(const NxVec3& axis)
{
    API_LOCK(lock, *this);
    npJointSetGlobalAxis(*this, axis);
}

int NpD6Joint::getType()
{
    return coreOf(*this)->getType();
}

void NpD6Joint::setBreakable(f32 first, f32 second)
{
    setBreakable__7NpJointFff(*this, first, second);
}

void NpD6Joint::getBreakable(f32& first, f32& second)
{
    coreOf(*this)->getBreakable(first, second);
}

int NpD6Joint::getState()
{
    return coreOf(*this)->getState();
}

void NpD6Joint::setLimitPoint(NxVec3& point, int flag)
{
    API_LOCK(lock, *this);
    coreOf(*this)->setLimitPoint(point, flag);
    wakeUp();
}

bool NpD6Joint::getLimitPoint(NxVec3& point)
{
    return coreOf(*this)->getLimitPoint(point) != 0;
}

bool NpD6Joint::addLimitPlane(NxVec3& first, NxVec3& second)
{
    return addLimitPlane__7NpJointFRC6NxVec3RC6NxVec3(*this, first, second) != 0;
}

void NpD6Joint::resetLimitPlaneIterator()
{
    API_LOCK(lock, *this);
    coreOf(*this)->resetLimitPlaneIterator();
}

bool NpD6Joint::hasMoreLimitPlanes()
{
    return coreOf(*this)->hasMoreLimitPlanes() != 0;
}

bool NpD6Joint::getNextLimitPlane(NxVec3& vectorOut, f32& scalarOut)
{
    return coreOf(*this)->getNextLimitPlane(vectorOut, scalarOut) != 0;
}

char* NpD6Joint::getName()
{
    return ::getName(NpJoint::mCoreJoint);
}

void NpD6Joint::setName(char* name)
{
    API_LOCK(lock, *this);
    setName__12NpPhysicsSDKFPCvPCc(NpJoint::mCoreJoint, name);
}

void NpD6Joint::purgeLimitPlanes()
{
    API_LOCK(lock, *this);
    NpJoint::mLimitPlaneCount = 0;
    coreOf(*this)->purgeLimitPlanes();
}

NxVec3 NpD6Joint::getGlobalAnchor()
{
    NxVec3 anchor;
    getGlobalAnchor__7NpJointCFR6NxVec3(*this, &anchor);
    return anchor;
}

NxVec3 NpD6Joint::getGlobalAxis() const
{
    NxVec3 axis;
    getGlobalAxis__7NpJointCFR6NxVec3(*this, &axis);
    return axis;
}

NxScene* NpD6Joint::getScene()
{
    return getNpScene__7NpJointFv(*this);
}

void NpD6Joint::setNvJoint(CoreJoint* core)
{
    NpJoint::mCoreJoint = core;
    NxJoint::appData = (u32)core;
}

// the description load: the user word, the core's D6 description from the interface one, then the joint base's
// load
void NpD6Joint::loadFromDesc(const NpD6JointDesc& desc)
{
    API_LOCK(lock, *this);
    NxJoint::userData = desc.userData;
    NvJointDesc common;
    NvJointD6Desc d6;
    d6.xMotion = desc.xMotion;
    d6.yMotion = desc.yMotion;
    d6.zMotion = desc.zMotion;
    d6.twistMotion = desc.twistMotion;
    d6.swing1Motion = desc.swing1Motion;
    d6.swing2Motion = desc.swing2Motion;
    d6.linearLimit = desc.linearLimit;
    d6.swing1Limit = desc.swing1Limit;
    d6.swing2Limit = desc.swing2Limit;
    d6.twistLimit = desc.twistLimit;
    d6.linearDrive[0] = desc.xDrive;
    d6.linearDrive[1] = desc.yDrive;
    d6.linearDrive[2] = desc.zDrive;
    d6.twistDrive = desc.twistDrive;
    d6.swingDrive = desc.swingDrive;
    d6.slerpDrive = desc.slerpDrive;
    d6.drivePosition = desc.drivePosition;
    d6.driveOrientation = desc.driveOrientation;
    d6.driveLinearVelocity = desc.driveLinearVelocity;
    d6.driveAngularVelocity = desc.driveAngularVelocity;
    d6.projectionMode = desc.projectionMode;
    d6.projectionDistance = desc.projectionDistance;
    d6.projectionAngle = desc.projectionAngle;
    d6.gearRatio = desc.gearRatio;
    d6.flags = desc.flags;
    loadFromDesc__7NpJointFRC11NxJointDescR11NvJointDescRC13NvJointD6Desc(*this, desc, common, &d6);
}

// the description save: the joint base's common part, then each D6 field from the core joint
void NpD6Joint::saveToDesc(NpD6JointDesc& desc)
{
    saveToDesc__7NpJointFR11NxJointDescPv(*this, desc, NxJoint::userData);
    desc.xMotion = coreOf(*this)->getLinMotion(0);
    desc.yMotion = coreOf(*this)->getLinMotion(1);
    desc.zMotion = coreOf(*this)->getLinMotion(2);
    desc.twistMotion = coreOf(*this)->getAngMotion(0);
    desc.swing1Motion = coreOf(*this)->getAngMotion(1);
    desc.swing2Motion = coreOf(*this)->getAngMotion(2);
    desc.linearLimit = coreOf(*this)->getLinearLimit();
    desc.swing1Limit = coreOf(*this)->getSwing1Limit();
    desc.swing2Limit = coreOf(*this)->getSwing2Limit();
    desc.twistLimit = coreOf(*this)->getTwistLimit();
    desc.xDrive = coreOf(*this)->getLinDrive(0);
    desc.yDrive = coreOf(*this)->getLinDrive(1);
    desc.zDrive = coreOf(*this)->getLinDrive(2);
    desc.twistDrive = coreOf(*this)->getTwistDrive();
    desc.swingDrive = coreOf(*this)->getSwingDrive();
    desc.slerpDrive = coreOf(*this)->getSlerpDrive();
    coreOf(*this)->getDrivePQ(desc.drivePosition, desc.driveOrientation);
    coreOf(*this)->getDriveVel(desc.driveLinearVelocity, desc.driveAngularVelocity);
    desc.projectionMode = coreOf(*this)->getProjectionMode();
    coreOf(*this)->getProjectionParams(desc.projectionDistance, desc.projectionAngle);
    desc.gearRatio = coreOf(*this)->getGearRatio();
    desc.flags = coreOf(*this)->getFlags();
}

void NpD6Joint::setDrivePosition(NxVec3& vectorIn)
{
    API_LOCK(lock, *this);
    coreOf(*this)->setDrivePosition(vectorIn);
    wakeUp();
}

void NpD6Joint::setDriveOrientation(NxQuat& quatIn)
{
    API_LOCK(lock, *this);
    coreOf(*this)->setDriveOrientation(quatIn);
    wakeUp();
}

void NpD6Joint::setDriveLinearVelocity(NxVec3& velocity)
{
    API_LOCK(lock, *this);
    coreOf(*this)->setDriveLinearVelocity(velocity);
    wakeUp();
}

void NpD6Joint::setDriveAngularVelocity(const NxVec3& velocity)
{
    API_LOCK(lock, *this);
    coreOf(*this)->setDriveAngularVelocity((NxVec3&)velocity);   // the core's parameter is non-const
    wakeUp();
}

void NpD6Joint::onJointChanged()
{
}
