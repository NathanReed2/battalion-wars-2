// The physics body wrapper cAgeiaBody.
#include "game/cAgeiaBody.h"
#include "game/cAgeiaAllocator.h"
#include "game/boot_screens_calls.h"
#include "game/cAgeiaScene.h"
#include "game/cAgeiaShape.h"
#include "game/sNewActorDesc.h"
#include "game/physics_scene_calls.h"
#include "game/physics/cEngineShape.h"
#include "game/physicsAllocator.h"

extern "C" {
extern "C" void physicsStepperDrawDebug(void* object);
}
extern "C" f32 PxFastSqrt(f32 lengthSquared);          // square root: the axis is divided by it

// the shape's pose: identity, then the position zeroed
struct sShapePose {
    sShapePose() {
        m[0] = 1.0f;
        m[1] = 0.0f;
        m[2] = 0.0f;
        m[3] = 0.0f;
        m[4] = 1.0f;
        m[5] = 0.0f;
        m[6] = 0.0f;
        m[7] = 0.0f;
        m[8] = 1.0f;
        m[11] = 0.0f;
        m[10] = 0.0f;
        m[9] = 0.0f;
    }

    f32 m[12];
};

struct sShapeDesc {
    sShapeDesc() {
        massSpaceInertia.z = 0.0f;
        massSpaceInertia.y = 0.0f;
        massSpaceInertia.x = 0.0f;
        linearVelocity[2] = 0.0f;
        linearVelocity[1] = 0.0f;
        linearVelocity[0] = 0.0f;
        angularVelocity[2] = 0.0f;
        angularVelocity[1] = 0.0f;
        angularVelocity[0] = 0.0f;
        wakeUpCounter = 0.39999998f;
        mass = 0.0f;
        linearDamping = 0.0f;
        angularDamping = 0.05f;
        maxAngularVelocity = -1.0f;
        flags = 0x100;
        sleepLinearVelocity = -1.0f;
        sleepAngularVelocity = -1.0f;
        CCDMotionThreshold = 0.0f;
        solverIterationCount = 4;
    }

  sShapePose mPose;
  sVector3 massSpaceInertia;
  f32 mass;
  f32 linearVelocity[3];
  f32 angularVelocity[3];
  f32 wakeUpCounter;
  f32 linearDamping;
  f32 angularDamping;
  f32 maxAngularVelocity;
  f32 CCDMotionThreshold;
  u32 flags;
  f32 sleepLinearVelocity;
  f32 sleepAngularVelocity;
  u32 solverIterationCount;
};
u32 sAgeiaBodyAllocSize;                                       // size of the last cAgeiaBody

extern "C" void* physicsAllocatorAlloc(u32 size) {
    cAgeiaAllocator* allocator = &gAgeiaAllocator;
    return allocator->malloc(size);
}

extern "C" void physicsAllocatorFree(void* memory) {
    cAgeiaAllocator* allocator = &gAgeiaAllocator;
    allocator->free(memory);
}

void cAgeiaActorInterface::setUserData(int value) {
    mUserData = value;
}

int cAgeiaActorInterface::getUserData() {
    return mUserData;
}

void cEngineShape::setUserData(int value) {
    mpUserData = (void*)value;
}

int cEngineShape::getUserData() {
    return (int)mpUserData;
}

cAgeiaBody::cAgeiaBody(int owner, u32 flag) : cPhysicsBody((void*)owner) {
    mpActor = 0;
    mMass = 0.0f;
    mAxisAngleX = 1.0f;
    mAxisAngleY = 0.0f;
    mAxisAngleZ = 0.0f;
    mAxisAngleDegrees = 0.0f;
    mActorGroup = flag;
    mSolverIterationCount = 4;
    mMassSpaceInertia.x = 0.0f;
    mMassSpaceInertia.y = 0.0f;
    mMassSpaceInertia.z = 0.0f;
    if (flag == 1) {
        mSolverIterationCount = 4;
    }
}

