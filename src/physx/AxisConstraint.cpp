// AxisConstraint.cpp: the axis constraint's relative velocity, unit response, spring damper and impulse.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/NxVecInline.h" // the SDK's NxVec3 operators as inlines
#include "physx/JointBodies.h" // bodiesFixed

// a body's angular velocity y (read through an inline)
static inline f32 spinY(const SolverBodyData* body)
{
    return body->mAngularVelocity.y;
}

static inline void impScaleIn(NxVec3& v, f32 s)
{
    v.x *= s;
    v.y *= s;
    v.z *= s;
}

// the SDK's NxVec3 operator+ and both operator* (three-float constructor), for impApply, sleepCheck and NxQuat::rot
static inline void impApply(SolverBodyData* body, const sPxImpulse& j)
{
    addTo(body->mLinearVelocity, nxVecScaled(j.linear, body->mInvMass));
    addTo(body->mAngularVelocity, nxMatTimes(body->mInvInertia, j.angular));
}

// a body's velocity change from an impulse record (the record's angular part first)
struct sPxResponse {
    NxVec3 angular;
    NxVec3 linear;
};

static inline void impResponse(const SolverBodyData* body, const sPxImpulse& j, sPxResponse& r)
{
    r.angular = nxMatTimes(body->mInvInertia, j.angular);
    r.linear = nxVecScaled(j.linear, body->mInvMass);
}

// a body's angular velocity changed by its inverse inertia times v
template <class B> static inline void addAngularImpulse(B* body, const NxVec3& v)
{
    addTo(body->mAngularVelocity, nxMatTimes(body->mInvInertia, v));
}

void applyImpulse(f32 impulse, AxisConstraint& constraint);

// the constraint axis' relative velocity of the two bodies; body 1's dots subtracted in place (one
// expression computes them first)
f32 AxisConstraint::computeRelativeVelocity() const
{
    if (!mAngularOnly) {
        f32 v = nxDot(mLinear, mBody0->mLinearVelocity) + nxDot(mAngular0, mBody0->mAngularVelocity);
        v -= nxDot(mLinear, mBody1->mLinearVelocity) + nxDot(mAngular1, mBody1->mAngularVelocity);
        return v;
    }
    NxVec3 delta;
    delta.x = mBody0->mAngularVelocity.x - mBody1->mAngularVelocity.x;
    delta.y = spinY(mBody0) - mBody1->mAngularVelocity.y;
    delta.z = mBody0->mAngularVelocity.z - mBody1->mAngularVelocity.z;
    return nxDot(mLinear, delta);
}

// J M^-1 J^T of the axis (the bodies' velocity change along it from a unit impulse) and its inverse, 0 when no
// body can move along it: an impulse record per body (the angular-only form with a zero linear part) and its response
// through the by-value operators; each body's
// response sum in a local
void AxisConstraint::computeUnitResponse(f32* response, f32* invResponse)
{
    sPxResponse r0;
    sPxResponse r1;
    sPxImpulse j;
    if (!mAngularOnly) {
        j.linear = mLinear;
        j.angular = mAngular0;
        impResponse(mBody0, j, r0);
        j.angular = mAngular1;
        impResponse(mBody1, j, r1);
        f32 resp0 = nxDot(mAngular0, r0.angular) + nxDot(mLinear, r0.linear);
        f32 resp1 = nxDot(mAngular1, r1.angular) + nxDot(mLinear, r1.linear);
        *response = resp0 + resp1;
    } else {
        j.linear.zero();
        j.angular = mLinear;
        impResponse(mBody0, j, r0);
        impResponse(mBody1, j, r1);
        addTo(r0.angular, r1.angular);
        *response = nxDot(mLinear, r0.angular);
    }
    if (*response != 0.0f) {
        *invResponse = 1.0f / *response;
    } else {
        *invResponse = 0.0f;
    }
}

SpatialVec::~SpatialVec()
{
}

// the constraint's inverse response, softened by a spring term and scaled by damping (either one only when >= 0)
void AxisConstraint::computeSpringDamper(f32 spring, f32 damping)
{
    f32 response;
    f32 invResponse;
    computeUnitResponse(&response, &invResponse);
    mErrorGain = invResponse;
    mInvResponse = invResponse;
    if (damping >= 0.0f) {
        mErrorGain *= damping;
    }
    if (spring >= 0.0f) {
        f32 scale = 1.0f / (invResponse * spring + 1.0f);
        mErrorGain *= scale;
        mInvResponse *= scale;
    }
}

// an impulse along the constraint: each body's velocities change by its inverse mass and inertia times it; the
// impulse's linear / angular pair is built as a record on the stack (the angular part scaled in place)
void applyImpulse(f32 impulse, AxisConstraint& constraint)
{
    sPxImpulse j;
    j.linear = nxVecScaled(constraint.mLinear, impulse);
    if (!constraint.mAngularOnly) {
        j.angular = constraint.mAngular0;
        impScaleIn(j.angular, impulse);
        impApply(constraint.mBody0, j);
        j.linear = nxVecNeg(j.linear);
        j.angular = constraint.mAngular1;
        impScaleIn(j.angular, -impulse);
        impApply(constraint.mBody1, j);
    } else {
        addAngularImpulse(constraint.mBody0, j.linear);
        addAngularImpulse(constraint.mBody1, nxVecNeg(j.linear));
    }
}
