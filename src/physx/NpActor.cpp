// NpActor: the actor implementation behind the NxActor interface.

#include "physx/NxQuatOps.h"
#include "physx/NxMat33.h"
#include "physx/NxMat34.h"
#include "physx/NxMatInline.h"
#include "physx/NxQuat.h"
#include "physx/NxUserAllocator.h"
#include "physx/NxVec3.h"
#include "physx/NpActor.h"
#include "physx/NxShapeInterface.h"
#include "physx/NxPhysicsSDKInterface.h"
#include "physx/NxScene.h"
#include "physx/BodyState.h"
#include "physx/Material.h"
#include "physx/Shape.h"
#include "physx/Scene.h"
#include "physx/NpScene.h"
#include "physx/px_libc.h"
#include "physx/px_types.h"

class NxActorDesc; // actor descriptor

// The shape descriptor NpShapeDesc is declared only; the shape type is a halfword of it.
struct sPxShapeDescMaterial {
    u8 pad_00[0x3A];
    u16 materialIndex;
};

extern "C" bool trylock__7NxMutexFv(u32 lock); // FPU, returns true
extern "C" bool unlock__7NxMutexFv(u32 lock); // FPU
#include "physx/NxMutexTryLock.h"

extern "C" char* getName(void* key);            // NpPhysicsSDK.cpp
extern "C" void setName__12NpPhysicsSDKFPCvPCc(void* key, char* name); // Observable

// Actor.cpp: methods of the core actor
extern "C" void PxReciprocalVec3(NxVec3* dst, const NxVec3& src);
extern "C" void actorSetForcedToSleep(Actor* core, int asleep);
extern "C" NxMat34 actorGetGlobalPose(Actor* core);
extern "C" NxMat34 actorGetGlobalMassPose(Actor* core);
extern "C" void actorSetGlobalMassPose(Actor* core, NxMat34* matrix);
extern "C" void actorLocalPointToGlobal(NxVec3* global, Actor* core, const NxVec3* local);
extern "C" void actorLocalVectorToGlobal(NxVec3* global, Actor* core, const NxVec3* local);
extern "C" f32 actorComputeKineticEnergy(Actor* core);
extern "C" void actorGetGlobalMassOrientation(NxMat33* rotation, Actor* core);
extern "C" void transformInertiaTensor(NxVec3* diagonal, NxMat33* rotation, NxMat33* out);

// The actor's pose without a body, set with its shapes (Actor.cpp)
extern "C" void actorMoveShapes(Actor* core, const NxMat34* pose);
extern "C" NxMat33 multiply(const NxMat33& first, const NxMat33& second); // Actor.cpp: the product

// The actor descriptor as saveToDesc fills it (the layout of NxActorDesc)
class NxActorDescBase {
public:
  NxMat34 globalPose; // the pose
  void* body;   // not written
  f32 density;     // the density
  u32 flags;     // the flags
  u16 group;     // the group
  void* userData;   // the user data
};

// The body descriptor as saveBodyToDesc fills it
class NpBodyDesc {
public:
  NxMat34 massLocalPose; // the mass frame
  NxVec3 massSpaceInertia;  // the inverse of the inverse inertia
  f32 mass;     // the inverse of the inverse mass
  NxVec3 linearVelocity;  // the linear velocity
  NxVec3 angularVelocity;  // the angular velocity
  f32 wakeUpCounter;     // the wake counter, not below 0
  f32 linearDamping;     // the linear damping
  f32 angularDamping;     // the angular damping
  f32 maxAngularVelocity;     // the square root of the squared maximum
  f32 CCDMotionThreshold;     // the CCD motion threshold
  u32 flags;     // the body flags
  f32 sleepLinearVelocity;     // the square root of the squared sleep velocity
  f32 sleepAngularVelocity;     // the square root of the squared sleep velocity
  u32 solverIterationCount;     // the solver iteration count
};

// The same with its components read w, x, y, z
static inline void setRotationWxyz(NxMat33& rotation, const NxQuat& q)
{
    f32 w, x, y, z;
    x = q.x;
    y = q.y;
    z = q.z;
    w = q.w;
    rotation.m[0][0] = 1.0f - 2.0f * (y * y) - 2.0f * (z * z);
    rotation.m[0][1] = 2.0f * (x * y) - 2.0f * (w * z);
    rotation.m[0][2] = 2.0f * (x * z) + 2.0f * (w * y);
    rotation.m[1][0] = 2.0f * (x * y) + 2.0f * (w * z);
    rotation.m[1][1] = 1.0f - 2.0f * (x * x) - 2.0f * (z * z);
    rotation.m[1][2] = 2.0f * (y * z) - 2.0f * (w * x);
    rotation.m[2][0] = 2.0f * (x * z) - 2.0f * (w * y);
    rotation.m[2][1] = 2.0f * (y * z) + 2.0f * (w * x);
    rotation.m[2][2] = 1.0f - 2.0f * (x * x) - 2.0f * (y * y);
}

