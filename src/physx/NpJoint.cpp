// NpJoint: the joint base (the SDK's NpJoint part of the Np joints): constructor, destructor, the description
// slots, the description load / save, the global anchor and axis, the break limits, the limit planes, the scene, wakeUp.

#include "physx/NxQuatOps.h"
#include "physx/Actor.h"
#include "physx/Joint.h"
#include "physx/NpActor.h"
#include "physx/NxMat33.h"
#include "physx/NxMat34.h"
#include "physx/NxMatInline.h"
#include "physx/NxQuat.h"
#include "physx/NxVec3.h"
#include "physx/NxVecInline.h"
#include "physx/NpJointDesc.h"
#include "physx/NxActor.h"
#include "physx/NpJoint.h"
#include "physx/NxScene.h"
#include "physx/NpScene.h"
#include "physx/Scene.h"
#include "physx/px_libc.h"
#include "physx/px_types.h"

extern "C" void setName__12NpPhysicsSDKFPCvPCc(void* key, char* name);  // NpPhysicsSDK
extern "C" char* getName(void* key);                 // NpPhysicsSDK.cpp: name table lookup
extern "C" bool trylock__7NxMutexFv(u32 lock); // FPU, returns true
extern "C" bool unlock__7NxMutexFv(u32 lock); // FPU
#include "physx/NxMutexTryLock.h"
extern "C" NxMat34 npActorGetActor2World_API(NpActor* actor); // NpActor: the actor's pose
extern "C" void PxNormalToTangents(NxVec3* normal, NxVec3* tangent0, NxVec3* tangent1); // Observable

// The core joint as the Np joints see it
static inline NvJoint* coreOf(const NpJoint& joint)
{
    return (NvJoint*)joint.mCoreJoint;
}

