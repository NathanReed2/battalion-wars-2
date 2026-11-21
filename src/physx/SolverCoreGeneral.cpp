// SolverCoreGeneral.cpp: the general solver core.

#include "physx/NxQuatOps.h"
#include "physx/AxisConstraint.h"
#include "physx/Joint.h"
#include "physx/Material.h"
#include "physx/NearPhasePairCache.h"
#include "physx/NxMat33.h"
#include "physx/NxMat34.h"
#include "physx/NxQuat.h"
#include "physx/NxUserAllocator.h"
#include "physx/NxVec3.h"
#include "physx/NxVecOps.h"
#include "physx/PhysicsSDK.h"
#include "physx/NxContactStreamIterator.h"
#include "physx/NxShapeInterface.h"
#include "physx/Body.h"
#include "physx/CapsuleShape.h"
#include "physx/NPhaseContext.h"
#include "physx/Shape.h"
#include "physx/Scene.h"
#include "physx/SIP.h"
#include "physx/px_libc.h"
#include "physx/px_types.h"
#include "game/net/placement_new.h"
#include "physx/JointRows.h"
#include "physx/JointBodies.h" // isFixed, bodiesFixed
#include "physx/NxVecInline.h"
#include "physx/NxMatInline.h"

// The solver's body record (allocator type 0x27 for its arrays)
class SolverBody : public SolverBodyData {
public:
    SolverBody();
    ~SolverBody();
    static void* operator new[](unsigned long size)
    {
        return gPxAllocator->malloc(size, 0x27);
    }
    static void operator delete(void* block)
    {
        gPxAllocator->free(block);
    }
    static void operator delete[](void* block);

  u32 mSolverIterationCount; // the solver iterations its rows take part in (generalSolver: while above them)
};

inline void* AxisConstraint::operator new[](unsigned long size)
{
    return gPxAllocator->malloc(size, 4);
}

inline void AxisConstraint::operator delete[](void* block)
{
    gPxAllocator->free(block);
}

class SolverCoreGeneral {
public:
    void generalSolver(f32 dt, unsigned int iterations, AxisConstraint* constraints, unsigned int count, SolverBody* bodies,
                       unsigned int bodyCount);
    void freeSolverBodies(SolverBody* bodies);
    void freeAxisConstraints(AxisConstraint* constraints);
};

#include "physx/SolverCore.h"

// A constraint row's owner as the solvers call it (a joint or a contact patch): slot 0 for a skipped
// type 6 row, slot 2 when the row's force reaches its limit
class Solvable {
public:
    virtual void onRowSkipped();
    virtual void onRowReset();
    virtual void onForceLimit(AxisConstraint* constraint, f32 force);
    virtual void onImpulseApplied(AxisConstraint* constraint, f32 force, f32 dt);
};

// Articulation.cpp's applyImpulse(f32, AxisConstraint&); the solvers pass their step too
extern "C" void applyImpulse__FfR14AxisConstraint(f32 impulse, AxisConstraint& constraint, f32 dt);

// The solve per row type
typedef void (*AxisConstraintSolve)(f32 dt, AxisConstraint& c);
extern AxisConstraintSolve gAxisConstraintSolvers[];

extern "C" void* __vt__17SolverCoreGeneral[]; // the general solver core's table

// v * f by value (the SDK's NxVec3 operator*, inline: its temporaries on the stack)
static inline NxVec3 solverProduct(const NxVec3& v, f32 f)
{
    f32 x = v.x * f;
    f32 y = v.y * f;
    f32 z = v.z * f;
    return NxVec3(x, y, z);
}

static inline void solverAdd(NxVec3& v, const NxVec3& d)
{
    v.x += d.x;
    v.y += d.y;
    v.z += d.z;
}

static inline void solverSub(NxVec3& v, const NxVec3& d)
{
    v.x -= d.x;
    v.y -= d.y;
    v.z -= d.z;
}
extern "C" void freeAxisConstraints__17SolverCoreGeneralFP14AxisConstraint();
extern "C" void freeSolverBodies__17SolverCoreGeneralFP10SolverBody();
extern "C" void generalSolver__17SolverCoreGeneralFfUiP14AxisConstraintUiP10SolverBodyUi();

void SolverBody::operator delete[](void* block);

// the general solver core's constructor: its table
extern "C" void* __ct__17SolverCoreGeneralFv(void* self)
{
    *(void**)self = __vt__17SolverCoreGeneral;
    return self;
}

