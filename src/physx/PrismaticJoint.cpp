// PrismaticJoint.cpp: the prismatic joint.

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

// A body's solver record: the row reads its 3x3 matrix.
struct sJointSolverBody {
  u8 pad_00[0x40];
  NxMat33 mInvInertia;
};

// One constraint row of the row container (jointAddRow appends it).
struct sAxisConstraintRow {
  NxVec3 mLinear;               // the plane normal
  f32 mTargetVelocity;
  NxVec3 mAngular0;               // lever arm of body 0 cross the normal
  f32 mError;
  NxVec3 mAngular1;               // lever arm of body 1 cross the normal
  f32 mAccumulatedImpulse;
  NxVec3 mAngular0Response;               // body 0's matrix times mAngular0
  f32 mAccumulatedForce;
  NxVec3 mAngular1Response;               // body 1's matrix times mAngular1
  f32 mMaxForce;
  sJointSolverBody* mBody0;
  sJointSolverBody* mBody1;
  Constraint* mpOwner;   // the row's owner: a Joint or a contact patch
  u32 mType : 5;
  u32 mDisabled : 1;
  u32 mFrictionSaturated : 3;
  u32 mUnilateral : 1;
  u32 mAngularOnly : 1;
  u32 mBreakExempt : 1;           // does nothing when it is set
  u32 mContactForceDwordOffset : 10;
  u32 mSpareBits : 10;
  f32 mInvResponse;
  f32 mErrorGain;
};

// The allocator of the container's rows.
class AxisConstraintRowAllocator {
public:
    virtual void releaseSolver() = 0;
    virtual void generalSolver() = 0;
    virtual sAxisConstraintRow* allocate(u32 capacity) = 0;
    virtual void release(sAxisConstraintRow* rows) = 0;
};

// The row container (jointAddRow grows it).
struct sAxisConstraintRowPool {
    sAxisConstraintRow* getRow(u32 index);

  sJointSolverBody* mpDefaultBody;   // a new row's two bodies
  AxisConstraintRowAllocator* allocator;
  sAxisConstraintRow* rows;
  u32 capacity;
  u32 count;
};

extern "C" sAxisConstraintRow* jointAddRow(Joint* joint, sAxisConstraintRowPool* rows);

inline void Joint::operator delete(void* block)
{
    gPxAllocator->free(block);
}
extern "C" void PxNormalToTangents(const NxVec3* normal, NxVec3* tangent0, NxVec3* tangent1); // Observable

extern "C" Joint* __ct__5JointFUlRC11NvJointDesc(void* self, u32 type, const NvJointDesc& desc);
extern "C" void* __dt__5JointFv(Joint* self, int flag); // Joint's destructor
extern "C" NxMat33 multiply(const NxMat33& first, const NxMat33& second); // Actor.cpp: the product

// The joint creators: allocated (the SDK's allocator, a type each), constructed
// from Joint's and the kind's descriptions, the joint interface registered with addJoint and returned
extern "C" Joint* __ct__14PrismaticJointFRC11NvJointDescRC20NvJointPrismaticDesc(void* self, const NvJointDesc& desc, const void* kindDesc); // the prismatic joint
extern "C" const void* __vt__14PrismaticJoint[]; // the prismatic core's table

extern "C" void updateDerived__14PrismaticJointFv(Joint* self); // the prismatic core's own description part
#include "physx/PrismaticJoint.h"

// The three joint cores' deleting destructors (Joint's, then the SDK allocator's free under the flag), their
// release (through the virtual destructor), their loadFromDesc and their empty methods
static inline Joint* jointDelete(Joint* self, int flag)
{
    if (self) {
        __dt__5JointFv(self, 0);
        if (flag > 0) {
            gPxAllocator->free(self);
        }
    }
    return self;
}

extern "C" void updateDerived__14PrismaticJointFv(Joint* self); // the prismatic core's own description part