inline void NpActor::operator delete(void* block)
{
    gPxAllocator->free(block);
}

NpActor::NpActor(NvScene* scene)
    : mCoreActor(scene)
{
    mCoreActor.mpNpActor = this;
}

NpActor::~NpActor()
{
}

// the actor's descriptor: its pose, density, flags, group and user data
void NpActor::saveToDesc(NxActorDescBase* desc)
{
    API_LOCK(lock, *this);
    Actor* core = &mCoreActor;
    desc->globalPose = actorGetGlobalPose(core);
    desc->density = core->mDensity;
    desc->group = core->mGroup;
    desc->flags = core->mPublicFlags;
    desc->userData = NxActor::userData;
}

// the body's descriptor; false without a body
bool NpActor::saveBodyToDesc(NpBodyDesc* desc)
{
    BodyState* body = mCoreActor.mpBody;
    if (body) {
        NxVec3 position = body->getCMassLocalPosition();
        desc->massLocalPose.translation = position;
        NxQuat orientation = body->getCMassLocalOrientation();
        nxQuatToMatXyzw(desc->massLocalPose.rotation, orientation);
        NxVec3 inverse;
        PxReciprocalVec3(&inverse, body->getInverseInertia());
        desc->massSpaceInertia = inverse;
        desc->mass = 1.0f / body->getInverseMass();
        desc->linearVelocity = body->getLinVel();
        desc->angularVelocity = body->getAngVel();
        desc->wakeUpCounter = body->getSleepTimer();
        if (desc->wakeUpCounter < 0.0f) {
            desc->wakeUpCounter = 0.0f;
        }
        desc->linearDamping = body->getLinearDamping();
        desc->angularDamping = body->getAngularDamping();
        desc->maxAngularVelocity = PxFastSqrt(body->getMaxAngVelSq());
        desc->flags = body->getPublicFlags();
        desc->sleepLinearVelocity = PxFastSqrt(body->getSleepLinVelSq());
        desc->sleepAngularVelocity = PxFastSqrt(body->getSleepAngVelSq());
        desc->solverIterationCount = body->getSolverIterationCount();
        desc->CCDMotionThreshold = body->getCCDMotionThreshold();
        return true;
    }
    return false;
}

f32 NpActor::getMass()
{
    if (mCoreActor.mpBody) {
        return 1.0f / mCoreActor.mpBody->getInverseMass();
    }
    return 0.0f;
}

// the body's mass, inertia and mass frame from the shapes (density, total mass)
void NpActor::updateMassFromShapes(f32 density, f32 totalMass)
{
    API_LOCK_CLEARED(lock, *this);
    Actor* core = &mCoreActor;
    BodyState* body = core->mpBody;
    f32 mass = totalMass;
    NxMat34 massPose(true);
    NxVec3 inertia;
    NxQuat orientation;
    NxVec3 inverse;
    core->updateMassFromShapes(density, &mass, &massPose, &inertia, 0);
    body->setInverseMass(1.0f / mass);
    PxReciprocalVec3(&inverse, inertia);
    body->setInverseInertia(inverse);
    nxMatToQuat(orientation, massPose.rotation);
    body->setCMassLocalPose(&massPose.translation, &orientation);
}

void NpActor::setMass(f32 value)
{
    API_LOCK(lock, *this);
    mCoreActor.mpBody->setInverseMass(1.0f / value);
}

void NpActor::setMassSpaceInertiaTensor(NxVec3* vector)
{
    API_LOCK(lock, *this);
    BodyState* body = mCoreActor.mpBody;
    NxVec3 inverse;
    PxReciprocalVec3(&inverse, *vector);
    body->setInverseInertia(inverse);
}

void NpActor::setLinearDamping(f32 value)
{
    API_LOCK(lock, *this);
    mCoreActor.mpBody->setLinearDamping(value);
}

f32 NpActor::getLinearDamping()
{
    return mCoreActor.mpBody->getLinearDamping();
}

void NpActor::setAngularDamping(f32 value)
{
    API_LOCK(lock, *this);
    mCoreActor.mpBody->setAngularDamping(value);
}

f32 NpActor::getAngularDamping()
{
    return mCoreActor.mpBody->getAngularDamping();
}

void NpActor::setLinearVelocity(const NxVec3* vector)
{
    API_LOCK(lock, *this);
    mCoreActor.mpBody->setLinVel(vector);
    f32 lengthSquared = vector->x * vector->x + vector->y * vector->y + vector->z * vector->z;
    if (lengthSquared >= mCoreActor.mpBody->getSleepLinVelSq()) {
        mCoreActor.wakeUp();
    }
}