// the rows solved once per iteration while either body takes part in more of them
// (by its iteration count), then once more with the owner told the force (slot 3), the bodies' velocities kept, and a last
// pass with the bias cleared (but a type 0 row's positive one; a type 6 row tells its owner, slot 1)
void SolverCoreGeneral::generalSolver(f32 dt, unsigned int iterations, AxisConstraint* constraints, unsigned int count,
                                      SolverBody* bodies, unsigned int bodyCount)
{
    unsigned int i = iterations;
    if (i > 1) {
        AxisConstraint* last = constraints + count;
        for (; i > 1; i--) {
            for (AxisConstraint* c = constraints; c != last; c++) {
                if (static_cast<SolverBody*>(c->mBody0)->mSolverIterationCount >= i ||
                    static_cast<SolverBody*>(c->mBody1)->mSolverIterationCount >= i) {
                    gAxisConstraintSolvers[c->mSolverType](dt, *c);
                }
            }
        }
    }
    AxisConstraint* end = constraints + count;
    for (AxisConstraint* c = constraints; c != end; c++) {
        if (static_cast<SolverBody*>(c->mBody0)->mSolverIterationCount >= 1 || static_cast<SolverBody*>(c->mBody1)->mSolverIterationCount >= 1) {
            gAxisConstraintSolvers[c->mSolverType](dt, *c);
        }
        ((Solvable*)c->mpOwner)->onImpulseApplied(c, c->mAccumulatedImpulse, dt);
    }
    for (SolverBody* b = bodies; b != bodies + bodyCount; b++) {
        b->mBiasedLinearVelocity = b->mLinearVelocity;
        b->mBiasedAngularVelocity = b->mAngularVelocity;
    }
    for (; constraints != end; constraints++) {
        if (constraints->mSolverType != 0 || !(constraints->mError > 0.0f)) {
            constraints->mError = 0.0f;
            if (constraints->mSolverType == 6) {
                ((Solvable*)constraints->mpOwner)->onRowReset();
            }
        }
        gAxisConstraintSolvers[constraints->mSolverType](dt, *constraints);
    }
}

// a row without friction: the force accumulated within [-limit, limit] (the owner told when it is reached), the
// bias row kept non-negative for the one-sided types, the impulse applied
void noFrictionSolve(f32 dt, AxisConstraint& c)
{
    if (c.mDisabled) {
        if (c.mSolverType == 6) {
            ((Solvable*)c.mpOwner)->onRowSkipped();
        }
        return;
    }
    f32 v = c.computeRelativeVelocity();
    f32 maxForce, accumulated, goal, gain;
    goal = c.mTargetVelocity;
    maxForce = c.mMaxForce;
    f32 error = goal - v;
    gain = c.mInvResponse;
    accumulated = c.mAccumulatedForce;
    f32 minForce = -maxForce;
    f32 delta = gain * error;
    f32 force = accumulated + delta;
    if (force < minForce) {
        ((Solvable*)c.mpOwner)->onForceLimit(&c, force);
        delta = minForce - c.mAccumulatedForce;
        c.mAccumulatedForce = minForce;
    } else if (force > maxForce) {
        ((Solvable*)c.mpOwner)->onForceLimit(&c, force);
        delta = c.mMaxForce - c.mAccumulatedForce;
        c.mAccumulatedForce = c.mMaxForce;
    } else {
        c.mAccumulatedForce = force;
    }
    f32 impulse = delta - c.mError * c.mErrorGain;
    f32 bias = c.mAccumulatedImpulse + impulse;
    f32 zero = 0.0f;
    if (c.mUnilateral && bias < zero) {
        impulse = zero - c.mAccumulatedImpulse;
        c.mAccumulatedImpulse = zero;
    } else {
        c.mAccumulatedImpulse = bias;
    }
    if (impulse != 0.0f) {
        applyImpulse__FfR14AxisConstraint(impulse, c, dt);
    }
}

// a friction row: the accumulated impulse scaled back to the normal force times the coefficient when beyond it
// (flag bit 6 set), the change applied
void frictionSolve(f32 dt, AxisConstraint& c)
{
    if (c.mDisabled) {
        if (c.mSolverType == 6) {
            ((Solvable*)c.mpOwner)->onRowSkipped();
        }
        return;
    }
    f32 v = c.computeRelativeVelocity();
    f32 delta = c.mInvResponse * -(c.mError + v);
    f32 accumulated = c.mAccumulatedImpulse + delta;
    f32 magnitude = fabsf(accumulated);
    if (magnitude > c.mMaxForce) {
        c.mSaturated = 1;
        f32 ratio = c.mAccumulatedForce;
        accumulated *= ratio * c.mMaxForce / magnitude;
        delta = accumulated - c.mAccumulatedImpulse;
    }
    c.mAccumulatedImpulse = accumulated;
    if (delta != 0.0f) {
        applyImpulse__FfR14AxisConstraint(delta, c, dt);
    }
}