cAgeiaBody::~cAgeiaBody() {
    releaseActor();
}

void* cAgeiaBody::operator new(u32 size) {
    sAgeiaBodyAllocSize = size;
    return physicsAlloc(size);
}

void cAgeiaBody::operator delete(void* p) {
    physicsFree(p, 0);
}

void cAgeiaBody::getLinearVelocity(sVector3* out) {
    if (mpActor->isDynamic()) {
        *out = mpActor->getLinearVelocity();
    } else {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
    }
}

void cAgeiaBody::getLinearVelocityVec4(sVector3* out) {
    if (mpActor->isDynamic()) {
        *out = mpActor->getLinearVelocity();
    } else {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
    }
}

void cAgeiaBody::getLinearVelocityVec3(sVector3* out) {
    if (mpActor->isDynamic()) {
        *out = mpActor->getLinearVelocity();
    } else {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
    }
}

void cAgeiaBody::getAngularVelocityVec4(sVector4* out) {
    if (mpActor->isDynamic()) {
        const sVector3& v = mpActor->getAngularVelocity();
        out->x = -v.x;
        out->y = -v.y;
        out->z = -v.z;
        out->w = 0.0f;
    } else {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
        out->w = 0.0f;
    }
}

void cAgeiaBody::getAngularVelocityVec3(sVector3* out) {
    if (mpActor->isDynamic()) {
        const sVector3& v = mpActor->getAngularVelocity();
        out->x = -v.x;
        out->y = -v.y;
        out->z = -v.z;
    } else {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
    }
}

void cAgeiaBody::getAngularVelocity(sVector3* out) {
    if (mpActor->isDynamic()) {
        const sVector3& v = mpActor->getAngularVelocity();
        out->x = -v.x;
        out->y = -v.y;
        out->z = -v.z;
    } else {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
    }
}

// the vector's three components set through arguments
static inline void setVector3(sVector3* out, f32 x, f32 y, f32 z) {
    out->x = x;
    out->y = y;
    out->z = z;
}

void cAgeiaBody::setLinearVelocityVec3(const sVector3* v) {
    if (mpActor->isDynamic()) {
        if (!mpActor->readBodyFlag(0x80)) {
            sVector3 force;
            setVector3(&force, v->x, v->y, v->z);
            mpActor->setLinearVelocity(&force);
        }
    }
}

void cAgeiaBody::setLinearVelocityVec4(const sVector3* v) {
    if (mpActor->isDynamic()) {
        if (!mpActor->readBodyFlag(0x80)) {
            sVector3 force;
            setVector3(&force, v->x, v->y, v->z);
            mpActor->setLinearVelocity(&force);
        }
    }
}

void cAgeiaBody::setLinearVelocity(f32 x, f32 y, f32 z) {
    if (mpActor->isDynamic()) {
        if (!mpActor->readBodyFlag(0x80)) {
            sVector3 force = {x, y, z};
            mpActor->setLinearVelocity(&force);
        }
    }
}

void cAgeiaBody::setAngularVelocity(f32 x, f32 y, f32 z) {
    if (mpActor->isDynamic()) {
        if (!mpActor->readBodyFlag(0x80)) {
            sVector3 torque = {-x, -y, -z};
            mpActor->setAngularVelocity(&torque);
        }
    }
}

void cAgeiaBody::setAngularVelocityVec3(const sVector3* v) {
    if (mpActor->isDynamic()) {
        if (!mpActor->readBodyFlag(0x80)) {
            sVector3 torque;
            setVector3(&torque, -v->x, -v->y, -v->z);
            mpActor->setAngularVelocity(&torque);
        }
    }
}

