// NpShape: the shape base.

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

NpShape::NpShape()
    : mActor(0)
{
    mCoreShape = 0;
}

NpShape::~NpShape()
{
    if (mCoreShape) {
        NxCCDSkeleton* coreSkeleton = (NxCCDSkeleton*)mCoreShape->getCCDSkeleton();
        if (coreSkeleton) {
            coreSkeleton->getNxCCDSkeleton()->mUseCount -= 1;
        }
        mCoreShape->getFlags();
    }
    setName__12NpPhysicsSDKFPCvPCc(this, 0);
}

void NpShape::setActor(NxActor* actor)
{
    mActor = actor;
}

extern "C" void setName__7NpShapeFPCc(NpShape* shape, char* name)
{
    setName__12NpPhysicsSDKFPCvPCc(shape, name);
}

// The core shape's pose from a matrix: the core takes a position and a quaternion.
static inline void setCorePose(NpShape& shape, const NxMat34& pose)
{
    NxQuat rotation;
    nxMatToQuat(rotation, pose.rotation);
    shape.mCoreShape->setLocalPose(&pose.translation, &rotation);
}

// The core shape's pose from a pose relative to the actor: carried by the actor's own pose when the actor has no
// body.
extern "C" void setLocalPose__7NpShapeFRC7NxMat34(NpShape& shape, const NxMat34& pose)
{
    NpActor* actor = static_cast<NpActor*>(shape.mActor);
    if (actor->mCoreActor.mpBody) {
        setCorePose(shape, pose);
    } else {
        setCorePose(shape, PxMultiplyMat34(actor->mCoreActor.mActor2World, pose));
    }
}

// the SDK's pose * vector (NxMat34 operator*, inlined here)
extern "C" void setLocalPosition__7NpShapeFRC6NxVec3(NpShape& shape, NxVec3& vector)
{
    NpActor* actor = static_cast<NpActor*>(shape.mActor);
    if (actor->mCoreActor.mpBody) {
        shape.mCoreShape->setLocalPosition(&vector);
    } else {
        NxVec3 result = nxMat34Times(actor->mCoreActor.mActor2World, vector);
        shape.mCoreShape->setLocalPosition(&result);
    }
}

// The core shape's orientation from a rotation: the core takes a quaternion.
static inline void setCoreOrientation(NpShape& shape, const NxMat33& rotation)
{
    NxQuat q;
    nxMatToQuat(q, rotation);
    shape.mCoreShape->setLocalOrientation(&q);
}

// The core shape's orientation from one relative to the actor: carried by the actor's own rotation when the actor has
// no body.
extern "C" void setLocalOrientation__7NpShapeFRC7NxMat33(NpShape& shape, const NxMat33& rotation)
{
    NpActor* actor = static_cast<NpActor*>(shape.mActor);
    if (actor->mCoreActor.mpBody) {
        setCoreOrientation(shape, rotation);
    } else {
        setCoreOrientation(shape, multiply(actor->mCoreActor.mActor2World.rotation, rotation));
    }
}

// The SDK's NxVec3 operator+= / operator-
static inline void npAddTo(NxVec3& v, const NxVec3& d) { v.x += d.x; v.y += d.y; v.z += d.z; }
// The core shape's pose from a world pose: taken into the frame of the actor's pose when the actor has a body.
extern "C" void setGlobalPose__7NpShapeFRC7NxMat34(NpShape& shape, const NxMat34& pose)
{
    NpActor* actor = static_cast<NpActor*>(shape.mActor);
    if (actor->mCoreActor.mpBody) {
        NxMat34 local;
        local.translation.z = 0.0f;
        local.translation.y = 0.0f;
        local.translation.x = 0.0f;
        local.rotation.m[0][0] = 1.0f;
        local.rotation.m[0][1] = 0.0f;
        local.rotation.m[0][2] = 0.0f;
        local.rotation.m[1][0] = 0.0f;
        local.rotation.m[1][1] = 1.0f;
        local.rotation.m[1][2] = 0.0f;
        local.rotation.m[2][0] = 0.0f;
        local.rotation.m[2][1] = 0.0f;
        local.rotation.m[2][2] = 1.0f;
        nxMultiplyInverseRTLeft(local, npActorGetActor2World_API(static_cast<NpActor*>(shape.mActor)), pose);
        NxQuat rotation;
        nxMatToQuat(rotation, local.rotation);
        shape.mCoreShape->setLocalPose(&local.translation, &rotation);
    } else {
        NxQuat rotation;
        nxMatToQuat(rotation, pose.rotation);
        shape.mCoreShape->setLocalPose(&pose.translation, &rotation);
    }
}

