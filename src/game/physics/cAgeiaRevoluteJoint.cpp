// The revolute joint wrapper
#include "game/physics/cPhysHandle.h"
#include "game/collision_box_calls.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/physics/physHandleCalls.h"

u32 sAgeiaRevoluteJointAllocSize;

// constructor of cAgeiaRevoluteJoint
cAgeiaRevoluteJoint::cAgeiaRevoluteJoint(cAgeiaScene* owner) : cPhysicsRevoluteJoint(owner) {
    mpJoint = 0;
    mLimitLowValue = 0.0f;
    mLimitLowRestitution = 0.0f;
    mLimitLowHardness = 1.0f;
    mLimitHighValue = 0.0f;
    mLimitHighRestitution = 0.0f;
    mLimitHighHardness = 1.0f;
    mMotorVelTarget = 3.402823466e+38f;
    mMotorMaxForce = 0.0f;
    mMotorFreeSpin = 0;
    mMotorSet = 0;
    mLimitsSet = 0;
    set3(mAxis, 1.0f, 0.0f, 0.0f);
    set3(mAnchor, 0.0f, 0.0f, 0.0f);
}

// destructor
cAgeiaRevoluteJoint::~cAgeiaRevoluteJoint() {
    release();
}

// class operator new of cAgeiaRevoluteJoint: from the physics allocator
void* cAgeiaRevoluteJoint::operator new(u32 size) {
    sAgeiaRevoluteJointAllocSize = size;
    return physicsAlloc(size);
}

// class operator delete of cAgeiaRevoluteJoint: back to the physics allocator
void cAgeiaRevoluteJoint::operator delete(void* object) {
    physicsFree(object, 0);
}

// gives the joint back to its scene
void cAgeiaRevoluteJoint::release() {
    if (mpJoint && mpJoint->getScene()) {
        cEngineJoint* joint = mpJoint;
        joint->getScene()->release(joint);
        mpJoint = 0;
    }
}

// creates the joint between the actors of two wrappers
void cAgeiaRevoluteJoint::createJoint(sJointEnd* a, sJointEnd* b) {
    if (mpJoint == 0) {
        cAgeiaScene* owner = mpOwner;
        NxRevoluteJointDesc desc;
        desc.actor[0] = a->mpActor;
        desc.actor[1] = b->mpActor;
        sEngineVector3 point(mAnchor.x, mAnchor.y, mAnchor.z);
        sEngineVector3 axis(-mAxis.x, -mAxis.y, -mAxis.z);
        ((cEngineTools*)NxGetUtilLib())->NxJointDesc_SetGlobalAnchor(&desc, &point);
        ((cEngineTools*)NxGetUtilLib())->NxJointDesc_SetGlobalAxis(&desc, &axis);
        desc.projectionMode = 1;
        mpJoint = owner->getWorld()->createJoint(&desc);
        if (mLimitsSet) {
            mpJoint->setLimits(&mLimitLowValue);
        }
        if (mMotorSet) {
            mpJoint->setMotor(&mMotorVelTarget);
        }
    }
}

// passes the vector to the joint, or keeps it
void cAgeiaRevoluteJoint::setAnchor(const sVector4* v) {
    if (mpJoint) {
        sEngineVector3 copy(v->x, v->y, v->z);
        mpJoint->setGlobalAnchor(&copy);
    } else {
        mAnchor.x = v->x;
        mAnchor.y = v->y;
        mAnchor.z = v->z;
    }
}

// as above, from three floats
void cAgeiaRevoluteJoint::setAnchorXYZ(f32 x, f32 y, f32 z) {
    sVector3 v;
    v.x = x;
    v.y = y;
    v.z = z;
    setAnchor((const sVector4*)&v);
}

// passes the negated vector to the joint, or keeps it
void cAgeiaRevoluteJoint::setAxis(const sVector4* v) {
    if (mpJoint) {
        sEngineVector3 negated(-v->x, -v->y, -v->z);
        mpJoint->setGlobalAxis(&negated);
    } else {
        mAxis.x = v->x;
        mAxis.y = v->y;
        mAxis.z = v->z;
    }
}

// the joint's value
f32 cAgeiaRevoluteJoint::getAngle() {
    return mpJoint->getAngle();
}

// sets one of four values and passes the changed pair on
void cAgeiaRevoluteJoint::setParameter(int index, f32 value) {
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
    }
    if (mLimitsSet) {
        mpJoint->setLimits(&mLimitLowValue);
    }
    if (mMotorSet) {
        mpJoint->setMotor(&mMotorVelTarget);
    }
}

// empty
void cAgeiaRevoluteJoint::enableMotor() {
}
