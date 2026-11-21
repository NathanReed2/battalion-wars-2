// The joints' row helpers: inline, so a joint's row function either expands them or calls their out of line
// copies.
#ifndef PHYSX_JOINTROWS_H
#define PHYSX_JOINTROWS_H

#include "physx/AxisConstraint.h"
#include "physx/Body.h"
#include "physx/Joint.h"
#include "physx/NxVecOps.h"
#include "physx/NxVecSteps.h"

struct sJointSolverBody; // Joint.cpp: the solver body
struct sAxisConstraintRow;  // Joint.cpp
extern f32 gPhysicsParameterValues[]; // the SDK's parameters (PhysicsSDK.cpp); [0] the penalty force

// the body's solver body, a joint's frame axis and origin, the pose's rotation and point transforms
extern "C" inline sJointSolverBody* bodyGetSolverBody(Body* body)
{
    return (sJointSolverBody*)body->mpSolverBody;
}

// a joint's body, read through a const joint (the SDK's const getter)
extern "C" inline Body* jointGetBody(const Joint* joint, u32 i)
{
    return joint->mBody[i];
}

extern "C" inline const NxVec3* jointGetFrameAxis(Joint* joint, u32 i)
{
    return &joint->mFrameAxis2[i];
}

// a point in the body's frame in world space (the SDK's NxMat34::multiply)
extern "C" inline void bodyLocalToWorldPoint(const Body* body, const NxVec3& v, NxVec3* out)
{
    body->mPose.multiply(v, *out);
}

extern "C" inline const NxVec3* jointGetFrameOrigin(Joint* joint, u32 i)
{
    return &joint->mFrameP[i];
}

extern "C" inline void bodyLocalToWorldVector(Body* body, const NxVec3& v, NxVec3* out)
{
    body->mPose.rotation.multiply(v, *out);
}

extern "C" inline const NxVec3* bodyGetPosition(Body* body)
{
    return &body->mPose.translation;
}

// the point of the line through a along dir closest to b (dir of unit length)
// the difference by the SDK's operator-
extern "C" inline void PxClosestPointOnLine(const NxVec3* dir, const NxVec3* a, const NxVec3* b, NxVec3* out)
{
    NxVec3 point;
    NxVec3 along;
    NxVec3 diff = *b - *a;
    f32 t = diff.x * dir->x + diff.y * dir->y + diff.z * dir->z;
    scaleZyxDeclXyz(along, *dir, t);
    sum(point, along, *a);
    copy(*out, point);
}

// p - q, moved by body 0's position and back by body 1's (the anchors' offset as the bodies see it); the SDK's
// operators, through a const self
extern "C" inline void constraintGetRotatedPointsDistance(const Joint* self, const NxVec3* p, const NxVec3* q, NxVec3* out)
{
    *out = *p - *q;
    if (self->mBody[0]) {
        *out += self->mBody[0]->mPose.translation;
    }
    if (self->mBody[1]) {
        *out -= self->mBody[1]->mPose.translation;
    }
}

// a soft row's two terms from the spring, the damper (at least 1e-5) and the step
// (AxisConstraint::implicitSpring); every soft row calls or expands it
extern "C" inline void implicitSpring__14AxisConstraintFfffRfRf(f32* a, f32* b, f32 spring, f32 damper, f32 dt)
{
    if (damper < 1e-5f) {
        damper = 1e-5f;
    }
    *a = spring * dt + damper;
    *b = dt * spring / *a;
    *a = 1.0f / (dt * *a);
}

// an axis constraint row with lever arms: the axis, the arms crossed with it, those through the bodies' inverse
// inertias, the type's flags, the unit response; the response scaled for the linear types (by the SDK's parameter 0) and
// the angular ones (0.7)
// each inertia product by the SDK's operator*
extern "C" inline AxisConstraint* axisConstraintInit(sAxisConstraintRow* row, int type, sJointSolverBody* body0,
                                       sJointSolverBody* body1, const NxVec3* arm0, const NxVec3* arm1,
                                       const NxVec3* axis, Joint* owner, f32 value, f32 limit)
{
    AxisConstraint* self = (AxisConstraint*)row;
    if (body0) {
        self->mBody0 = (SolverBodyData*)body0;
    }
    if (body1) {
        self->mBody1 = (SolverBodyData*)body1;
    }
    copy(self->mLinear, *axis);
    nxCrossInto(self->mAngular0, *arm0, *axis);
    nxCrossInto(self->mAngular1, *arm1, *axis);
    self->mAngular0Response = nxMatTimes(self->mBody0->mInvInertia, self->mAngular0);
    self->mAngular1Response = nxMatTimes(self->mBody1->mInvInertia, self->mAngular1);
    self->mSolverType = type;
    self->mUnilateral = self->mSolverType == 0 || self->mSolverType == 2;
    u32 t = self->mSolverType;
    self->mAngularOnly = t == 2 || t == 3 || t == 5;
    self->mDisabled = 0;
    self->mSaturated = 0;
    self->mLimitSide = 0;
    self->mUnbreakable = 0;
    self->mContactForceDwordOffset = 0;
    self->mError = value;
    self->mTargetVelocity = 0.0f;
    self->mAccumulatedImpulse = 0.0f;
    self->mAccumulatedForce = 0.0f;
    self->mMaxForce = limit;
    self->mpOwner = owner;
    f32 response;
    self->computeUnitResponse(&response, &self->mErrorGain);
    self->mInvResponse = self->mErrorGain;
    if (self->mSolverType == 0 || self->mSolverType == 2) {
        self->mErrorGain *= gPhysicsParameterValues[0];
    } else if (self->mSolverType == 1 || self->mSolverType == 3) {
        self->mErrorGain *= 0.7f;
    }
    return self;
}

