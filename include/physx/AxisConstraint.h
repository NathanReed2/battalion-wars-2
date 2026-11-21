// AxisConstraint: one constrained axis between two solver bodies (computeSpringDamper, setContactForceDwordOffset).
#ifndef PHYSX_AXISCONSTRAINT_H
#define PHYSX_AXISCONSTRAINT_H

#include "physx/px_types.h"
#include "physx/NxVec3.h"
#include "physx/NxMat33.h"

// The body record an axis constraint points to.
struct SolverBodyData {
  NxVec3 mLinearVelocity;  // dotted with the linear axis
  u8 pad_0C[4];
  NxVec3 mAngularVelocity; // dotted with the angular axes
  u8 pad_1C[4];
  f32 mInvMass;             // scales the linear axis
  NxVec3 mBiasedLinearVelocity;           // copied to the body
  NxVec3 mBiasedAngularVelocity;           // copied to the body
  u8 pad_3C[4];
  NxMat33 mInvInertia;      // multiplies the angular axes
};

// An impulse at a solver body, linear and angular parts (SpatialVec, as passed to
// SolverBody::applyImpulseImmediately).
struct sPxImpulse {
    NxVec3 linear;
    NxVec3 angular;
};

// 0x18 bytes: two vectors the solver keeps on the stack and destroys.
class SpatialVec {
public:
    ~SpatialVec();

  NxVec3 mTop;
  NxVec3 mBottom;
};

class AxisConstraint {
public:
    AxisConstraint();
    static void* operator new[](unsigned long size);               // the SDK's allocator, type 4 (inline in Joint.cpp)
    static void operator delete[](void* block);                    // the SDK's allocator (inline in Joint.cpp)
    f32 computeRelativeVelocity() const;
    void computeUnitResponse(f32* response, f32* invResponse);
    void computeSpringDamper(f32 spring, f32 damping);
    void setContactForceDwordOffset(unsigned int offset);

  NxVec3 mLinear;    // the linear axis, the same for both bodies; the angular axis when mAngularOnly
  f32 mTargetVelocity;
  NxVec3 mAngular0;  // body 0's angular axis
  f32 mError;
  NxVec3 mAngular1;  // body 1's angular axis
  f32 mAccumulatedImpulse;
  NxVec3 mAngular0Response;
  f32 mAccumulatedForce;
  NxVec3 mAngular1Response;
  f32 mMaxForce;     // FLT_MAX
  SolverBodyData* mBody0;
  SolverBodyData* mBody1;
  void* mpOwner;   // the owner
  u32 mSolverType : 5;
  u32 mDisabled : 1;            // the solvers skip the row
  u32 mSaturated : 1;            // set by frictionSolve when the friction saturates
  u32 mLimitSide : 2;
  u32 mUnilateral : 1;            // type 0 or 2
  u32 mAngularOnly : 1;           // only the bodies' angular velocities along mLinear
  u32 mUnbreakable : 1;
  u32 mContactForceDwordOffset : 10; // setContactForceDwordOffset
  u32 mFrictionForceDwordOffset : 10;
  f32 mInvResponse; // computeSpringDamper: the inverse response over (1 + spring * it)
  f32 mErrorGain; // computeSpringDamper: the same times damping when damping >= 0
};

#endif