// The Np joints' thunks (this - 4)
static inline Joint* jointOf(u8* base)
{
    return (Joint*)(base - 4);
}
extern "C" void addLimitPlane__5JointFRC6NxVec3R6NxVec3();
extern "C" void solve__8SolvableFf();
extern "C" void zeroBias__8SolvableFv();
extern "C" void constraintGetBodyFromNvJoint();
extern "C" void jointGetNpJoint();
extern "C" void jointSetMaxDistance();
extern "C" void jointSetMinDistance();
extern "C" void jointSetDistanceFlags();
extern "C" void jointGetMaxDistance();
extern "C" void jointGetMinDistance();
extern "C" void jointGetDistanceFlags();
extern "C" void jointSetPulley();
extern "C" void jointSetTargetDistance();
extern "C" void jointSetStiffness();
extern "C" void jointSetRatio();
extern "C" void jointGetPulley();
extern "C" void jointGetTargetDistance();
extern "C" void jointGetStiffness();
extern "C" void jointGetRatio();
extern "C" void jointSetLimits();
extern "C" void jointGetLimits();
extern "C" void jointSetMotor();
extern "C" void jointGetMotor();
extern "C" void jointSetSpring();
extern "C" void jointGetSpring();
extern "C" void jointSetProjection();
extern "C" void jointGetProjection();
extern "C" void jointGetAngleExternal();
extern "C" void jointSetSphereTwistLimit();
extern "C" void jointGetSphereTwistLimit();
extern "C" void jointSetSwingLimit();
extern "C" void jointGetSwingLimit();
extern "C" void jointSetFlags();
extern "C" void jointGetFlags();
extern "C" void jointSetTwistSpring();
extern "C" void jointSetSwingSpring();
extern "C" void jointSetJointSpring();
extern "C" void jointGetTwistSpring();
extern "C" void jointGetSwingSpring();
extern "C" void jointGetJointSpring();
extern "C" void jointSetSwingAxis();
extern "C" void jointGetSwingAxis();
extern "C" void jointSetProjectionDistance();
extern "C" void jointGetProjectionDistance();
extern "C" void jointGetLinMotion();
extern "C" void jointGetAngMotion();
extern "C" void jointGetLinearLimit();
extern "C" void jointGetSwing1Limit();
extern "C" void jointGetSwing2Limit();
extern "C" void jointGetTwistLimit();
extern "C" void jointGetLinDrive();
extern "C" void jointGetSwingDrive();
extern "C" void jointGetTwistDrive();
extern "C" void jointGetSlerpDrive();
extern "C" void jointGetDrivePQ();
extern "C" void jointGetDriveVel();
extern "C" void jointGetProjectionParams();
extern "C" void jointSetDriveP();
extern "C" void jointSetDriveQ();
extern "C" void jointSetDriveLinearVelocity();
extern "C" void jointSetDriveAngularVelocity();
extern "C" void jointGetGearRatio();
extern "C" void jointComShiftUpdate();
extern "C" void jointSetGearRatio();
extern "C" void jointSetProjectionParams();
extern "C" void jointSetDriveVel();
extern "C" void jointSetDrivePQ();
extern "C" void jointSetSlerpDrive();
extern "C" void jointSetTwistDrive();
extern "C" void jointSetSwingDrive();
extern "C" void jointSetLinDrive();
extern "C" void jointSetTwistLimit();
extern "C" void jointSetSwing2Limit();
extern "C" void jointSetSwing1Limit();
extern "C" void jointSetLinearLimit();
extern "C" void jointSetAngMotion();
extern "C" void jointSetLinMotion();
extern "C" void jointGetGearRatioViaNv();
extern "C" void jointSetDriveAngularVelocityViaNv();
extern "C" void jointSetDriveLinearVelocityViaNv();
extern "C" void jointSetDriveQViaNv();
extern "C" void jointSetDrivePViaNv();
extern "C" void jointGetProjectionParamsViaNv();
extern "C" void jointGetDriveVelViaNv();
extern "C" void jointGetDrivePQViaNv();
extern "C" void jointGetSlerpDriveViaNv();
extern "C" void jointGetTwistDriveViaNv();
extern "C" void jointGetSwingDriveViaNv();
extern "C" void jointGetLinDriveViaNv();
extern "C" void jointGetTwistLimitViaNv();
extern "C" void jointGetSwing2LimitViaNv();
extern "C" void jointGetSwing1LimitViaNv();
extern "C" void jointGetLinearLimitViaNv();
extern "C" void jointGetAngMotionViaNv();
extern "C" void jointGetLinMotionViaNv();
extern "C" void jointGetProjectionDistanceViaNv();
extern "C" void jointSetProjectionDistanceViaNv();
extern "C" void jointGetSwingAxisViaNv();
extern "C" void jointSetSwingAxisViaNv();
extern "C" void jointGetJointSpringViaNv();
extern "C" void jointGetSwingSpringViaNv();
extern "C" void jointGetTwistSpringViaNv();
extern "C" void jointSetJointSpringViaNv();
extern "C" void jointSetSwingSpringViaNv();
extern "C" void jointSetTwistSpringViaNv();
extern "C" void jointGetFlagsViaNv();
extern "C" void jointSetFlagsViaNv();
extern "C" void jointGetSwingLimitViaNv();
extern "C" void jointSetSwingLimitViaNv();
extern "C" void jointGetSphereTwistLimitViaNv();
extern "C" void jointSetSphereTwistLimitViaNv();
extern "C" void jointGetAngleExternalViaNv();
extern "C" void jointGetProjectionViaNv();
extern "C" void jointSetProjectionViaNv();
extern "C" void jointGetSpringViaNv();
extern "C" void jointSetSpringViaNv();
extern "C" void jointGetMotorViaNv();
extern "C" void jointSetMotorViaNv();
extern "C" void jointGetLimitsViaNv();
extern "C" void jointSetLimitsViaNv();
extern "C" void jointGetRatioViaNv();
extern "C" void jointGetStiffnessViaNv();
extern "C" void jointGetTargetDistanceViaNv();
extern "C" void jointGetPulleyViaNv();
extern "C" void jointSetRatioViaNv();
extern "C" void jointSetStiffnessViaNv();
extern "C" void jointSetTargetDistanceViaNv();
extern "C" void jointSetPulleyViaNv();
extern "C" void jointGetDistanceFlagsViaNv();
extern "C" void jointGetMinDistanceViaNv();
extern "C" void jointGetMaxDistanceViaNv();
extern "C" void jointSetDistanceFlagsViaNv();
extern "C" void jointSetMinDistanceViaNv();
extern "C" void jointSetMaxDistanceViaNv();
extern "C" void jointGetNextLimitPlaneViaNv();
extern "C" void jointHasMoreLimitPlanesViaNv();
extern "C" void jointResetLimitPlaneIteratorViaNv();
extern "C" void jointPurgeLimitPlanesViaNv();
extern "C" void jointAddLimitPlaneViaNv();
extern "C" void jointGetLimitPointViaNv();
extern "C" void jointSetLimitPointViaNv();
extern "C" void jointGetNextInSceneViaNv();
extern "C" void jointGetProjectionModeViaNv();
extern "C" void jointSetProjectionModeViaNv();
extern "C" void jointGetPublicFlagsViaNv();
extern "C" void jointSetPublicFlagsViaNv();
extern "C" void jointGetTypeViaNv();
extern "C" void jointGetStateViaNv();
extern "C" void jointBreakViaNv();
extern "C" void jointSetBreakForceViaNv();
extern "C" void jointGetBreakForceViaNv();
extern "C" void jointSetFrameViaNv();
extern "C" void jointSetFrameQViaNv();
extern "C" void jointSetFramePViaNv();
extern "C" void jointGetFrameQViaNv();
extern "C" void jointGetFramePViaNv();
extern "C" void jointGetNpJointViaNv();
extern "C" void jointSetNpJointViaNv();
extern "C" void jointGetSceneViaNv();
extern "C" void getBody__10ConstraintFUi();
extern "C" void getFrameP__5JointFUi();
extern "C" void getFrameQ__5JointFUi();
extern "C" void getLimitPoint__5JointFR6NxVec3();
extern "C" void getNextInScene__5JointFv();
extern "C" void getNextLimitPlane__5JointFR6NxVec3Rf();
extern "C" void getProjectionMode__5JointFv();
extern "C" void getPublicFlags__5JointCFv();
extern "C" void getScene__5JointFv();
extern "C" void getState__5JointFv();
extern "C" void getType__5JointFv();
extern "C" void hasMoreLimitPlanes__5JointFv();
extern "C" void loadFromDesc__5JointFRC11NvJointDesc();
extern "C" void purgeLimitPlanes__5JointFv();
extern "C" void resetLimitPlaneIterator__5JointFv();
extern "C" void setBreakForce__5JointFff();
extern "C" void setFrameP__5JointFUiRC6NxVec3();
extern "C" void setFrameQ__5JointFUiRC6NxQuat();
extern "C" void setFrame__5JointFUiRC6NxVec3RC6NxQuat();
extern "C" void setLimitPoint__5JointFR6NxVec3i();
extern "C" void setNpJoint__5JointFP7NpJoint();
extern "C" void setProjectionMode__5JointF21NxJointProjectionMode();
extern "C" void setPublicFlags__5JointFUi();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointPointOnLineDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC23NvJointPointOnPlaneDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC16NvJointFixedDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC19NvJointRevoluteDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC21NvJointSphereicalDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC19NvJointDistanceDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC17NvJointPulleyDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC13NvJointD6Desc();
extern "C" void processLimitsToAxisConstraints__5JointFPvf();
extern "C" void projectPose__5JointFPv();
extern "C" void breakJoint__5JointFv();
extern "C" void notifyMaxForceExceeded__5JointFPvf();
extern "C" void applyImpulse__5JointFR6NxVec3ff();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointCylindricalDesc();