// the same row with a spring
extern "C" inline AxisConstraint* init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3RC6NxVec3RC6NxVec3ffffR8Solvable(sAxisConstraintRow* row, int type, sJointSolverBody* body0,
                                       sJointSolverBody* body1, const NxVec3* arm0, const NxVec3* arm1,
                                       const NxVec3* axis, Joint* owner, f32 value, f32 limit, f32 spring, f32 damping)
{
    AxisConstraint* self = (AxisConstraint*)row;
    if (body0) {
        self->mBody0 = (SolverBodyData*)body0;
    }
    if (body1) {
        self->mBody1 = (SolverBodyData*)body1;
    }
    copy(self->mLinear, *axis);
    nxCrossInto(self->mAngular0, *arm0, *axis);
    nxCrossInto(self->mAngular1, *arm1, *axis);
    self->mAngular0Response = nxMatTimes(self->mBody0->mInvInertia, self->mAngular0);
    self->mAngular1Response = nxMatTimes(self->mBody1->mInvInertia, self->mAngular1);
    self->mSolverType = type;
    self->mUnilateral = self->mSolverType == 0 || self->mSolverType == 2;
    u32 t = self->mSolverType;
    self->mAngularOnly = t == 2 || t == 3 || t == 5;
    self->mDisabled = 0;
    self->mSaturated = 0;
    self->mLimitSide = 0;
    self->mUnbreakable = 0;
    self->mContactForceDwordOffset = 0;
    self->mError = value;
    self->mTargetVelocity = 0.0f;
    self->mAccumulatedImpulse = 0.0f;
    self->mAccumulatedForce = 0.0f;
    self->mMaxForce = limit;
    self->mpOwner = owner;
    self->computeSpringDamper(spring, damping);
    return self;
}

// an axis constraint row set up: its bodies (when given), the type and its two flags, the axis, the spring
extern "C" inline AxisConstraint* init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3fffR8Solvable(sAxisConstraintRow* row, int type, sJointSolverBody* body0,
                                              sJointSolverBody* body1, const NxVec3* axis, Joint* owner, f32 value,
                                              f32 spring, f32 damping)
{
    AxisConstraint* self = (AxisConstraint*)row;
    if (body0) {
        self->mBody0 = (SolverBodyData*)body0;
    }
    if (body1) {
        self->mBody1 = (SolverBodyData*)body1;
    }
    copy(self->mLinear, *axis);
    self->mSolverType = type;
    self->mUnilateral = self->mSolverType == 0 || self->mSolverType == 2;
    u32 t = self->mSolverType;
    self->mAngularOnly = t == 2 || t == 3 || t == 5;
    self->mDisabled = 0;
    self->mSaturated = 0;
    self->mLimitSide = 0;
    self->mUnbreakable = 0;
    self->mContactForceDwordOffset = 0;
    self->mError = value;
    self->mTargetVelocity = 0.0f;
    self->mAccumulatedImpulse = 0.0f;
    self->mAccumulatedForce = 0.0f;
    self->mMaxForce = 3.402823466e+38f;
    self->mpOwner = owner;
    self->computeSpringDamper(spring, damping);
    return self;
}

// a record's fourth float
extern "C" inline void setTargetVelocity__14AxisConstraintFf(NxJointLimitSoftDesc* record, f32 value)
{
    record->damping = value;
}

// an angular-only row (the axis alone: the bodies' angular velocities along it, no lever arms), the unit
// response scaled as for the full row
extern "C" inline AxisConstraint* init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3ffR8Solvable(sAxisConstraintRow* row, int type, sJointSolverBody* body0,
                                       sJointSolverBody* body1, const NxVec3* axis, Joint* owner, f32 value, f32 limit)
{
    AxisConstraint* self = (AxisConstraint*)row;
    if (body0) {
        self->mBody0 = (SolverBodyData*)body0;
    }
    if (body1) {
        self->mBody1 = (SolverBodyData*)body1;
    }
    copy(self->mLinear, *axis);
    self->mSolverType = type;
    self->mUnilateral = self->mSolverType == 0 || self->mSolverType == 2;
    self->mAngularOnly = 1;
    self->mDisabled = 0;
    self->mSaturated = 0;
    self->mLimitSide = 0;
    self->mUnbreakable = 0;
    self->mContactForceDwordOffset = 0;
    self->mError = value;
    self->mTargetVelocity = 0.0f;
    self->mAccumulatedImpulse = 0.0f;
    self->mAccumulatedForce = 0.0f;
    self->mMaxForce = limit;
    self->mpOwner = owner;
    f32 response;
    self->computeUnitResponse(&response, &self->mErrorGain);
    self->mInvResponse = self->mErrorGain;
    if (self->mSolverType == 0 || self->mSolverType == 2) {
        self->mErrorGain *= gPhysicsParameterValues[0];
    } else if (self->mSolverType == 1 || self->mSolverType == 3) {
        self->mErrorGain *= 0.7f;
    }
    return self;
}

// a copied four-float record (the D6 joint's soft limits' out of line copy)
extern "C" inline void __as__6NxQuatFRC6NxQuat(NxJointLimitSoftDesc* to, const NxJointLimitSoftDesc* from)
{
    to->value = from->value;
    to->restitution = from->restitution;
    to->spring = from->spring;
    to->damping = from->damping;
}

// a body's quaternion
extern "C" inline const NxQuat* getPoseQuat__4BodyCFv(const Body* body)
{
    return &body->mPoseQuat;
}

// the identity quaternion (NxQuat::id)
extern "C" inline void zero__6NxQuatFv(NxQuat* q)
{
    q->x = 0.0f;
    q->y = 0.0f;
    q->z = 0.0f;
    q->w = 1.0f;
}

#endif