void NpActor::setAngularVelocity(const NxVec3* vector)
{
    API_LOCK(lock, *this);
    mCoreActor.mpBody->setAngVel(vector);
    f32 lengthSquared = vector->x * vector->x + vector->y * vector->y + vector->z * vector->z;
    if (lengthSquared >= mCoreActor.mpBody->getSleepAngVelSq()) {
        mCoreActor.wakeUp();
    }
}

void NpActor::setMaxAngularVelocity(f32 value)
{
    API_LOCK(lock, *this);
    mCoreActor.mpBody->setMaxAngVelSq(value * value);
}

f32 NpActor::getMaxAngularVelocity()
{
    return PxFastSqrt(mCoreActor.mpBody->getMaxAngVelSq());
}

void NpActor::setCCDMotionThreshold(f32 value)
{
    API_LOCK(lock, *this);
    mCoreActor.mpBody->setCCDMotionThreshold(value);
}

f32 NpActor::getCCDMotionThreshold()
{
    return mCoreActor.mpBody->getCCDMotionThreshold();
}

void NpActor::setSolverIterationCount(u32 value)
{
    API_LOCK(lock, *this);
    mCoreActor.mpBody->setSolverIterationCount(value);
}

u32 NpActor::getSolverIterationCount()
{
    return mCoreActor.mpBody->getSolverIterationCount();
}

// the linear momentum: the velocity scaled by the inverse mass; wakes the actor above the sleep bound
void NpActor::setLinearMomentum(NxVec3* momentum)
{
    API_LOCK(lock, *this);
    f32 inverseMass = mCoreActor.mpBody->getInverseMass();
    NxVec3 velocity(momentum->x * inverseMass, momentum->y * inverseMass, momentum->z * inverseMass);
    mCoreActor.mpBody->setLinVel(&velocity);
    BodyState* body = mCoreActor.mpBody;
    NxVec3 current = body->getLinVel();
    f32 lengthSquared = current.x * current.x + current.y * current.y + current.z * current.z;
    if (lengthSquared >= body->getSleepLinVelSq()) {
        mCoreActor.wakeUp();
    }
}

// the angular momentum: the velocity from the world inverse inertia; wakes the actor above the sleep bound
void NpActor::setAngularMomentum(NxVec3* momentum)
{
    API_LOCK(lock, *this);
    NxMat33 inertia;
    NxMat33 rotation;
    actorGetGlobalMassOrientation(&rotation, &mCoreActor);
    NxVec3 tensor = mCoreActor.mpBody->getInverseInertia();
    transformInertiaTensor(&tensor, &rotation, &inertia);
    NxVec3 velocity;
    inertia.multiply(*momentum, velocity);
    mCoreActor.mpBody->setAngVel(&velocity);
    BodyState* body = mCoreActor.mpBody;
    NxVec3 current = body->getAngVel();
    f32 lengthSquared = current.x * current.x + current.y * current.y + current.z * current.z;
    if (lengthSquared >= body->getSleepAngVelSq()) {
        mCoreActor.wakeUp();
    }
}

void NpActor::addForceAtPos(const NxVec3* vector, const NxVec3* point, int mode)
{
    API_LOCK(lock, *this);
    mCoreActor.mpBody->addForceAtPos(vector, point, mode);
    mCoreActor.wakeUp();
}

void NpActor::addForceAtLocalPos(NxVec3* vector, NxVec3* point, int mode)
{
    API_LOCK(lock, *this);
    BodyState* body = mCoreActor.mpBody;
    NxVec3 local;
    actorLocalPointToGlobal(&local, &mCoreActor, point);
    body->addForceAtPos(vector, &local, mode);
    mCoreActor.wakeUp();
}

void NpActor::addLocalForceAtPos(NxVec3* vector, NxVec3* point, int mode)
{
    API_LOCK(lock, *this);
    BodyState* body = mCoreActor.mpBody;
    NxVec3 direction;
    actorLocalVectorToGlobal(&direction, &mCoreActor, vector);
    body->addForceAtPos(&direction, point, mode);
    mCoreActor.wakeUp();
}

void NpActor::addLocalForceAtLocalPos(NxVec3* vector, NxVec3* point, int mode)
{
    API_LOCK(lock, *this);
    BodyState* body = mCoreActor.mpBody;
    NxVec3 direction;
    NxVec3 local;
    actorLocalPointToGlobal(&local, &mCoreActor, point);
    actorLocalVectorToGlobal(&direction, &mCoreActor, vector);
    body->addForceAtPos(&direction, &local, mode);
    mCoreActor.wakeUp();
}

void NpActor::addForce(const NxVec3* vector, int mode)
{
    API_LOCK(lock, *this);
    mCoreActor.mpBody->addSpatialForce(vector, 0, mode);
    mCoreActor.wakeUp();
}