extern "C" void getBreakForce__5JointCFRfRf(Joint* self, f32& maxForce, f32& maxTorque);

// the prismatic joint core's constructor: Joint's (type 0x80), the three table pointers, its own part
extern "C" Joint* __ct__14PrismaticJointFRC11NvJointDescRC20NvJointPrismaticDesc(void* self, const NvJointDesc& desc,
                                                                                const void* kindDesc)
{
    __ct__5JointFUlRC11NvJointDesc(self, 0x80, desc);
    ((const void**)self)[2] = __vt__14PrismaticJoint;
    ((const void**)self)[0] = &__vt__14PrismaticJoint[2];
    ((const void**)self)[1] = &__vt__14PrismaticJoint[8];
    updateDerived__14PrismaticJointFv((Joint*)self);
    return (Joint*)self;
}

// the prismatic core's loadFromDesc: Joint's description, then its own part
extern "C" void prismaticJointLoadFromDesc(Joint* self, const NvJointDesc& desc)
{
    self->Joint::loadFromDesc(desc);
    updateDerived__14PrismaticJointFv(self);
}

extern "C" Joint* __dt__14PrismaticJointFv(Joint* self, int flag)
{
    return jointDelete(self, flag);
}

extern "C" void prismaticJointRelease(Joint* joint)
{
    delete joint;
}
extern "C" void __opR5Joint__14PrismaticJointFv(Joint*) {}
extern "C" void prismaticJointGetJoint(Joint*) {}