// (row type 4): a contact's friction row: frictionSolve with the relative velocity and the
// impulse inline
extern "C" void linearFrictionSolve__FfR14AxisConstraint(f32 dt, AxisConstraint& c)
{
    if (c.mDisabled) {
        if (c.mSolverType == 6) {
            ((Solvable*)c.mpOwner)->onRowSkipped();
        }
        return;
    }
    SolverBodyData* body0 = c.mBody0;
    SolverBodyData* body1 = c.mBody1;
    f32 v1, v0;
    v0 = nxDot(c.mLinear, body0->mLinearVelocity) + nxDot(c.mAngular0, body0->mAngularVelocity);
    v1 = nxDot(c.mLinear, body1->mLinearVelocity) + nxDot(c.mAngular1, body1->mAngularVelocity);
    v0 -= v1;  // in place
    f32 delta = c.mInvResponse * -(c.mError + v0);
    f32 accumulated = c.mAccumulatedImpulse + delta;
    f32 magnitude = fabsf(accumulated);
    if (magnitude > c.mMaxForce) {
        c.mSaturated = 1;
        accumulated *= c.mAccumulatedForce * c.mMaxForce / magnitude;
        delta = accumulated - c.mAccumulatedImpulse;
    }
    c.mAccumulatedImpulse = accumulated;
    if (0.0f != delta) {
        NxVec3 linear = solverProduct(c.mLinear, delta);
        solverAdd(c.mBody0->mLinearVelocity, solverProduct(linear, c.mBody0->mInvMass));
        solverAdd(c.mBody0->mAngularVelocity, NxVec3(c.mAngular0Response.x * delta, c.mAngular0Response.y * delta, c.mAngular0Response.z * delta));
        solverSub(c.mBody1->mLinearVelocity, solverProduct(linear, c.mBody1->mInvMass));
        solverSub(c.mBody1->mAngularVelocity, NxVec3(c.mAngular1Response.x * delta, c.mAngular1Response.y * delta, c.mAngular1Response.z * delta));
    }
}

// (row type 0): a contact row: noFrictionSolve's one-sided impulse with the relative velocity
// inline and the impulse applied through the bodies' precomputed angular changes
extern "C" void contactSolve__FfR14AxisConstraint(f32 dt, AxisConstraint& c)
{
    SolverBodyData* body0 = c.mBody0;
    SolverBodyData* body1 = c.mBody1;
    f32 v = nxDot(c.mLinear, body0->mLinearVelocity) + nxDot(c.mAngular0, body0->mAngularVelocity);
    v -= nxDot(c.mLinear, body1->mLinearVelocity) + nxDot(c.mAngular1, body1->mAngularVelocity);
    f32 delta = c.mInvResponse * (c.mTargetVelocity - v);
    c.mAccumulatedForce += delta;
    f32 impulse = delta - c.mError * c.mErrorGain;
    f32 bias = c.mAccumulatedImpulse + impulse;
    if (bias < 0.0f) {
        impulse = -c.mAccumulatedImpulse;
        c.mAccumulatedImpulse = 0.0f;
    } else {
        c.mAccumulatedImpulse = bias;
    }
    if (0.0f != impulse) {
        NxVec3 linear = solverProduct(c.mLinear, impulse);
        solverAdd(c.mBody0->mLinearVelocity, solverProduct(linear, c.mBody0->mInvMass));
        solverAdd(c.mBody0->mAngularVelocity, NxVec3(c.mAngular0Response.x * impulse, c.mAngular0Response.y * impulse, c.mAngular0Response.z * impulse));
        solverSub(c.mBody1->mLinearVelocity, solverProduct(linear, c.mBody1->mInvMass));
        solverSub(c.mBody1->mAngularVelocity, NxVec3(c.mAngular1Response.x * impulse, c.mAngular1Response.y * impulse, c.mAngular1Response.z * impulse));
    }
}