void NpActor::addLocalForce(NxVec3* vector, int mode)
{
    API_LOCK(lock, *this);
    NxVec3 direction;
    actorLocalVectorToGlobal(&direction, &mCoreActor, vector);
    mCoreActor.mpBody->addSpatialForce(&direction, 0, mode);
    mCoreActor.wakeUp();
}

void NpActor::addTorque(const NxVec3* vector, int mode)
{
    API_LOCK(lock, *this);
    mCoreActor.mpBody->addSpatialForce(0, vector, mode);
    mCoreActor.wakeUp();
}

void NpActor::addLocalTorque(const NxVec3* vector, int mode)
{
    API_LOCK(lock, *this);
    NxVec3 direction;
    actorLocalVectorToGlobal(&direction, &mCoreActor, vector);
    mCoreActor.mpBody->addSpatialForce(0, &direction, mode);
    mCoreActor.wakeUp();
}

f32 NpActor::computeKineticEnergy()
{
    if (mCoreActor.mpBody) {
        return actorComputeKineticEnergy(&mCoreActor);
    }
    return 0.0f;
}

bool NpActor::isGroupSleeping() const
{
    if (mCoreActor.mpBody) {
        return mCoreActor.mpBody->isGroupSleeping();
    }
    return true;
}

bool NpActor::isSleeping()
{
    if (mCoreActor.mpBody) {
        return mCoreActor.mpBody->getSleepTimer() <= 0.0f;
    }
    return true;
}

f32 NpActor::getSleepLinearVelocity()
{
    if (mCoreActor.mpBody) {
        return PxFastSqrt(mCoreActor.mpBody->getSleepLinVelSq());
    }
    return 0.0f;
}

void NpActor::setSleepLinearVelocity(f32 value)
{
    API_LOCK(lock, *this);
    if (mCoreActor.mpBody) {
        f32 squared;
        if (value < 0.0) {
            squared = getScene()->getPhysicsSDK()->getParameter(2); // parameter index 2 of the SDK
        } else {
            squared = value * value;
        }
        mCoreActor.mpBody->setSleepLinVelSq(squared);
    }
}

f32 NpActor::getSleepAngularVelocity()
{
    if (mCoreActor.mpBody) {
        return PxFastSqrt(mCoreActor.mpBody->getSleepAngVelSq());
    }
    return 0.0f;
}

void NpActor::setSleepAngularVelocity(f32 value)
{
    API_LOCK(lock, *this);
    if (mCoreActor.mpBody) {
        f32 squared;
        if (value < 0.0) {
            squared = getScene()->getPhysicsSDK()->getParameter(3); // parameter index 3 of the SDK
        } else {
            squared = value * value;
        }
        mCoreActor.mpBody->setSleepAngVelSq(squared);
    }
}

NxShapeInterface* NpActor::createShape(NpShapeDesc* description)
{
    API_LOCK_OR(lock, *this, 0);
    Material* material = mCoreActor.mpScene->getMaterial(((sPxShapeDescMaterial*)description)->materialIndex);
    if (material) {
        material->getFlags();
    }
    Shape* shape = mCoreActor.createShape(description);
    return shape ? shape->getNxShape() : 0;
}

void NpActor::releaseShape(NxShapeInterface* shape)
{
    API_LOCK(lock, *this);
    mCoreActor.releaseShape(shape->mNvShape);
    if (mCoreActor.mpBody) {
        mCoreActor.wakeUp();
    }
}

void NpActor::raiseActorFlag(u32 flags)
{
    API_LOCK(lock, *this);
    mCoreActor.setPublicFlags_API(flags | mCoreActor.mPublicFlags);
}

// the flags cleared
void NpActor::clearActorFlag(u32 flags)
{
    API_LOCK(lock, *this);
    mCoreActor.setPublicFlags_API(~(int)flags & mCoreActor.mPublicFlags);
}

bool NpActor::readActorFlag(u32 flags)
{
    return (flags & mCoreActor.mPublicFlags) != 0;
}

void NpActor::raiseBodyFlag(u32 flags)
{
    API_LOCK(lock, *this);
    if (flags & 0x80) {
        mCoreActor.mpBody->setKinematic(1);
    }
    BodyState* body = mCoreActor.mpBody;
    body->setPublicFlags(flags | body->getPublicFlags());
}

// the flags cleared, as clearActorFlag
void NpActor::clearBodyFlag(u32 flags)
{
    API_LOCK(lock, *this);
    if (flags & 0x80) {
        mCoreActor.mpBody->setKinematic(0);
    }
    BodyState* body = mCoreActor.mpBody;
    body->setPublicFlags(~(int)flags & (u32)body->getPublicFlags());
}

bool NpActor::readBodyFlag(u32 flags)
{
    return (flags & mCoreActor.mpBody->getPublicFlags()) != 0;
}

u32 NpActor::getNbShapes()
{
    return mCoreActor.getNbShapes();
}

NxShapeInterface** NpActor::getShapes()
{
    return mCoreActor.getNxShapes();
}

