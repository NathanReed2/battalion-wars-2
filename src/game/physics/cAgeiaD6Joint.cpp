// The D6 joint wrapper
#include "game/physics/cPhysHandle.h"
#include "game/collision_box_calls.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/physics/physHandleCalls.h"

u32 sAgeiaD6JointAllocSize;
f32 kD6JointMotorOverride;                               // read by setParameter
f32 kD6JointLinearLimitValue = -1.0f;
f32 kD6JointLinearLimitDamping = 75.0f;
f32 kD6JointLinearLimitSpring = 100.0f;
f32 kD6JointLinearLimitRestitution = 0.75f;

// constructor of cAgeiaD6Joint
cAgeiaD6Joint::cAgeiaD6Joint(cAgeiaScene* owner, u8 flag) : cPhysicsD6Joint(owner) {
    mpJoint = 0;
    mpSecondaryJoint = 0;
    mpChild = 0;
    mSecondaryAxis[0] = 0.0f;
    mSecondaryAxis[1] = 0.0f;
    mSecondaryAxis[2] = 1.0f;
    mSecondaryAxis[3] = 0.0f;
    mAxis[0] = 1.0f;
    mAxis[1] = 0.0f;
    mAxis[2] = 0.0f;
    mAxis[3] = 0.0f;
    mLimitLowValue = 0.0f;
    mLimitLowRestitution = 0.0f;
    mLimitLowHardness = 1.0f;
    mLimitHighValue = 0.0f;
    mLimitHighRestitution = 0.0f;
    mLimitHighHardness = 1.0f;
    mMotorVelTarget = 3.402823466e+38f;
    mMotorMaxForce = 0.0f;
    mMotorFreeSpin = 0;
    mSteerLimitLowValue = 0.0f;
    mSteerLimitLowRestitution = 0.0f;
    mSteerLimitLowHardness = 1.0f;
    mSteerLimitHighValue = 0.0f;
    mSteerLimitHighRestitution = 0.0f;
    mSteerLimitHighHardness = 1.0f;
    mTwistDriveVelocity = 3.402823466e+38f;
    mTwistDriveForceLimit = 0.0f;
    mTwistDriveType = 0;
    mMotorForceOverride = 0.0f;
    mLimitsSet = 0;
    mMotorSet = 0;
    mSteerLimitsSet = 0;
    mTwistDriveSet = 0;
    mSteering = flag;
    mbSecondaryMotorOff = 0;
    set3(mAnchor, 0.0f, 0.0f, 0.0f);
}

// destructor
cAgeiaD6Joint::~cAgeiaD6Joint() {
    release();
}

// class operator delete of cAgeiaD6Joint: back to the physics allocator
void cAgeiaD6Joint::operator delete(void* object) {
    physicsFree(object, 0);
}

// class operator new of cAgeiaD6Joint: from the physics allocator
void* cAgeiaD6Joint::operator new(u32 size) {
    sAgeiaD6JointAllocSize = size;
    return physicsAlloc(size);
}

// deletes the child and gives the joint back to its scene
void cAgeiaD6Joint::release() {
    if (mpChild) {
        delete mpChild;
        mpChild = 0;
    }
    cEngineJoint* joint = mpJoint;
    if (joint) {
        joint->getScene()->release(joint);
        mpJoint = 0;
    }
}