void cAgeiaBody::setAngularVelocityVec4(const sVector3* v) {
    if (mpActor->isDynamic()) {
        if (!mpActor->readBodyFlag(0x80)) {
            sVector3 torque;
            setVector3(&torque, -v->x, -v->y, -v->z);
            mpActor->setAngularVelocity(&torque);
        }
    }
}

void cAgeiaBody::setUserData(int value) {
    mUserData = value;
    mpActor->setUserData(value);
}

void cAgeiaBody::setPosition(f32 x, f32 y, f32 z) {
    sVector3 position = {x, y, z};
    mpActor->setGlobalPosition(&position);
}

void cAgeiaBody::setPositionVec3(const sVector3* v) {
    sVector3 position;
    setVector3(&position, v->x, v->y, v->z);
    mpActor->setGlobalPosition(&position);
}

void cAgeiaBody::setPositionVec4(const sVector3* v) {
    sVector3 position;
    setVector3(&position, v->x, v->y, v->z);
    mpActor->setGlobalPosition(&position);
}

sVector3 cAgeiaBody::getPosition() {
    const sVector3& source = mpActor->getGlobalPosition();
    sVector3 position;
    position.x = source.x;
    position.y = source.y;
    position.z = source.z;
    return position;
}

void cAgeiaBody::getPositionVec4(sVector4* out) {
    const sVector3& position = mpActor->getGlobalPosition();
    out->x = position.x;
    out->y = position.y;
    out->z = position.z;
    out->w = 1.0f;
}

void cAgeiaBody::getPositionVec3(sVector3* out) {
    const sVector3& position = mpActor->getGlobalPosition();
    out->x = position.x;
    out->y = position.y;
    out->z = position.z;
}

f32 cAgeiaBody::getPitch() {
    const sActorMat33& orientation = mpActor->getGlobalOrientation();
    sVector3 forward;
    f32 z = orientation.m[8];
    f32 y = orientation.m[5];
    f32 x = orientation.m[2];
    setVector3(&forward, x, y, z);
    f32 pitch = asin(forward.y);
    return -pitch;
}

// NxMat33's deleting destructor (PhysX's NxMat33.h)
extern "C" void* __dt__7NxMat33Fv(void* object, int freeMemory) {
    if (object) {
        if (freeMemory > 0) {
            operator delete(object);
        }
    }
    return object;
}

void cAgeiaBody::addForceAtPos(f32 ax, f32 ay, f32 az, f32 bx, f32 by, f32 bz) {
    sVector3 a = {ax, ay, az};
    sVector3 b = {bx, by, bz};
    mpActor->addForceAtPos(&a, &b, 0);
}

void cAgeiaBody::addForce(f32 x, f32 y, f32 z) {
    sVector3 v = {x, y, z};
    mpActor->addForce(&v, 0);
}

void cAgeiaBody::setForce() {
}

void cAgeiaBody::getForce(sVector4* out) {
    out->w = 0.0f;
    out->z = 0.0f;
    out->y = 0.0f;
    out->x = 0.0f;
}

void cAgeiaBody::addLocalTorque(f32 x, f32 y, f32 z) {
    sVector3 v = {-x, -y, -z};
    mpActor->addLocalTorque(&v, 0);
}

void cAgeiaBody::getTorque(sVector4* out) {
    out->w = 0.0f;
    out->z = 0.0f;
    out->y = 0.0f;
    out->x = 0.0f;
}

void cAgeiaBody::addTorque(f32 x, f32 y, f32 z) {
    sVector3 v = {-x, -y, -z};
    mpActor->addTorque(&v, 0);
}

void cAgeiaBody::setTorque() {
}

void cAgeiaBody::getPose(f32* out) {
    const sActorMat34& pose = mpActor->getGlobalPose();
    out[0] = pose.m[0];
    out[4] = pose.m[1];
    out[8] = pose.m[2];
    out[1] = pose.m[3];
    out[5] = pose.m[4];
    out[9] = pose.m[5];
    out[2] = pose.m[6];
    out[6] = pose.m[7];
    out[10] = pose.m[8];
    out[12] = pose.m[9];
    out[13] = pose.m[10];
    out[14] = pose.m[11];
    out[11] = 0.0f;
    out[7] = 0.0f;
    out[3] = 0.0f;
    out[15] = 1.0f;
}