char* NpActor::getName()
{
    return ::getName(&mCoreActor);
}

void NpActor::setName(char* name)
{
    API_LOCK(lock, *this);
    setName__12NpPhysicsSDKFPCvPCc(&mCoreActor, name);
}

void NpActor::wakeUp(f32 value)
{
    API_LOCK(lock, *this);
    if (mCoreActor.mpBody) {
        mCoreActor.mpBody->setSleepTimer(value);
        if (value != 0.0f) {
            actorSetForcedToSleep(&mCoreActor, 0);
        } else {
            actorSetForcedToSleep(&mCoreActor, 1);
        }
    }
}

void NpActor::putToSleep()
{
    API_LOCK(lock, *this);
    if (mCoreActor.mpBody) {
        mCoreActor.mpBody->setSleepTimer(-1.0f);
        actorSetForcedToSleep(&mCoreActor, 1);
    }
}

// the pose (no change: nothing); to the body as a position and a unit quaternion, else the stored pose
void NpActor::setGlobalPose(const NxMat34* pose)
{
    NxMat34 current = getGlobalPose();
    if (current.rotation.m[0][0] == pose->rotation.m[0][0] && current.rotation.m[0][1] == pose->rotation.m[0][1] &&
        current.rotation.m[0][2] == pose->rotation.m[0][2] && current.rotation.m[1][0] == pose->rotation.m[1][0] &&
        current.rotation.m[1][1] == pose->rotation.m[1][1] && current.rotation.m[1][2] == pose->rotation.m[1][2] &&
        current.rotation.m[2][0] == pose->rotation.m[2][0] && current.rotation.m[2][1] == pose->rotation.m[2][1] &&
        current.rotation.m[2][2] == pose->rotation.m[2][2] && current.translation.x == pose->translation.x &&
        current.translation.y == pose->translation.y && current.translation.z == pose->translation.z) {
        return;
    }
    API_LOCK_CLEARED(lock, *this);
    BodyState* body = mCoreActor.mpBody;
    if (body) {
        NxQuat orientation;
        nxMatToQuat(orientation, pose->rotation);
        nxQuatNormalize(orientation);
        body->setActorPose((NxVec3*)&pose->translation, &orientation);
        mCoreActor.wakeUp();
    } else {
        actorMoveShapes(&mCoreActor, pose);
        mCoreActor.mActor2World.translation = pose->translation;
        mCoreActor.mActor2World.rotation = pose->rotation;
    }
}

// the position (no change: nothing)
void NpActor::setGlobalPosition(const NxVec3* position)
{
    NxVec3 current = getGlobalPosition();
    if (current.x == position->x && current.y == position->y && current.z == position->z) {
        return;
    }
    API_LOCK(lock, *this);
    if (mCoreActor.mpBody) {
        mCoreActor.mpBody->setActorPosition((NxVec3*)position);
        mCoreActor.wakeUp();
    } else {
        NxMat34 pose(true);
        pose.translation = *position;
        pose.rotation = mCoreActor.mActor2World.rotation;
        actorMoveShapes(&mCoreActor, &pose);
        mCoreActor.mActor2World.translation = *position;
    }
}

// the orientation (no change: nothing); to the body as a unit quaternion
void NpActor::setGlobalOrientation(const NxMat33* orientation)
{
    NxMat33 current = getGlobalOrientation();
    if (current.m[0][0] == orientation->m[0][0] && current.m[0][1] == orientation->m[0][1] &&
        current.m[0][2] == orientation->m[0][2] && current.m[1][0] == orientation->m[1][0] &&
        current.m[1][1] == orientation->m[1][1] && current.m[1][2] == orientation->m[1][2] &&
        current.m[2][0] == orientation->m[2][0] && current.m[2][1] == orientation->m[2][1] &&
        current.m[2][2] == orientation->m[2][2]) {
        return;
    }
    API_LOCK_CLEARED(lock, *this);
    BodyState* body = mCoreActor.mpBody;
    if (body) {
        NxQuat q;
        nxMatToQuat(q, *orientation);
        nxQuatNormalize(q);
        body->setActorOrientation(&q);
        mCoreActor.wakeUp();
    } else {
        NxMat34 pose(true);
        pose.translation = mCoreActor.mActor2World.translation;
        pose.rotation = *orientation;
        actorMoveShapes(&mCoreActor, &pose);
        mCoreActor.mActor2World.rotation = *orientation;
    }
}