// the prismatic core's own part: the bodies' relative orientation, conj(conj(q0) q1) (q0 the identity
// without a first body)
extern "C" void updateDerived__14PrismaticJointFv(Joint* self)
{
    NxQuat& q = *(NxQuat*)((PrismaticJoint*)self)->pad_130;
    if (self->mBody[0]) {
        q = self->mBody[0]->mPoseQuat;
    } else {
        q.x = 0.0f;
        q.y = 0.0f;
        q.z = 0.0f;
        q.w = 1.0f;
    }
    q.x = -q.x;
    q.y = -q.y;
    q.z = -q.z;
    if (self->mBody[1]) {
        nxQuatMultiplyBy(q, self->mBody[1]->mPoseQuat);
    }
    q.x = -q.x;
    q.y = -q.y;
    q.z = -q.z;
}

// a body's orientation quaternion, out of line
extern "C" const NxQuat* getPoseQuatInline__4BodyCFv(const Body* body)
{
    return &body->mPoseQuat;
}

// the prismatic joint's rows: the slide axis (the fixed body's, or the bodies' mean), two linear rows
// across it at each of the two anchor pairs, then three angular rows holding the relative orientation
extern "C" void processToAxisConstraints__14PrismaticJointFR18AxisConstraintPoolf(PrismaticJoint* self, sAxisConstraintRowPool* rows, f32 dt)
{
    NxVec3 p0;
    NxVec3 p1;
    NxVec3 t0;
    NxVec3 t1;
    NxVec3 axis;
    NxVec3 r0;
    NxVec3 r1;
    NxVec3 a0;
    NxVec3 a1;
    NxVec3 q0;
    NxVec3 q1;
    NxVec3 zero(0.0f, 0.0f, 0.0f);
    sJointSolverBody* body0 = self->mBody[0] ? bodyGetSolverBody(self->mBody[0]) : 0;
    sJointSolverBody* body1 = self->mBody[1] ? bodyGetSolverBody(self->mBody[1]) : 0;
    if (!self->mBody[0]) {
        axis = *jointGetFrameAxis(self, 0);
        PxNormalToTangents(&axis, &t0, &t1);
        bodyLocalToWorldPoint(self->mBody[1], *jointGetFrameOrigin(self, 1), &p1);
        bodyLocalToWorldVector(self->mBody[1], *jointGetFrameAxis(self, 1), &r1);
        r1 += p1;
        PxClosestPointOnLine(jointGetFrameAxis(self, 0), jointGetFrameOrigin(self, 0), &p1, &p0);
        p1 -= *bodyGetPosition(self->mBody[1]);
    } else if (!self->mBody[1]) {
        axis = *jointGetFrameAxis(self, 1);
        PxNormalToTangents(&axis, &t0, &t1);
        bodyLocalToWorldPoint(self->mBody[0], *jointGetFrameOrigin(self, 0), &p0);
        bodyLocalToWorldVector(self->mBody[0], *jointGetFrameAxis(self, 0), &r0);
        r0 += p0;
        PxClosestPointOnLine(jointGetFrameAxis(self, 1), jointGetFrameOrigin(self, 1), &p0, &p1);
        p0 -= *bodyGetPosition(self->mBody[0]);
    } else {
        bodyLocalToWorldVector(self->mBody[0], *jointGetFrameAxis(self, 0), &r0);
        bodyLocalToWorldVector(self->mBody[1], *jointGetFrameAxis(self, 1), &r1);
        axis = r0 + r1;
        axis.normalize();
        PxNormalToTangents(&axis, &t0, &t1);
        bodyLocalToWorldPoint(self->mBody[0], *jointGetFrameOrigin(self, 0), &a0);
        bodyLocalToWorldPoint(self->mBody[1], *jointGetFrameOrigin(self, 1), &a1);
        NxVec3 mid = (a0 + a1) * 0.5f;
        f32 d0 = axis.dot(a0 - mid);
        f32 d1 = axis.dot(a1 - mid);
        f32 d = d0 - d1;
        if (-1.0f < d) {
            d1 = d - 1.0f >= 0.0f ? d1 : d0 + 1.0f;
        }
        q0 = axis * d0 + mid;
        q1 = axis * d1 + mid;
        PxClosestPointOnLine(&r0, &a0, &q0, &p0);
        PxClosestPointOnLine(&r1, &a1, &q0, &p1);
        p0 -= *bodyGetPosition(self->mBody[0]);
        p1 -= *bodyGetPosition(self->mBody[1]);
    }
    NxVec3 offset;
    constraintGetRotatedPointsDistance(self, &p0, &p1, &offset);
    f32 invDt = 1.0f / dt;
    f32 error0 = invDt * offset.dot(t0);
    f32 error1 = invDt * offset.dot(t1);
    axisConstraintInit(jointAddRow(self, rows), 1, body0, body1, &p0, &p1, &t0, self, error0, self->mMaxForce);
    axisConstraintInit(jointAddRow(self, rows), 1, body0, body1, &p0, &p1, &t1, self, error1, self->mMaxForce);
    if (!self->mBody[0]) {
        PxClosestPointOnLine(jointGetFrameAxis(self, 0), jointGetFrameOrigin(self, 0), &r1, &p0);
        p1 = r1 - *bodyGetPosition(self->mBody[1]);
    } else if (!self->mBody[1]) {
        PxClosestPointOnLine(jointGetFrameAxis(self, 1), jointGetFrameOrigin(self, 1), &r0, &p1);
        p0 = r0 - *bodyGetPosition(self->mBody[0]);
    } else {
        PxClosestPointOnLine(&r0, &a0, &q1, &p0);
        PxClosestPointOnLine(&r1, &a1, &q1, &p1);
        p0 -= *bodyGetPosition(self->mBody[0]);
        p1 -= *bodyGetPosition(self->mBody[1]);
    }
    constraintGetRotatedPointsDistance(self, &p0, &p1, &offset);
    error0 = invDt * offset.dot(t0);
    error1 = invDt * offset.dot(t1);
    axisConstraintInit(jointAddRow(self, rows), 1, body0, body1, &p0, &p1, &t0, self, error0, self->mMaxForce);
    axisConstraintInit(jointAddRow(self, rows), 1, body0, body1, &p0, &p1, &t1, self, error1, self->mMaxForce);

    NxQuat q;
    if (self->mBody[0]) {
        __as__6NxQuatFRC6NxQuat((NxJointLimitSoftDesc*)&q, (const NxJointLimitSoftDesc*)getPoseQuatInline__4BodyCFv(self->mBody[0]));
    } else {
        zero__6NxQuatFv(&q);
    }
    q.conjugate();
    if (self->mBody[1]) {
        q *= *getPoseQuatInline__4BodyCFv(self->mBody[1]);
    }
    q *= *(NxQuat*)self->pad_130;
    if (q.w < 0.0f) {
        q *= -1.0f;
    }
    NxVec3 error;
    if (self->mBody[0]) {
        bodyLocalToWorldVector(self->mBody[0], NxVec3(q.x, q.y, q.z), &error);
    } else {
        error = NxVec3(q.x, q.y, q.z);
    }
    f32 ex = 2.0f * error.x / -dt;
    f32 ey = 2.0f * error.y / -dt;
    f32 ez = 2.0f * error.z / -dt;
    init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3ffR8Solvable(jointAddRow(self, rows), 3, body0, body1, &gNxVec3AxisX, self, ex, self->mMaxTorque);
    init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3ffR8Solvable(jointAddRow(self, rows), 3, body0, body1, &gNxVec3AxisY, self, ey, self->mMaxTorque);
    init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3ffR8Solvable(jointAddRow(self, rows), 3, body0, body1, &gNxVec3AxisZ, self, ez, self->mMaxTorque);
}
extern "C" void visualize__14PrismaticJointFRQ212NxFoundation15DebugRenderable(Joint*) {}