// creates the joint between the actors of two wrappers
void cAgeiaD6Joint::createJoint(sJointEnd* a, sJointEnd* b) {
    cEngineActor* actorA;
    cEngineActor* actorB;
    cAgeiaScene* owner = a->mpOwner;
    actorA = a->mpActor;
    actorB = b->mpActor;
    if (!hasJoint()) {
        sEngineVector3 point(mAnchor.x, mAnchor.y, mAnchor.z);
        NxD6JointDesc desc;
        desc.actor[0] = actorA;
        desc.actor[1] = actorB;
        ((cEngineTools*)NxGetUtilLib())->NxJointDesc_SetGlobalAnchor(&desc, &point);
        desc.swing1Motion = 0;
        desc.swing2Motion = 0;
        desc.twistMotion = 2;
        desc.flags = 0;
        desc.twistDrive.driveType = 2;
        desc.twistDrive.forceLimit = 3.402823466e+38f;
        desc.twistDrive.spring = 0.0f;
        desc.twistDrive.damping = 0.0f;
        desc.xMotion = 0;
        desc.yMotion = 0;
        desc.zMotion = 1;
        desc.linearLimit.value = kD6JointLinearLimitValue;
        desc.linearLimit.damping = kD6JointLinearLimitDamping;
        desc.linearLimit.spring = kD6JointLinearLimitSpring;
        desc.linearLimit.restitution = kD6JointLinearLimitRestitution;
        desc.projectionMode = 1;
        mpJoint = owner->getWorld()->createJoint(&desc);
    }
}

// passes a vector to the joint and the second object
void cAgeiaD6Joint::setAnchor(const sVector3* v) {
    sEngineVector3 copy(v->x, v->y, v->z);
    if (hasJoint()) {
        mpJoint->setGlobalAnchor(&copy);
        if (mpSecondaryJoint) {
            mpSecondaryJoint->setGlobalAnchor(&copy);
        }
    } else {
        mAnchor = *v;
    }
}

// as above, from three floats
void cAgeiaD6Joint::setAnchorXYZ(f32 x, f32 y, f32 z) {
    sVector3 v;
    v.x = x;
    v.y = y;
    v.z = z;
    setAnchor(&v);
}

// passes the negated vector to the second object
void cAgeiaD6Joint::setSecondaryAxis(const sVector4* v) {
    if (mpSecondaryJoint) {
        sEngineVector3 negated(-v->x, -v->y, -v->z);
        mpSecondaryJoint->setGlobalAxis(&negated);
    } else {
        psCopyVec4(mSecondaryAxis, v);
    }
}

// passes the negated vector to the joint
void cAgeiaD6Joint::setAxis(const sVector4* v) {
    if (hasJoint()) {
        sEngineVector3 negated(-v->x, -v->y, -v->z);
        mpJoint->setGlobalAxis(&negated);
    } else {
        psCopyVec4(mAxis, v);
    }
}

// the second object's value, 0 without it
f32 cAgeiaD6Joint::getSecondaryAngle() {
    if (mpSecondaryJoint) {
        return mpSecondaryJoint->getAngle();
    }
    return 0.0f;
}

// as above, the second object's value
f32 cAgeiaD6Joint::getSteeringAngle() {
    return getSecondaryAngle();
}

// the joint axis dotted with the vector between its two actors
static inline sEngineVector3 vecSub(const sVector3& pa, const sVector3& pb) {
    return sEngineVector3(pa.x - pb.x, pa.y - pb.y, pa.z - pb.z);
}
f32 cAgeiaD6Joint::getRelativeAngularVelocity() {
    cEngineActor* a;
    cEngineActor* b;
    mpJoint->getActors(&a, &b);
    sEngineVector3 delta = vecSub(a->getAngularVelocity(), b->getAngularVelocity());
    const sVector3& axis = mpJoint->getAxis();
    return axis.x * delta.x + axis.y * delta.y + axis.z * delta.z;
}