// the orientation as a quaternion (no change: nothing)
void NpActor::setGlobalOrientationQuat(const NxQuat* orientation)
{
    NxQuat current = getGlobalOrientationQuat();
    if (current.x == orientation->x && current.y == orientation->y && current.z == orientation->z &&
        current.w == orientation->w) {
        return;
    }
    API_LOCK(lock, *this);
    if (mCoreActor.mpBody) {
        mCoreActor.mpBody->setActorOrientation((NxQuat*)orientation);
        mCoreActor.wakeUp();
    } else {
        NxMat34 pose(true);
        pose.translation = mCoreActor.mActor2World.translation;
        nxQuatToMatXyzw(pose.rotation, *orientation);
        actorMoveShapes(&mCoreActor, &pose);
        mCoreActor.mActor2World.rotation = pose.rotation;
    }
}

void NpActor::setCMassGlobalPose(NxMat34* matrix)
{
    API_LOCK(lock, *this);
    actorSetGlobalMassPose(&mCoreActor, matrix);
    mCoreActor.wakeUp();
}

// the mass frame's world position (its orientation kept)
void NpActor::setCMassGlobalPosition(const NxVec3* position)
{
    API_LOCK(lock, *this);
    NxMat34 pose(true);
    pose.translation = *position;
    NxMat33 rotation;
    actorGetGlobalMassOrientation(&rotation, &mCoreActor);
    pose.rotation = rotation;
    actorSetGlobalMassPose(&mCoreActor, &pose);
    mCoreActor.wakeUp();
}

// the mass frame's world orientation (its position kept: the body's pose times the mass frame)
void NpActor::setCMassGlobalOrientation(const NxMat33* orientation)
{
    API_LOCK(lock, *this);
    BodyState* body = mCoreActor.mpBody;
    NxMat34 bodyPose(true);
    nxQuatToMatXyzw(bodyPose.rotation, body->getActorOrientation());
    bodyPose.translation = body->getActorPosition();
    NxMat34 massPose(true);
    massPose.translation = mCoreActor.mpBody->getCMassLocalPosition();
    nxQuatToMatXyzw(massPose.rotation, mCoreActor.mpBody->getCMassLocalOrientation());
    NxMat34 pose = PxMultiplyMat34(bodyPose, massPose);
    pose.rotation = *orientation;
    actorSetGlobalMassPose(&mCoreActor, &pose);
    mCoreActor.wakeUp();
}

// moves the body to a pose (as a position and a unit quaternion)
void NpActor::moveGlobalPose(const NxMat34* pose)
{
    API_LOCK_CLEARED(lock, *this);
    BodyState* body = mCoreActor.mpBody;
    NxQuat orientation;
    nxMatToQuat(orientation, pose->rotation);
    nxQuatNormalize(orientation);
    body->setKinematicTargetPQ(&pose->translation, &orientation);
    mCoreActor.wakeUp();
}

void NpActor::moveGlobalPosition(NxVec3* vector)
{
    API_LOCK(lock, *this);
    mCoreActor.mpBody->setKinematicTargetP(vector);
    mCoreActor.wakeUp();
}

// moves the body to an orientation (as a unit quaternion)
void NpActor::moveGlobalOrientation(const NxMat33* orientation)
{
    API_LOCK_CLEARED(lock, *this);
    NxQuat q;
    nxMatToQuat(q, *orientation);
    nxQuatNormalize(q);
    moveGlobalOrientationQuat(&q);
}

void NpActor::moveGlobalOrientationQuat(NxQuat* quat)
{
    API_LOCK(lock, *this);
    mCoreActor.mpBody->setKinematicTargetQ(quat);
    mCoreActor.wakeUp();
}

NxMat34 NpActor::getGlobalPose()
{
    return actorGetGlobalPose(&mCoreActor);
}

NxVec3 NpActor::getGlobalPosition()
{
    if (mCoreActor.mpBody) {
        return mCoreActor.mpBody->getActorPosition();
    }
    return mCoreActor.mActor2World.translation;
}

// the orientation: the body's quaternion as a rotation, else the stored pose's
NxMat33 NpActor::getGlobalOrientation()
{
    NxMat33 rotation;
    if (mCoreActor.mpBody) {
        nxQuatToMat(rotation, mCoreActor.mpBody->getActorOrientation());
    } else {
        rotation = mCoreActor.mActor2World.rotation;
    }
    return rotation;
}

// the orientation as a quaternion: the body's, else the stored pose's
NxQuat NpActor::getGlobalOrientationQuat()
{
    if (mCoreActor.mpBody) {
        return mCoreActor.mpBody->getActorOrientation();
    }
    NxQuat q;
    const NxMat33* rotation = &mCoreActor.mActor2World.rotation;
    nxMatToQuat(q, *rotation);
    return q;
}

// the mass frame relative to the body
NxMat34 NpActor::getCMassLocalPose()
{
    NxMat34 pose(true);
    pose.translation = mCoreActor.mpBody->getCMassLocalPosition();
    nxQuatToMatXyzw(pose.rotation, mCoreActor.mpBody->getCMassLocalOrientation());
    return pose;
}

NxVec3 NpActor::getCMassLocalPosition()
{
    return mCoreActor.mpBody->getCMassLocalPosition();
}