extern "C" void prismaticJointReleaseViaNv(u8* base)
{
    prismaticJointRelease(jointOf(base));
}

extern "C" void prismaticJointLoadFromDescViaNv(u8* base, const NvJointDesc& desc)
{
    prismaticJointLoadFromDesc(jointOf(base), desc);
}

extern "C" const void* __vt__14PrismaticJoint[] = {
    0, 0, 0, 0, (void*)solve__8SolvableFf, (void*)zeroBias__8SolvableFv, (void*)notifyMaxForceExceeded__5JointFPvf, (void*)applyImpulse__5JointFR6NxVec3ff, 0,
    0, (void*)prismaticJointLoadFromDescViaNv, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointCylindricalDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointPointOnLineDesc,
    (void*)loadFromDesc__7NvJointFRC11NvJointDescRC23NvJointPointOnPlaneDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC16NvJointFixedDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC19NvJointRevoluteDesc,
    (void*)loadFromDesc__7NvJointFRC11NvJointDescRC21NvJointSphereicalDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC19NvJointDistanceDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC17NvJointPulleyDesc,
    (void*)loadFromDesc__7NvJointFRC11NvJointDescRC13NvJointD6Desc, (void*)prismaticJointReleaseViaNv, (void*)jointGetSceneViaNv, (void*)jointSetNpJointViaNv,
    (void*)jointGetNpJointViaNv, (void*)jointGetFramePViaNv, (void*)jointGetFrameQViaNv, (void*)jointSetFramePViaNv, (void*)jointSetFrameQViaNv,
    (void*)jointSetFrameViaNv, (void*)jointGetBreakForceViaNv, (void*)jointSetBreakForceViaNv, (void*)jointBreakViaNv, (void*)jointGetStateViaNv,
    (void*)constraintGetBodyFromNvJoint, (void*)jointGetTypeViaNv, (void*)jointSetPublicFlagsViaNv, (void*)jointGetPublicFlagsViaNv, (void*)jointSetProjectionModeViaNv,
    (void*)jointGetProjectionModeViaNv, (void*)jointGetNextInSceneViaNv, (void*)jointSetLimitPointViaNv, (void*)jointGetLimitPointViaNv, (void*)jointAddLimitPlaneViaNv,
    (void*)jointPurgeLimitPlanesViaNv, (void*)jointResetLimitPlaneIteratorViaNv, (void*)jointHasMoreLimitPlanesViaNv, (void*)jointGetNextLimitPlaneViaNv, (void*)jointSetMaxDistanceViaNv,
    (void*)jointSetMinDistanceViaNv, (void*)jointSetDistanceFlagsViaNv, (void*)jointGetMaxDistanceViaNv, (void*)jointGetMinDistanceViaNv, (void*)jointGetDistanceFlagsViaNv,
    (void*)jointSetPulleyViaNv, (void*)jointSetTargetDistanceViaNv, (void*)jointSetStiffnessViaNv, (void*)jointSetRatioViaNv, (void*)jointGetPulleyViaNv,
    (void*)jointGetTargetDistanceViaNv, (void*)jointGetStiffnessViaNv, (void*)jointGetRatioViaNv, (void*)jointSetLimitsViaNv, (void*)jointGetLimitsViaNv,
    (void*)jointSetMotorViaNv, (void*)jointGetMotorViaNv, (void*)jointSetSpringViaNv, (void*)jointGetSpringViaNv, (void*)jointSetProjectionViaNv,
    (void*)jointGetProjectionViaNv, (void*)jointGetAngleExternalViaNv, (void*)jointSetSphereTwistLimitViaNv, (void*)jointGetSphereTwistLimitViaNv, (void*)jointSetSwingLimitViaNv,
    (void*)jointGetSwingLimitViaNv, (void*)jointSetFlagsViaNv, (void*)jointGetFlagsViaNv, (void*)jointSetTwistSpringViaNv, (void*)jointSetSwingSpringViaNv,
    (void*)jointSetJointSpringViaNv, (void*)jointGetTwistSpringViaNv, (void*)jointGetSwingSpringViaNv, (void*)jointGetJointSpringViaNv, (void*)jointSetSwingAxisViaNv,
    (void*)jointGetSwingAxisViaNv, (void*)jointSetProjectionDistanceViaNv, (void*)jointGetProjectionDistanceViaNv, (void*)jointGetLinMotionViaNv, (void*)jointGetAngMotionViaNv,
    (void*)jointGetLinearLimitViaNv, (void*)jointGetSwing1LimitViaNv, (void*)jointGetSwing2LimitViaNv, (void*)jointGetTwistLimitViaNv, (void*)jointGetLinDriveViaNv,
    (void*)jointGetSwingDriveViaNv, (void*)jointGetTwistDriveViaNv, (void*)jointGetSlerpDriveViaNv, (void*)jointGetDrivePQViaNv, (void*)jointGetDriveVelViaNv,
    (void*)jointGetProjectionParamsViaNv, (void*)jointSetDrivePViaNv, (void*)jointSetDriveQViaNv, (void*)jointSetDriveLinearVelocityViaNv, (void*)jointSetDriveAngularVelocityViaNv,
    (void*)jointGetGearRatioViaNv, (void*)getBody__10ConstraintFUi, (void*)visualize__14PrismaticJointFRQ212NxFoundation15DebugRenderable, (void*)getFrameP__5JointFUi,
    (void*)getFrameQ__5JointFUi, (void*)setFrameP__5JointFUiRC6NxVec3, (void*)setFrameQ__5JointFUiRC6NxQuat,
    (void*)setFrame__5JointFUiRC6NxVec3RC6NxQuat, (void*)loadFromDesc__5JointFRC11NvJointDesc, (void*)jointSetMaxDistance,
    (void*)jointSetMinDistance, (void*)jointSetDistanceFlags, (void*)jointGetMaxDistance, (void*)jointGetMinDistance, (void*)jointGetDistanceFlags,
    (void*)getBreakForce__5JointCFRfRf, (void*)setBreakForce__5JointFff, (void*)jointSetPulley, (void*)jointSetTargetDistance,
    (void*)jointSetStiffness, (void*)jointSetRatio, (void*)jointGetPulley, (void*)jointGetTargetDistance, (void*)jointGetStiffness,
    (void*)jointGetRatio, (void*)jointSetLimits, (void*)jointGetLimits, (void*)jointSetMotor, (void*)jointGetMotor,
    (void*)jointSetSpring, (void*)jointGetSpring, (void*)jointSetProjection, (void*)jointGetProjection, (void*)jointGetAngleExternal,
    (void*)jointSetSphereTwistLimit, (void*)jointGetSphereTwistLimit, (void*)jointSetSwingLimit, (void*)jointGetSwingLimit, (void*)jointSetTwistSpring,
    (void*)jointSetSwingSpring, (void*)jointSetJointSpring, (void*)jointGetTwistSpring, (void*)jointGetSwingSpring, (void*)jointGetJointSpring,
    (void*)jointSetSwingAxis, (void*)jointGetSwingAxis, (void*)jointSetProjectionDistance, (void*)jointGetProjectionDistance, (void*)jointSetLinMotion,
    (void*)jointGetLinMotion, (void*)jointSetAngMotion, (void*)jointGetAngMotion, (void*)jointSetLinearLimit, (void*)jointSetSwing1Limit,
    (void*)jointSetSwing2Limit, (void*)jointSetTwistLimit, (void*)jointGetLinearLimit, (void*)jointGetSwing1Limit, (void*)jointGetSwing2Limit,
    (void*)jointGetTwistLimit, (void*)jointSetLinDrive, (void*)jointGetLinDrive, (void*)jointSetSwingDrive, (void*)jointGetSwingDrive,
    (void*)jointSetTwistDrive, (void*)jointGetTwistDrive, (void*)jointSetSlerpDrive, (void*)jointGetSlerpDrive, (void*)jointSetFlags,
    (void*)jointGetFlags, (void*)jointSetDrivePQ, (void*)jointGetDrivePQ, (void*)jointSetDriveVel, (void*)jointGetDriveVel,
    (void*)jointSetProjectionParams, (void*)jointGetProjectionParams, (void*)jointSetDriveP, (void*)jointSetDriveQ, (void*)jointSetDriveLinearVelocity,
    (void*)jointSetDriveAngularVelocity, (void*)jointSetGearRatio, (void*)jointGetGearRatio, (void*)getState__5JointFv,
    (void*)setLimitPoint__5JointFR6NxVec3i, (void*)getLimitPoint__5JointFR6NxVec3,
    (void*)addLimitPlane__5JointFRC6NxVec3R6NxVec3, (void*)purgeLimitPlanes__5JointFv,
    (void*)resetLimitPlaneIterator__5JointFv, (void*)hasMoreLimitPlanes__5JointFv,
    (void*)getNextLimitPlane__5JointFR6NxVec3Rf, (void*)getType__5JointFv, (void*)getNextInScene__5JointFv,
    (void*)notifyMaxForceExceeded__5JointFPvf, (void*)__dt__14PrismaticJointFv, (void*)processToAxisConstraints__14PrismaticJointFR18AxisConstraintPoolf, (void*)processLimitsToAxisConstraints__5JointFPvf,
    (void*)projectPose__5JointFPv, (void*)jointComShiftUpdate, (void*)applyImpulse__5JointFR6NxVec3ff, (void*)breakJoint__5JointFv,
    (void*)setPublicFlags__5JointFUi, (void*)getPublicFlags__5JointCFv, (void*)getScene__5JointFv,
    (void*)setNpJoint__5JointFP7NpJoint, (void*)jointGetNpJoint, (void*)setProjectionMode__5JointF21NxJointProjectionMode,
    (void*)getProjectionMode__5JointFv, (void*)prismaticJointRelease, (void*)__opR5Joint__14PrismaticJointFv, (void*)prismaticJointGetJoint,
    (void*)prismaticJointLoadFromDesc,
};