// result = first * second.
static inline void setProduct(NxMat33& result, const NxMat33& first, const NxMat33& second)
{
    result.m[0][0] = first.m[0][0] * second.m[0][0] + first.m[0][1] * second.m[1][0] + first.m[0][2] * second.m[2][0];
    result.m[0][1] = first.m[0][0] * second.m[0][1] + first.m[0][1] * second.m[1][1] + first.m[0][2] * second.m[2][1];
    result.m[0][2] = first.m[0][0] * second.m[0][2] + first.m[0][1] * second.m[1][2] + first.m[0][2] * second.m[2][2];
    result.m[1][0] = first.m[1][0] * second.m[0][0] + first.m[1][1] * second.m[1][0] + first.m[1][2] * second.m[2][0];
    result.m[1][1] = first.m[1][0] * second.m[0][1] + first.m[1][1] * second.m[1][1] + first.m[1][2] * second.m[2][1];
    result.m[1][2] = first.m[1][0] * second.m[0][2] + first.m[1][1] * second.m[1][2] + first.m[1][2] * second.m[2][2];
    result.m[2][0] = first.m[2][0] * second.m[0][0] + first.m[2][1] * second.m[1][0] + first.m[2][2] * second.m[2][0];
    result.m[2][1] = first.m[2][0] * second.m[0][1] + first.m[2][1] * second.m[1][1] + first.m[2][2] * second.m[2][1];
    result.m[2][2] = first.m[2][0] * second.m[0][2] + first.m[2][1] * second.m[1][2] + first.m[2][2] * second.m[2][2];
}

// The core shape's position from a world position: with a body, the shape's world pose (the actor's pose times the core's
// orientation) gets the new position and is taken into the frame of the actor's pose.
extern "C" void setGlobalPosition__7NpShapeFRC6NxVec3(NpShape& shape, const NxVec3& vector)
{
    NpActor* actor = static_cast<NpActor*>(shape.mActor);
    if (actor->mCoreActor.mpBody) {
        NxMat34 world;
        world.translation.z = 0.0f;
        world.translation.y = 0.0f;
        world.translation.x = 0.0f;
        world.rotation.m[0][0] = 1.0f;
        world.rotation.m[0][1] = 0.0f;
        world.rotation.m[0][2] = 0.0f;
        world.rotation.m[1][0] = 0.0f;
        world.rotation.m[1][1] = 1.0f;
        world.rotation.m[1][2] = 0.0f;
        world.rotation.m[2][0] = 0.0f;
        world.rotation.m[2][1] = 0.0f;
        world.rotation.m[2][2] = 1.0f;
        NxMat34 local;
        local.translation.z = 0.0f;
        local.translation.y = 0.0f;
        local.translation.x = 0.0f;
        local.rotation.m[0][0] = 1.0f;
        local.rotation.m[0][1] = 0.0f;
        local.rotation.m[0][2] = 0.0f;
        local.rotation.m[1][0] = 0.0f;
        local.rotation.m[1][1] = 1.0f;
        local.rotation.m[1][2] = 0.0f;
        local.rotation.m[2][0] = 0.0f;
        local.rotation.m[2][1] = 0.0f;
        local.rotation.m[2][2] = 1.0f;
        const NxMat34& actorPose = npActorGetActor2World_API(static_cast<NpActor*>(shape.mActor));
        NxQuat orientation = shape.mCoreShape->getLocalOrientation();
        NxMat33 rotation;
        nxQuatToMat(rotation, orientation);
        setProduct(world.rotation, actorPose.rotation, rotation);
        world.translation = vector;
        nxMultiplyInverseRTLeft(local, npActorGetActor2World_API(static_cast<NpActor*>(shape.mActor)), world);
        NxQuat q;
        nxMatToQuat(q, local.rotation);
        shape.mCoreShape->setLocalPose(&local.translation, &q);
    } else {
        shape.mCoreShape->setLocalPosition(&vector);
    }
}