// The rotation of a unit quaternion (as NpActor.cpp's)
static inline void setRotation(NxMat33& rotation, const NxQuat& q)
{
    f32 z, y, x, w;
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

// transpose(R) * (v - t) by value: a world point into a pose's space
static inline NxVec3 inverseTransform(const NxMat34& pose, const NxVec3& v)
{
    NxVec3 d;                                   // the difference through component locals
    f32 dx = v.x - pose.translation.x;
    f32 dy = v.y - pose.translation.y;
    f32 dz = v.z - pose.translation.z;
    d.x = dx;
    d.y = dy;
    d.z = dz;
    const NxMat33& m = pose.rotation;
    f32 x = m.m[0][0] * d.x + m.m[1][0] * d.y + m.m[2][0] * d.z;
    f32 y = m.m[0][1] * d.x + m.m[1][1] * d.y + m.m[2][1] * d.z;
    f32 z = m.m[0][2] * d.x + m.m[1][2] * d.y + m.m[2][2] * d.z;
    NxVec3 dest;
    dest.x = x;
    dest.y = y;
    dest.z = z;
    return dest;
}

// transpose(R) * v by value: a world direction into a pose's space
static inline NxVec3 inverseRotate(const NxMat34& pose, const NxVec3& v)
{
    const NxMat33& m = pose.rotation;
    f32 x = m.m[0][0] * v.x + m.m[1][0] * v.y + m.m[2][0] * v.z;
    f32 y = m.m[0][1] * v.x + m.m[1][1] * v.y + m.m[2][1] * v.z;
    f32 z = m.m[0][2] * v.x + m.m[1][2] * v.y + m.m[2][2] * v.z;
    NxVec3 dest;
    dest.x = x;
    dest.y = y;
    dest.z = z;
    return dest;
}

// An actor's body (null: no actor, or a static one)
static inline BodyState* bodyOf(NxActor* actor)
{
    return actor ? static_cast<NpActor*>(actor)->mCoreActor.mpBody : 0;
}

// What the description slot reads of the joint description
struct sJointDescription {
    u8 pad_00[4];
    NxActor* mFirstActor;
    NxActor* mSecondActor;
    u8 pad_0C[0x54];
    char* mName;
};

NpJoint::NpJoint()
{
    mActor1 = 0;
    mActor0 = 0;
    mCoreJoint = 0;
    mLimitPlaneCount = 0;
}

NpJoint::~NpJoint()
{
}

void NpJoint::initFromDescription(void* __restrict description)
{
    sJointDescription* desc = (sJointDescription*)description;
    setName__12NpPhysicsSDKFPCvPCc(this, desc->mName);
    mActor0 = desc->mFirstActor;
    mActor1 = desc->mSecondActor;
    wakeUp();
}

// the common part of a joint description into the core's: the name, the actors and their bodies, each
// end's frame (the rotation whose columns are the normal, axis x normal and the axis; the anchor), the break limits
extern "C" void loadFromDesc__7NpJointFRC11NxJointDescR11NvJointDesc(NpJoint& joint, const NpJointDesc& desc, NvJointDesc& core)
{
    setName__12NpPhysicsSDKFPCvPCc(&joint, (char*)desc.name);
    core.npJoint = &joint;
    core.type = desc.type;
    joint.wakeUp();
    for (u32 i = 0; i < 2; i++) {
        (&joint.mActor0)[i] = desc.actor[i];
        core.body[i] = (Body*)bodyOf(desc.actor[i]);
        NxMat33 frame;
        frame.m[0][0] = desc.localNormal[i].x;
        frame.m[1][0] = desc.localNormal[i].y;
        frame.m[2][0] = desc.localNormal[i].z;
        NxVec3 binormal;
        f32 a = desc.localAxis[i].y * desc.localNormal[i].z - desc.localAxis[i].z * desc.localNormal[i].y;
        f32 b = desc.localAxis[i].z * desc.localNormal[i].x - desc.localAxis[i].x * desc.localNormal[i].z;
        f32 c = desc.localAxis[i].x * desc.localNormal[i].y - desc.localAxis[i].y * desc.localNormal[i].x;
        binormal.x = a;
        binormal.y = b;
        binormal.z = c;
        frame.m[0][1] = binormal.x;
        frame.m[1][1] = binormal.y;
        frame.m[2][1] = binormal.z;
        frame.m[0][2] = desc.localAxis[i].x;
        frame.m[1][2] = desc.localAxis[i].y;
        frame.m[2][2] = desc.localAxis[i].z;
        core.frameP[i] = desc.localAnchor[i];
        nxMatToQuat(core.frameQ[i], frame);
    }
    joint.wakeUp();
    core.maxForce = desc.maxForce;
    core.maxTorque = desc.maxTorque;
    core.publicFlags = desc.jointFlags;
}

// the core joint's empty loadFromDesc overloads
// (Joint.h's inline bodies)
extern "C" __declspec(weak) void loadFromDesc__7NvJointFRC11NvJointDescRC20NvJointPrismaticDesc(NvJoint*, const NvJointDesc&, const NvJointPrismaticDesc&) {}
extern "C" __declspec(weak) void loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointCylindricalDesc(NvJoint*, const NvJointDesc&, const NvJointCylindricalDesc&) {}
extern "C" __declspec(weak) void loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointPointOnLineDesc(NvJoint*, const NvJointDesc&, const NvJointPointOnLineDesc&) {}
extern "C" __declspec(weak) void loadFromDesc__7NvJointFRC11NvJointDescRC23NvJointPointOnPlaneDesc(NvJoint*, const NvJointDesc&, const NvJointPointOnPlaneDesc&) {}
extern "C" __declspec(weak) void loadFromDesc__7NvJointFRC11NvJointDescRC16NvJointFixedDesc(NvJoint*, const NvJointDesc&, const NvJointFixedDesc&) {}

// the description load with a typed part through the core's revolute loadFromDesc
extern "C" void loadFromDesc__7NpJointFRC11NxJointDescR11NvJointDescRC19NvJointRevoluteDesc(NpJoint& joint, const NpJointDesc& desc, NvJointDesc& core, const void* typed)
{
    loadFromDesc__7NpJointFRC11NxJointDescR11NvJointDesc(joint, desc, core);
    coreOf(joint)->loadFromDesc(core, *(const NvJointRevoluteDesc*)typed);
}

extern "C" __declspec(weak) void loadFromDesc__7NvJointFRC11NvJointDescRC19NvJointRevoluteDesc(NvJoint*, const NvJointDesc&, const NvJointRevoluteDesc&) {}
extern "C" __declspec(weak) void loadFromDesc__7NvJointFRC11NvJointDescRC21NvJointSphereicalDesc(NvJoint*, const NvJointDesc&, const NvJointSphereicalDesc&) {}
extern "C" __declspec(weak) void loadFromDesc__7NvJointFRC11NvJointDescRC19NvJointDistanceDesc(NvJoint*, const NvJointDesc&, const NvJointDistanceDesc&) {}
extern "C" __declspec(weak) void loadFromDesc__7NvJointFRC11NvJointDescRC17NvJointPulleyDesc(NvJoint*, const NvJointDesc&, const NvJointPulleyDesc&) {}

// as through the core's D6 loadFromDesc
extern "C" void loadFromDesc__7NpJointFRC11NxJointDescR11NvJointDescRC13NvJointD6Desc(NpJoint& joint, const NpJointDesc& desc, NvJointDesc& core, const void* typed)
{
    loadFromDesc__7NpJointFRC11NxJointDescR11NvJointDesc(joint, desc, core);
    coreOf(joint)->loadFromDesc(core, *(const NvJointD6Desc*)typed);
}

extern "C" __declspec(weak) void loadFromDesc__7NvJointFRC11NvJointDescRC13NvJointD6Desc(NvJoint*, const NvJointDesc&, const NvJointD6Desc&) {}

// the common part of a joint description from the core: the user word, the name, the actors, each end's
// anchor, normal and axis (the frame rotation's first and third columns), the break limits and the flags
// The normalizes are the SDK's: magnitude through NxMath::sqrt
extern "C" void saveToDesc__7NpJointFR11NxJointDescPv(NpJoint& joint, NpJointDesc& desc, u32 user)
{
    desc.userData = user;
    desc.name = (u32)getName(&joint);
    for (int i = 0; i < 2; i++) {
        desc.actor[i] = (&joint.mActor0)[i];
        desc.localAnchor[i] = coreOf(joint)->getFrameP(i);
        NxMat33 frame;
        setRotation(frame, coreOf(joint)->getFrameQ(i));
        desc.localNormal[i].x = frame.m[0][0];
        desc.localNormal[i].y = frame.m[1][0];
        desc.localNormal[i].z = frame.m[2][0];
        desc.localAxis[i].x = frame.m[0][2];
        desc.localAxis[i].y = frame.m[1][2];
        desc.localAxis[i].z = frame.m[2][2];
        desc.localNormal[i].normalize();
        desc.localAxis[i].normalize();
    }
    coreOf(joint)->getBreakable(desc.maxForce, desc.maxTorque);
    desc.jointFlags = coreOf(joint)->getPublicFlags();
}

// the joint axis in world space (the first end's frame: its rotation's third column)
extern "C" void getGlobalAxis__7NpJointCFR6NxVec3(const NpJoint& joint, NxVec3* result)
{
    NxMat33 frame;
    setRotation(frame, coreOf(joint)->getFrameQ(0));
    NxVec3 axis(frame.m[0][2], frame.m[1][2], frame.m[2][2]);
    *result = joint.mActor0 ? nxMatTimes(npActorGetActor2World_API(static_cast<NpActor*>(joint.mActor0)).rotation, axis) : axis;
}

// the anchor in world space (the mean of the two ends' frame origins)
extern "C" void getGlobalAnchor__7NpJointCFR6NxVec3(const NpJoint& joint, NxVec3* result)
{
    *result = joint.mActor0 ? nxMat34Times(npActorGetActor2World_API(static_cast<NpActor*>(joint.mActor0)), coreOf(joint)->getFrameP(0))
                           : coreOf(joint)->getFrameP(0);
    *result += joint.mActor1 ? nxMat34Times(npActorGetActor2World_API(static_cast<NpActor*>(joint.mActor1)), coreOf(joint)->getFrameP(1))
                            : coreOf(joint)->getFrameP(1);
    result->x *= 0.5f;
    result->y *= 0.5f;
    result->z *= 0.5f;
}

// the anchor from world space into each end's actor space
extern "C" void setGlobalAnchor__7NpJointFRC6NxVec3(NpJoint& joint, const NxVec3& anchor)
{
    for (u32 i = 0; i < 2; i++) {
        NxActor* actor = (&joint.mActor0)[i];
        NxVec3 local = actor ? inverseTransform(npActorGetActor2World_API(static_cast<NpActor*>(actor)), anchor) : anchor;
        coreOf(joint)->setFrameP(i, local);
        if (bodyOf((&joint.mActor0)[i])) {
            static_cast<NpActor*>((&joint.mActor0)[i])->mCoreActor.wakeUp();
        }
    }
}

// the joint axis from world space into each end's actor space: the frame whose columns are the axis's
// tangent, axis x tangent and the axis
extern "C" void npJointSetGlobalAxis(NpJoint& joint, const NxVec3& worldAxis)
{
    NxVec3 axis = worldAxis;
    axis.normalize();
    NxVec3 tangent1;
    NxVec3 tangent0;
    PxNormalToTangents(&axis, &tangent0, &tangent1);
    for (u32 i = 0; i < 2; i++) {
        NxVec3 localAxis = (&joint.mActor0)[i] ? inverseRotate(npActorGetActor2World_API(static_cast<NpActor*>((&joint.mActor0)[i])), axis) : axis;
        NxVec3 normal = (&joint.mActor0)[i] ? inverseRotate(npActorGetActor2World_API(static_cast<NpActor*>((&joint.mActor0)[i])), tangent1) : tangent1;
        NxMat33 frame;
        frame.setColumn(0, normal);
        frame.setColumn(1, nxCross(localAxis, normal));
        frame.setColumn(2, localAxis);
        coreOf(joint)->setFrameQ(i, NxQuat(frame));
        if (bodyOf((&joint.mActor0)[i])) {
            static_cast<NpActor*>((&joint.mActor0)[i])->mCoreActor.wakeUp();
        }
    }
}

// the break limits (the core's setBreakForce)
extern "C" void setBreakable__7NpJointFff(NpJoint& joint, f32 maxForce, f32 maxTorque)
{
    API_LOCK(lock, joint);
    coreOf(joint)->setBreakForce(maxForce, maxTorque);
    joint.wakeUp();
}

// a limit plane (the core's addLimitPlane)
extern "C" int addLimitPlane__7NpJointFRC6NxVec3RC6NxVec3(NpJoint& joint, NxVec3& normal, NxVec3& point)
{
    API_LOCK_OR(lock, joint, 0);
    joint.wakeUp();
    joint.mLimitPlaneCount++;
    return coreOf(joint)->addLimitPlane(normal, point) != 0;
}

// the scene of the first actor that has a core scene
extern "C" NxScene* getNpScene__7NpJointFv(NpJoint& joint)
{
    Actor* core;
    for (int i = 0; i < 2; i++) {
        NpActor* actor = static_cast<NpActor*>((&joint.mActor0)[i]);
        if (actor) {
            core = &actor->mCoreActor;
            if (core && core->mpScene) {
                return static_cast<NxScene*>(static_cast<NpActor*>((&joint.mActor0)[i])->mCoreActor.mpScene->getNxScene());
            }
        }
    }
    return 0;
}

// wakes both actors' bodies
void NpJoint::wakeUp()
{
    if (mActor0) {
        Actor* core = &static_cast<NpActor*>(mActor0)->mCoreActor;
        if (core->mpBody) {
            core->wakeUp();
        }
    }
    if (mActor1) {
        Actor* core = &static_cast<NpActor*>(mActor1)->mCoreActor;
        if (core->mpBody) {
            core->wakeUp();
        }
    }
}

void NpJoint::onJointChanged()
{
}