// sets one limit or drive value (index 0..11) of the joint
void cAgeiaD6Joint::setParameter(int index, f32 value) {
    NxD6JointDesc desc;
    switch (index) {
    case 0:
        mLimitLowValue = value;
        mLimitsSet = 1;
        break;
    case 1:
        mLimitHighValue = value;
        mLimitsSet = 1;
        break;
    case 3:
        mMotorMaxForce = value;
        mMotorSet = 1;
        break;
    case 2:
        mMotorVelTarget = value;
        mMotorSet = 1;
        break;
    case 4:
        mSteerLimitLowValue = value;
        mSteerLimitsSet = 1;
        break;
    case 5:
        mSteerLimitHighValue = value;
        mSteerLimitsSet = 1;
        break;
    case 7:
        mTwistDriveForceLimit = value;
        mTwistDriveSet = value > 0.0f;
        mpJoint->saveToDesc(&desc);
        desc.twistDrive.forceLimit = value;
        mpJoint->loadFromDesc(&desc);
        break;
    case 6: {
        mTwistDriveVelocity = value;
        mTwistDriveSet = 1;
        sVector3 v;
        v.x = value;
        v.y = 0.0f;
        v.z = 0.0f;
        mpJoint->setDriveAngularVelocity(&v);
        mpJoint->saveToDesc(&desc);
        desc.twistDrive.forceLimit = 3.402823466e+38f;
        mpJoint->loadFromDesc(&desc);
        break;
    }
    case 8:
        mpJoint->saveToDesc(&desc);
        desc.linearLimit.spring = value;
        mpJoint->loadFromDesc(&desc);
        break;
    case 9:
        mpJoint->saveToDesc(&desc);
        desc.linearLimit.damping = value;
        mpJoint->loadFromDesc(&desc);
        break;
    case 10:
        mpJoint->saveToDesc(&desc);
        if (value) {
            desc.linearLimit.value = value;
        } else {
            desc.zMotion = 0;
            desc.linearLimit.value = 0.0f;
            desc.linearLimit.damping = 0.0f;
            desc.linearLimit.spring = 0.0f;
            desc.linearLimit.restitution = 0.0f;
        }
        mpJoint->loadFromDesc(&desc);
        break;
    case 11:
        mpJoint->saveToDesc(&desc);
        desc.linearLimit.restitution = value;
        mpJoint->loadFromDesc(&desc);
        break;
    }
    if (mMotorSet) {
        if (0.0f != kD6JointMotorOverride) {
            mMotorForceOverride = kD6JointMotorOverride;
        }
        if (!mbSecondaryMotorOff && mpSecondaryJoint) {
            mpSecondaryJoint->setMotor(&mMotorVelTarget);
        }
    }
}

// applies a force along each joint's axis to the actors it joins
static inline void pushAlongAxis(cEngineActor* actor, const sVector3& axis, f32 s) {
    sEngineVector3 force(axis.x * -s, axis.y * -s, axis.z * -s);
    actor->addTorque(&force, 0);
}

void cAgeiaD6Joint::applyAxisTorques(f32 a, f32 b) {
    cEngineActor* actorA = 0;
    cEngineActor* actorB = 0;
    if (mpJoint) {
        mpJoint->getActors(&actorA, &actorB);
        const sVector3& axis = mpJoint->getAxis();
        pushAlongAxis(actorA, axis, b);
    }
    if (mpSecondaryJoint) {
        mpSecondaryJoint->getActors(&actorA, &actorB);
        mpJoint->getActors(&actorA, &actorB);
        const sVector3& axis = mpSecondaryJoint->getAxis();
        pushAlongAxis(actorB, axis, a);
    }
}

// empty
void cAgeiaD6Joint::enableMotor() {
}

// forwards the vector to the child
void cAgeiaD6Joint::setChildPosition(const sVector4* v) {
    if (mpChild) {
        mpChild->setPositionVec4(v);
    }
}

// as above, from three floats and w = 1
void cAgeiaD6Joint::setChildPositionXYZ(f32 x, f32 y, f32 z) {
    sVector4 v(x, y, z, 1.0f);
    setChildPosition(&v);
}

// forwards to the child
void cAgeiaD6Joint::setChildVelocity(const sVector4* v) {
    if (mpChild) {
        mpChild->setLinearVelocityVec4(v);
    }
}

// forwards to the child
void cAgeiaD6Joint::setChildMatrix(const cMatrix4x4* matrix) {
    if (mpChild) {
        mpChild->setOrientationMatrix(matrix);
    }
}

// whether the wrapper holds a joint
bool cAgeiaD6Joint::hasJoint() const {
    return mpJoint != 0;
}

// the child
cWrapChild* cAgeiaD6Joint::getChild() {
    return mpChild;
}