// The core shape's orientation from a world rotation: with a body, the shape's world pose (the new rotation at the core's
// position carried by the actor's pose) is taken into the frame of the actor's pose.
extern "C" void setGlobalOrientation__7NpShapeFRC7NxMat33(NpShape& shape, const NxMat33& rotation)
{
    NpActor* actor = static_cast<NpActor*>(shape.mActor);
    if (actor->mCoreActor.mpBody) {
        NxMat34 world;
        world.translation.z = 0.0f;
        world.translation.y = 0.0f;
        world.translation.x = 0.0f;
        world.rotation.m[0][0] = 1.0f;
        world.rotation.m[0][1] = 0.0f;
        world.rotation.m[0][2] = 0.0f;
        world.rotation.m[1][0] = 0.0f;
        world.rotation.m[1][1] = 1.0f;
        world.rotation.m[1][2] = 0.0f;
        world.rotation.m[2][0] = 0.0f;
        world.rotation.m[2][1] = 0.0f;
        world.rotation.m[2][2] = 1.0f;
        NxMat34 local;
        local.translation.z = 0.0f;
        local.translation.y = 0.0f;
        local.translation.x = 0.0f;
        local.rotation.m[0][0] = 1.0f;
        local.rotation.m[0][1] = 0.0f;
        local.rotation.m[0][2] = 0.0f;
        local.rotation.m[1][0] = 0.0f;
        local.rotation.m[1][1] = 1.0f;
        local.rotation.m[1][2] = 0.0f;
        local.rotation.m[2][0] = 0.0f;
        local.rotation.m[2][1] = 0.0f;
        local.rotation.m[2][2] = 1.0f;
        world.rotation = rotation;
        const NxMat34& actorPose = npActorGetActor2World_API(static_cast<NpActor*>(shape.mActor));
        const NxVec3& position = shape.mCoreShape->getLocalPosition();
        actorPose.rotation.multiply(position, world.translation);
        npAddTo(world.translation, actorPose.translation);
        nxMultiplyInverseRTLeft(local, actorPose, world);
        NxQuat q;
        nxMatToQuat(q, local.rotation);
        shape.mCoreShape->setLocalPose(&local.translation, &q);
    } else {
        NxQuat q;
        nxMatToQuat(q, rotation);
        shape.mCoreShape->setLocalOrientation(&q);
    }
}

// The core shape's pose relative to the actor: taken into the frame of the actor's own pose when the actor has no
// body.
extern "C" NxMat34 getLocalPose__7NpShapeCFv(const NpShape& shape)
{
    NxMat34 local;
    NxMat34 world;
    if (static_cast<NpActor*>(shape.mActor)->mCoreActor.mpBody) {
        NxQuat orientation;
        orientation = shape.mCoreShape->getLocalOrientation();
        NxMat33 rotation;
        nxQuatToMatXyzw(rotation, orientation);
        return NxMat34(rotation, shape.mCoreShape->getLocalPosition());
    }
    local.translation.z = 0.0f;
    local.translation.y = 0.0f;
    local.translation.x = 0.0f;
    local.rotation.m[0][0] = 1.0f;
    local.rotation.m[0][1] = 0.0f;
    local.rotation.m[0][2] = 0.0f;
    local.rotation.m[1][0] = 0.0f;
    local.rotation.m[1][1] = 1.0f;
    local.rotation.m[1][2] = 0.0f;
    local.rotation.m[2][0] = 0.0f;
    local.rotation.m[2][1] = 0.0f;
    local.rotation.m[2][2] = 1.0f;
    NxMat33 rotation;
    nxQuatToMatXyzw(rotation, NxQuat(shape.mCoreShape->getLocalOrientation()));
    world.translation = shape.mCoreShape->getLocalPosition();
    world.rotation = rotation;
    NpActor* actor = static_cast<NpActor*>(shape.mActor);
    const NxMat34& frame = actor->mCoreActor.mActor2World;
    nxMultiplyInverseRTLeft(local, frame, world);
    return local;
}