// NxMat34's deleting destructor (PhysX's NxMat34.h): PhysX destroys its NxMat34
// locals through it
extern "C" void* __dt__7NxMat34Fv(void* object, int freeMemory) {
    if (object) {
        if (freeMemory > 0) {
            operator delete(object);
        }
    }
    return object;
}

void cAgeiaBody::setOrientationMatrix(const f32* matrix) {
    sActorMat33 orientation;
    orientation.m[0] = matrix[0];
    orientation.m[1] = matrix[4];
    orientation.m[2] = matrix[8];
    orientation.m[3] = matrix[1];
    orientation.m[4] = matrix[5];
    orientation.m[5] = matrix[9];
    orientation.m[6] = matrix[2];
    orientation.m[7] = matrix[6];
    orientation.m[8] = matrix[10];
    mpActor->setGlobalOrientation(&orientation);
}

// Orientation from an axis and an angle in degrees (x, y, z, angle): the actor gets the quaternion of the negated axis.
void cAgeiaBody::setOrientationAxisAngle(const f32* axisAngle) {
    f32 angle = axisAngle[3];
    sVector3 negated;
    setVector3(&negated, -axisAngle[0], -axisAngle[1], -axisAngle[2]);
    sVector4 rotation;
    rotation.x = negated.x;
    rotation.y = negated.y;
    rotation.z = negated.z;
    f32 length = PxFastSqrt(rotation.x * rotation.x + rotation.y * rotation.y + rotation.z * rotation.z);
    f32 scale = 1.0f / length;
    rotation.x *= scale;
    rotation.y *= scale;
    rotation.z *= scale;
    f32 halfAngle = 0.017453292f * (0.5f * angle);
    rotation.w = cos(halfAngle);
    f32 s = sin(halfAngle);
    rotation.x *= s;
    rotation.y *= s;
    rotation.z *= s;
    if (mpActor) {
        mpActor->setGlobalOrientationQuat(&rotation);
    } else {
        psCopyVec4(&mAxisAngleX, axisAngle);
    }
}

void cAgeiaBody::releaseActor() {
    ((cAgeiaSceneInterface*)((cAgeiaScene*)mpOwner)->getWorld())->releaseActor(mpActor);
    mpActor = 0;
}

void cAgeiaBody::setBoxMass(f32 a, f32 b, f32 c, f32 d) {
    mMass = a;
    sVector3 result;
    ((NxUtilLib*)NxGetUtilLib())->NxComputeBoxInertiaTensor(a, b, c, d, &result);
    mMassSpaceInertia.x = result.x;
    mMassSpaceInertia.y = result.y;
    mMassSpaceInertia.z = result.z;
}

void cAgeiaBody::setSphereMass(f32 a, f32 b) {
    b = b / 1.6f;
    setBoxMass(a, b, b, b);
}

void cAgeiaBody::setCapsuleMass(f32 a, f32 b, f32 c, int mode) {
    f32 scaled = b / 1.772454f;
    switch (mode) {
    case 1:
        setBoxMass(a, c, scaled, scaled);
    case 2:
        setBoxMass(a, scaled, scaled, c);
    case 3:
        setBoxMass(a, scaled, c, scaled);
    }
}