// (row type 7): a one-sided row with the accumulated force capped at the
// row's limit (the owner told the force, slot 2, and the impulse cut back to the cap); the relative velocity
// as AxisConstraint::computeRelativeVelocity writes it
extern "C" void breakableInequalitySolve__FfR14AxisConstraint(f32 dt, AxisConstraint& c)
{
    SolverBodyData* body0 = c.mBody0;
    SolverBodyData* body1 = c.mBody1;
    f32 v = nxDot(c.mLinear, body0->mLinearVelocity) + nxDot(c.mAngular0, body0->mAngularVelocity);
    v -= nxDot(c.mLinear, body1->mLinearVelocity) + nxDot(c.mAngular1, body1->mAngularVelocity);
    f32 delta = c.mInvResponse * (c.mTargetVelocity - v);
    c.mAccumulatedForce += delta;
    f32 impulse = delta - c.mError * c.mErrorGain;
    f32 bias = c.mAccumulatedImpulse + impulse;
    if (bias < 0.0f) {
        impulse = -c.mAccumulatedImpulse;
        c.mAccumulatedImpulse = 0.0f;
    } else if (c.mAccumulatedForce > c.mMaxForce) {
        ((Solvable*)c.mpOwner)->onForceLimit(&c, c.mAccumulatedForce);
        f32 cap = c.mMaxForce;
        f32 old = c.mAccumulatedForce;
        c.mAccumulatedForce = cap;
        f32 cut = cap - old;
        impulse = cut - c.mError * c.mErrorGain;
        c.mAccumulatedImpulse += impulse;
    } else {
        c.mAccumulatedImpulse = bias;
    }
    if (0.0f != impulse) {
        NxVec3 linear = solverProduct(c.mLinear, impulse);
        solverAdd(c.mBody0->mLinearVelocity, solverProduct(linear, c.mBody0->mInvMass));
        solverAdd(c.mBody0->mAngularVelocity, NxVec3(c.mAngular0Response.x * impulse, c.mAngular0Response.y * impulse, c.mAngular0Response.z * impulse));
        solverSub(c.mBody1->mLinearVelocity, solverProduct(linear, c.mBody1->mInvMass));
        solverSub(c.mBody1->mAngularVelocity, NxVec3(c.mAngular1Response.x * impulse, c.mAngular1Response.y * impulse, c.mAngular1Response.z * impulse));
    }
}

extern "C" void solverCoreGeneralRestoreVectorCW(SolverCore*) {}

extern "C" void solverCoreGeneralResetVectorCW(SolverCore*) {}

void SolverCoreGeneral::freeSolverBodies(SolverBody* bodies)
{
    if (bodies) {
        delete[] bodies;
    }
}

SolverBody::~SolverBody() {}

void SolverBody::operator delete[](void* block)
{
    gPxAllocator->free(block);
}

// the bodies' array
extern "C" SolverBody* allocSolverBodies__17SolverCoreGeneralFUi(SolverCoreGeneral*, u32 count)
{
    return new SolverBody[count];
}

SolverBody::SolverBody() {}

void SolverCoreGeneral::freeAxisConstraints(AxisConstraint* constraints)
{
    if (constraints) {
        delete[] constraints;
    }
}

// the constraints' array
extern "C" AxisConstraint* allocAxisConstraints__17SolverCoreGeneralFUi(SolverCoreGeneral*, u32 count)
{
    return new AxisConstraint[count];
}

AxisConstraint::AxisConstraint() {}

// the general solver core's deleting destructor
extern "C" SolverCore* __dt__17SolverCoreGeneralFv(SolverCore* self, int flag)
{
    if (self && flag > 0) {
        gPxAllocator->free(self);
    }
    return self;
}

AxisConstraintSolve gAxisConstraintSolvers[] = {
    contactSolve__FfR14AxisConstraint, noFrictionSolve, noFrictionSolve, noFrictionSolve, linearFrictionSolve__FfR14AxisConstraint, frictionSolve, noFrictionSolve, breakableInequalitySolve__FfR14AxisConstraint,
};

// the general solver core's vtable
extern "C" void* __vt__17SolverCoreGeneral[] = {
    0, 0, (void*)__dt__17SolverCoreGeneralFv, (void*)generalSolver__17SolverCoreGeneralFfUiP14AxisConstraintUiP10SolverBodyUi,
    (void*)allocAxisConstraints__17SolverCoreGeneralFUi, (void*)freeAxisConstraints__17SolverCoreGeneralFP14AxisConstraint, (void*)allocSolverBodies__17SolverCoreGeneralFUi,
    (void*)freeSolverBodies__17SolverCoreGeneralFP10SolverBody, (void*)solverCoreGeneralResetVectorCW, (void*)solverCoreGeneralRestoreVectorCW,
};