// The core shape's position relative to the actor: the translation of the actor's pose when the actor has no body.
extern "C" NxVec3 getLocalPosition__7NpShapeCFv(const NpShape& shape)
{
    if (static_cast<NpActor*>(shape.mActor)->mCoreActor.mpBody) {
        return shape.mCoreShape->getLocalPosition();
    }
    NxMat34 local;
    local.translation.z = 0.0f;
    local.translation.y = 0.0f;
    local.translation.x = 0.0f;
    local.rotation.m[0][0] = 1.0f;
    local.rotation.m[0][1] = 0.0f;
    local.rotation.m[0][2] = 0.0f;
    local.rotation.m[1][0] = 0.0f;
    local.rotation.m[1][1] = 1.0f;
    local.rotation.m[1][2] = 0.0f;
    local.rotation.m[2][0] = 0.0f;
    local.rotation.m[2][1] = 0.0f;
    local.rotation.m[2][2] = 1.0f;
    NxMat34 world;
    NxMat33 rotation;
    NxQuat orientation;
    orientation = shape.mCoreShape->getLocalOrientation();
    nxQuatToMatXyzw(rotation, orientation);
    world.translation = shape.mCoreShape->getLocalPosition();
    world.rotation = rotation;
    NpActor* actor = static_cast<NpActor*>(shape.mActor);
    const NxMat34& frame = actor->mCoreActor.mActor2World;
    nxMultiplyInverseRTLeft(local, frame, world);
    return local.translation;
}

// The core shape's orientation (a quaternion) relative to the actor: the rotation of the actor's pose when the
// actor has no body.
extern "C" NxMat33 getLocalOrientation__7NpShapeCFv(const NpShape& shape)
{
    if (static_cast<NpActor*>(shape.mActor)->mCoreActor.mpBody) {
        NxQuat bodyOrientation = shape.mCoreShape->getLocalOrientation();
        return NxMat33(bodyOrientation);
    }
    NxMat34 local;
    local.translation.z = 0.0f;
    local.translation.y = 0.0f;
    local.translation.x = 0.0f;
    local.rotation.m[0][0] = 1.0f;
    local.rotation.m[0][1] = 0.0f;
    local.rotation.m[0][2] = 0.0f;
    local.rotation.m[1][0] = 0.0f;
    local.rotation.m[1][1] = 1.0f;
    local.rotation.m[1][2] = 0.0f;
    local.rotation.m[2][0] = 0.0f;
    local.rotation.m[2][1] = 0.0f;
    local.rotation.m[2][2] = 1.0f;
    NxMat34 world;
    NxMat33 rotation;
    NxQuat orientation;
    orientation = shape.mCoreShape->getLocalOrientation();
    nxQuatToMatXyzw(rotation, orientation);
    world.translation = shape.mCoreShape->getLocalPosition();
    world.rotation = rotation;
    NpActor* actor = static_cast<NpActor*>(shape.mActor);
    const NxMat34& frame = actor->mCoreActor.mActor2World;
    nxMultiplyInverseRTLeft(local, frame, world);
    return local.rotation;
}