// Makes the physics actor from the wrapper's settings (or, when it has one, adds the shape to it); the shape wrapper
// given gets the engine's shape. The shape list is PhysX's NxArray.
void cAgeiaBody::addShape(cPhysicsShape* shapeWrapper) {
    cAgeiaShape* wrapper = (cAgeiaShape*)shapeWrapper;
    cEngineShape* shape = 0;
    if (!mpActor) {
        cAgeiaScene* factory = (cAgeiaScene*)mpOwner;
        sNewActorDesc desc;
        sShapeDesc shapeDesc;
        if (mMass > 0.0f) {
            sEngineVector3 dimensions(mMassSpaceInertia.x, mMassSpaceInertia.y, mMassSpaceInertia.z);
            shapeDesc.massSpaceInertia = dimensions;
            shapeDesc.mass = mMass;
            shapeDesc.solverIterationCount = mSolverIterationCount;
            desc.mpShapeDesc = &shapeDesc;
        }
        if (shapeWrapper) {
            desc.mShapes.pushBack(wrapper->getDesc());
        }
        mpActor = ((cAgeiaSceneInterface*)factory->getWorld())->createActor(&desc);
        mpActor->setGroup(mActorGroup);
        if (shapeWrapper) {
            shape = *mpActor->getShapes();
        }
        applyAxisAngle();
    } else if (shapeWrapper) {
        shape = mpActor->createShape(wrapper->mpDesc);
    }
    if (shape) {
        wrapper->setShape(shape);
    }
}

void cAgeiaBody::setEnabled() {
}

void cAgeiaBody::setCollisionEnabled(int flag) {
    if (mpActor) {
        if (flag) {
            mpActor->clearActorFlag(1);
            mpActor->clearActorFlag(2);
        } else {
            mpActor->raiseActorFlag(1);
            mpActor->raiseActorFlag(2);
        }
    }
}

// the yaw of the orientation's forward row (the 4 x 4 rows' translation row is left unset)
f32 cAgeiaBody::getYaw() {
    sVector4 rows[4];
    const sActorMat33& orientation = mpActor->getGlobalOrientation();
    rows[0].x = orientation.m[0];
    rows[1].x = orientation.m[1];
    rows[2].x = orientation.m[2];
    rows[0].y = orientation.m[3];
    rows[1].y = orientation.m[4];
    rows[2].y = orientation.m[5];
    rows[0].z = orientation.m[6];
    rows[1].z = orientation.m[7];
    rows[2].z = orientation.m[8];
    return atan2(rows[2].x, rows[2].z);
}

void cAgeiaBody::setPose(const f32* matrix) {
    sActorMat34 pose;
    pose.m[0] = matrix[0];
    pose.m[1] = matrix[4];
    pose.m[2] = matrix[8];
    pose.m[3] = matrix[1];
    pose.m[4] = matrix[5];
    pose.m[5] = matrix[9];
    pose.m[6] = matrix[2];
    pose.m[7] = matrix[6];
    pose.m[8] = matrix[10];
    pose.m[9] = matrix[12];
    pose.m[10] = matrix[13];
    pose.m[11] = matrix[14];
    mpActor->setGlobalPose(&pose);
}

void cAgeiaBody::setKinematicPose(const f32* matrix) {
    mpActor->raiseBodyFlag(0x80);
    sActorMat34 pose;
    pose.m[0] = matrix[0];
    pose.m[1] = matrix[4];
    pose.m[2] = matrix[8];
    pose.m[3] = matrix[1];
    pose.m[4] = matrix[5];
    pose.m[5] = matrix[9];
    pose.m[6] = matrix[2];
    pose.m[7] = matrix[6];
    pose.m[8] = matrix[10];
    pose.m[9] = matrix[12];
    pose.m[10] = matrix[13];
    pose.m[11] = matrix[14];
    mpActor->moveGlobalPose(&pose);
}

void cAgeiaBody::applyAxisAngle() {
    setOrientationAxisAngle(&mAxisAngleX);
}

void cAgeiaBody::setSolverIterationCount(int value) {
    mSolverIterationCount = value;
    if (mpActor) {
        mpActor->setSolverIterationCount();
    }
}

int cAgeiaBody::getShapeCount() {
    return mpActor->getNbShapes();
}