NxMat33 NpActor::getCMassLocalOrientation()
{
    NxMat33 rotation;
    nxQuatToMat(rotation, mCoreActor.mpBody->getCMassLocalOrientation());
    return rotation;
}

NxMat34 NpActor::getCMassGlobalPose()
{
    return actorGetGlobalMassPose(&mCoreActor);
}

// the mass frame's world position (the body's pose times the mass frame)
NxVec3 NpActor::getCMassGlobalPosition()
{
    NxMat34 bodyPose(true);
    nxQuatToMatXyzw(bodyPose.rotation, mCoreActor.mpBody->getActorOrientation());
    bodyPose.translation = mCoreActor.mpBody->getActorPosition();
    NxMat34 massPose(true);
    massPose.translation = mCoreActor.mpBody->getCMassLocalPosition();
    nxQuatToMatXyzw(massPose.rotation, mCoreActor.mpBody->getCMassLocalOrientation());
    NxMat34 pose = PxMultiplyMat34(bodyPose, massPose);
    return pose.translation;
}

// the mass frame's world orientation
NxMat33 NpActor::getCMassGlobalOrientation()
{
    NxMat33 orientation;
    nxQuatToMatXyzw(orientation, mCoreActor.mpBody->getActorOrientation());
    NxMat33 massOrientation;
    nxQuatToMat(massOrientation, mCoreActor.mpBody->getCMassLocalOrientation());
    return multiply(orientation, massOrientation);
}

NxVec3 NpActor::getMassSpaceInertiaTensor()
{
    NxVec3 tensor = mCoreActor.mpBody->getInverseInertia();
    NxVec3 inverse;
    PxReciprocalVec3(&inverse, tensor);
    return inverse;
}

NxMat33 NpActor::getGlobalInertiaTensor()
{
    NxMat33 rotation;
    NxVec3 inverse;
    actorGetGlobalMassOrientation(&rotation, &mCoreActor);
    NxVec3 tensor = mCoreActor.mpBody->getInverseInertia();
    PxReciprocalVec3(&inverse, tensor);
    NxMat33 inertia;
    transformInertiaTensor(&inverse, &rotation, &inertia);
    return inertia;
}

NxMat33 NpActor::getGlobalInertiaTensorInverse()
{
    NxMat33 rotation;
    actorGetGlobalMassOrientation(&rotation, &mCoreActor);
    NxVec3 tensor = mCoreActor.mpBody->getInverseInertia();
    NxMat33 inertia;
    transformInertiaTensor(&tensor, &rotation, &inertia);
    return inertia;
}

NxVec3 NpActor::getLinearVelocity()
{
    return mCoreActor.mpBody->getLinVel();
}

NxVec3 NpActor::getAngularVelocity()
{
    return mCoreActor.mpBody->getAngVel();
}

NxVec3 NpActor::getLinearMomentum()
{
    f32 mass = mCoreActor.mpBody->getInverseMass();
    NxVec3 velocity = mCoreActor.mpBody->getLinVel();
    f32 inverse = 1.0f / mass;
    return NxVec3(velocity.x * inverse, velocity.y * inverse, velocity.z * inverse);
}

NxVec3 NpActor::getAngularMomentum()
{
    NxMat33 inertia;
    NxMat33 rotation;
    NxVec3 inverse;
    actorGetGlobalMassOrientation(&rotation, &mCoreActor);
    NxVec3 tensor = mCoreActor.mpBody->getInverseInertia();
    PxReciprocalVec3(&inverse, tensor);
    transformInertiaTensor(&inverse, &rotation, &inertia);
    NxVec3 velocity = mCoreActor.mpBody->getAngVel();
    NxVec3 momentum;
    f32 x = inertia.m[0][0] * velocity.x + inertia.m[0][1] * velocity.y + inertia.m[0][2] * velocity.z;
    f32 y = inertia.m[1][0] * velocity.x + inertia.m[1][1] * velocity.y + inertia.m[1][2] * velocity.z;
    f32 z = inertia.m[2][0] * velocity.x + inertia.m[2][1] * velocity.y + inertia.m[2][2] * velocity.z;
    momentum.x = x;
    momentum.y = y;
    momentum.z = z;
    return momentum;
}

// the velocity of a world point (the mass frame's linear velocity plus the angular velocity crossed with the
// point's offset from the mass frame's world position)
// linVel + (angVel ^ (point - t))
NxVec3 NpActor::getPointVelocity(const NxVec3* point)
{
    BodyState* const& found = mCoreActor.mpBody;
    if (found) {
        BodyState* body = found;
        NxMat34 bodyPose(true);
        nxQuatToMatXyzw(bodyPose.rotation, body->getActorOrientation());
        bodyPose.translation = body->getActorPosition();
        NxMat34 massPose(true);
        massPose.translation = body->getCMassLocalPosition();
        nxQuatToMatXyzw(massPose.rotation, body->getCMassLocalOrientation());
        NxMat34 pose = PxMultiplyMat34(bodyPose, massPose);
        return nxVecPlus(body->getLinVel(), nxCross(body->getAngVel(), nxVecMinus(*point, pose.translation)));
    }
    return NxVec3(0.0f, 0.0f, 0.0f);
}