// The pose of the core shape, carried by the actor's pose
// when the actor has a body.
extern "C" NxMat34 getGlobalPose__7NpShapeCFv(const NpShape& shape)
{
    if (static_cast<NpActor*>(shape.mActor)->mCoreActor.mpBody) {
        NxMat34 local;
        local.translation.z = 0.0f;
        local.translation.y = 0.0f;
        local.translation.x = 0.0f;
        local.rotation.m[0][0] = 1.0f;
        local.rotation.m[0][1] = 0.0f;
        local.rotation.m[0][2] = 0.0f;
        local.rotation.m[1][0] = 0.0f;
        local.rotation.m[1][1] = 1.0f;
        local.rotation.m[1][2] = 0.0f;
        local.rotation.m[2][0] = 0.0f;
        local.rotation.m[2][1] = 0.0f;
        local.rotation.m[2][2] = 1.0f;
        const NxVec3& position = shape.mCoreShape->getLocalPosition();
        local.translation.x = position.x;
        local.translation.y = position.y;
        local.translation.z = position.z;
        NxQuat orientation = shape.mCoreShape->getLocalOrientation();
        nxQuatToMatXyzw(local.rotation, orientation);
        const NxMat34& pose = npActorGetActor2World_API(static_cast<NpActor*>(shape.mActor));
        return PxMultiplyMat34(pose, local);
    }
    NxMat33 rotation;
    NxQuat orientation;
    orientation = shape.mCoreShape->getLocalOrientation();
    nxQuatToMat(rotation, orientation);
    return NxMat34(rotation, shape.mCoreShape->getLocalPosition());
}
// The core shape's position, carried by the actor's pose when the actor has a body: the SDK's
// NxMat34::multiply (the rotation's multiply, then += the translation).
extern "C" NxVec3 getGlobalPosition__7NpShapeCFv(const NpShape& shape)
{
    NpActor* actor = static_cast<NpActor*>(shape.mActor);
    if (actor->mCoreActor.mpBody) {
        const NxMat34& pose = npActorGetActor2World_API(actor);
        NxVec3 out;
        pose.rotation.multiply(shape.mCoreShape->getLocalPosition(), out);
        out.x += pose.translation.x;
        out.y += pose.translation.y;
        out.z += pose.translation.z;
        return out;
    }
    return shape.mCoreShape->getLocalPosition();
}

// The core shape's orientation (a quaternion), carried by the actor's pose rotation when the actor
// has a body.
extern "C" NxMat33 getGlobalOrientation__7NpShapeCFv(const NpShape& shape)
{
    NpActor* actor = static_cast<NpActor*>(shape.mActor);
    if (actor->mCoreActor.mpBody) {
        const NxMat34& pose = npActorGetActor2World_API(actor);
        NxMat33 local;
        nxQuatToMat(local, shape.mCoreShape->getLocalOrientation());
        return multiply(pose.rotation, local);
    }
    return NxMat33(shape.mCoreShape->getLocalOrientation());
}
// the shape's common fields into a description: the id, the name, the local pose, the core's flags, group,
// material and the -1 parameter, then the shape's own two floats
extern "C" void saveToDesc__7NpShapeCFR11NxShapeDescPv(const NpShape& shape, NpShapeDesc& desc, u32 id)
{
    desc.userDataAndName[0] = id;
    desc.userDataAndName[1] = (u32)::getName(&shape);
    desc.localPose = getLocalPose__7NpShapeCFv(shape);
    desc.shapeFlags = shape.mCoreShape->getFlags();
    desc.group = shape.mCoreShape->getGroup();
    desc.materialIndex = shape.mCoreShape->getMaterial();
    f32 p = shape.mCoreShape->getSkinWidth();
    f32 a = shape.mDensity;
    f32 b = shape.mMass;
    desc.skinWidth = p;
    desc.density = a;
    desc.mass = b;
}

// the shape's common fields from a description: the name, the id, the shape's own two floats
extern "C" void loadFromDesc__7NpShapeFRC11NxShapeDescPPv(NpShape& shape, const NpShapeDesc* desc, u32* id)
{
    setName__7NpShapeFPCc(&shape, (char*)desc->userDataAndName[1]);
    *id = desc->userDataAndName[0];
    shape.mDensity = desc->density;
    shape.mMass = desc->mass;
}

extern "C" void setCCDSkeleton(NpShape& shape, NxCCDSkeleton* skeleton)
{
    NxCCDSkeleton* oldCoreSkeleton = (NxCCDSkeleton*)shape.mCoreShape->getCCDSkeleton();
    if (oldCoreSkeleton) {
        oldCoreSkeleton->getNxCCDSkeleton()->mUseCount -= 1;
    }
    if (skeleton) {
        skeleton->mUseCount = skeleton->mUseCount + 1;
        shape.mCoreShape->setCCDSkeleton(skeleton->mCore);
    } else {
        shape.mCoreShape->setCCDSkeleton(0);
    }
}

void NpShape::onShapeChanged()
{
}