// the velocity of a point given in the mass frame
// linVel + (angVel ^ (M * point))
NxVec3 NpActor::getLocalPointVelocity(const NxVec3* point)
{
    BodyState* body = mCoreActor.mpBody;
    if (body) {
        NxMat33 rotation;
        actorGetGlobalMassOrientation(&rotation, &mCoreActor);
        return nxVecPlus(body->getLinVel(), nxCross(body->getAngVel(), nxMatTimes(rotation, *point)));
    }
    return NxVec3(0.0f, 0.0f, 0.0f);
}

bool NpActor::isDynamic()
{
    return mCoreActor.mpBody != 0;
}

// the mass frame relative to the body
void NpActor::setCMassOffsetLocalPose(const NxMat34* pose)
{
    API_LOCK_CLEARED(lock, *this);
    NxQuat orientation;
    nxMatToQuat(orientation, pose->rotation);
    mCoreActor.mpBody->setCMassLocalPose((NxVec3*)&pose->translation, &orientation);
    mCoreActor.wakeUp();
}

void NpActor::setCMassOffsetLocalPosition(NxVec3* vector)
{
    API_LOCK(lock, *this);
    mCoreActor.mpBody->setCMassLocalPosition(vector);
    mCoreActor.wakeUp();
}

// the mass frame's orientation relative to the body
void NpActor::setCMassOffsetLocalOrientation(const NxMat33* rotation)
{
    API_LOCK_CLEARED(lock, *this);
    NxQuat orientation;
    nxMatToQuat(orientation, *rotation);
    mCoreActor.mpBody->setCMassLocalOrientation(&orientation);
    mCoreActor.wakeUp();
}

// the mass frame's world pose, kept relative to the body
void NpActor::setCMassOffsetGlobalPose(const NxMat34* pose)
{
    API_LOCK(lock, *this);
    NxMat34 local(true);
    NxMat34 bodyPose(true);
    nxQuatToMatXyzw(bodyPose.rotation, mCoreActor.mpBody->getActorOrientation());
    bodyPose.translation = mCoreActor.mpBody->getActorPosition();
    nxMultiplyInverseRTLeft(local, bodyPose, *pose);
    NxQuat orientation;
    nxMatToQuat(orientation, local.rotation);
    mCoreActor.mpBody->setCMassLocalPose(&local.translation, &orientation);
    mCoreActor.wakeUp();
}

// the mass frame's world position, kept relative to the body
void NpActor::setCMassOffsetGlobalPosition(const NxVec3* position)
{
    API_LOCK(lock, *this);
    NxMat34 bodyPose(true);
    nxQuatToMatXyzw(bodyPose.rotation, mCoreActor.mpBody->getActorOrientation());
    bodyPose.translation = mCoreActor.mpBody->getActorPosition();
    f32 dz = position->z - bodyPose.translation.z;
    f32 dy = position->y - bodyPose.translation.y;
    f32 dx = position->x - bodyPose.translation.x;
    NxVec3 local = nxMatTransposeTimes(bodyPose.rotation, NxVec3(dx, dy, dz));
    mCoreActor.mpBody->setCMassLocalPosition(&local);
    mCoreActor.wakeUp();
}

// the mass frame's world orientation, kept relative to the body
void NpActor::setCMassOffsetGlobalOrientation(const NxMat33* rotation)
{
    API_LOCK(lock, *this);
    NxMat33 local;
    NxMat33 bodyRotation;
    setRotationWxyz(bodyRotation, mCoreActor.mpBody->getActorOrientation());
    local.multiplyTransposeLeft(bodyRotation, *rotation);
    NxQuat orientation;
    nxMatToQuat(orientation, local);
    mCoreActor.mpBody->setCMassLocalOrientation(&orientation);
    mCoreActor.wakeUp();
}

void NpActor::setGroup(u16 value)
{
    API_LOCK(lock, *this);
    mCoreActor.setGroup_API(value);
}

u16 NpActor::getGroup()
{
    return mCoreActor.mGroup;
}

NxScene* NpActor::getScene()
{
    return static_cast<NxScene*>(mCoreActor.mpScene->getNxScene());
}

extern "C" {

NxMat34 npActorGetActor2World_API(NpActor* actor)
{
    return actorGetGlobalPose(&actor->mCoreActor);
}

bool loadFromDesc__7NpActorFRC15NxActorDescBase(NpActor* actor, NxActorDesc* description)
{
    return actor->mCoreActor.loadDesc(description) != 0;
}

}
