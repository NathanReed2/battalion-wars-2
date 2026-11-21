// PulleyJoint.cpp: the pulley joint.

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

// The record the scene's broken-joint list holds.
struct sJointBreakRecord {
    sJointBreakRecord(NvJoint& joint, f32 impulse)
        : joint(&joint)
        , impulse(impulse)
    {
    }
    static void* operator new(unsigned long size, int type)
    {
        return gPxAllocator->malloc(size, type);
    }
  sJointBreakRecord* next;
  NvJoint* joint;
  f32 impulse;
};

// What a body's solver record points to: the record reads its 3x3.
struct sJointSolverBody {
  u8 pad_00[0x40];
  NxMat33 mInvInertia;
};

// One constraint row (0x68 bytes) of the row container (jointAddRow appends it).
struct sAxisConstraintRow {
  NxVec3 mLinear;               // the plane normal
  f32 mTargetVelocity;
  NxVec3 mAngular0;               // lever arm of body 0 cross the normal
  f32 mError;
  NxVec3 mAngular1;               // lever arm of body 1 cross the normal
  f32 mAccumulatedImpulse;
  NxVec3 mAngular0Response;               // the angular part's response on body 0
  f32 mAccumulatedForce;
  NxVec3 mAngular1Response;               // the angular part's response on body 1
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

// What allocates the container's rows.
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
extern "C" void sceneQueueEvent(Scene* scene, sJointBreakRecord* record);                // Scene.cpp: links it into the event list

#define JOINT_STATE(flags) (((flags) >> 3) & 3)
#define JOINT_SET_STATE(flags, state) ((flags) = ((flags) & ~0x18) | ((state) << 3))
#define JOINT_BROKEN 2

inline void Joint::operator delete(void* block)
{
    gPxAllocator->free(block);
}

// getState() == NX_JS_BROKEN as an inline test
static inline bool jointIsBroken(const Joint* joint)
{
    return JOINT_STATE(joint->mFlags) == JOINT_BROKEN;
}

// ---- the pulley and revolute joint cores' members and their Np thunks, the solver's small
// vector helpers, NxMat33's out of line members) ----

#include "physx/PulleyJoint.h"

extern "C" f32 absInline__6NxMathFf(f32 a);                                                              // NxMath::abs
extern "C" f32 sign__6NxMathFf(f32 f);                                                              // NxMath::sign
extern "C" void setBreakExempt__14AxisConstraintFv(sAxisConstraintRow* row);                                            // Articulation: the motor row's finish
extern "C" void initCallbackRow__14AxisConstraintFP8SolvableP10SolverBodyP10SolverBody(sAxisConstraintRow* row, Joint* joint, sJointSolverBody* body0, sJointSolverBody* body1); // Articulation: the rope's row

// The pulley rope's velocity on a body: its linear and angular rows against the body's velocities
static inline f32 pulleyVelocity(const SolverBodyData* body, const NxVec3& linear, const NxVec3& angular)
{
    return nxDot(linear, body->mLinearVelocity) + nxDot(angular, body->mAngularVelocity);
}

// A body's velocities changed by its inverse mass and inertia times an impulse's linear and angular parts
// (SolverBody::applyImpulseImmediately)
static inline void pulleyApply(SolverBodyData* body, const NxVec3& linear, const NxVec3& angular)
{
    NxVec3 dl = nxVecScaled(linear, body->mInvMass);
    body->mLinearVelocity.x += dl.x;
    body->mLinearVelocity.y += dl.y;
    body->mLinearVelocity.z += dl.z;
    NxVec3 da = nxMatTimes(body->mInvInertia, angular);
    body->mAngularVelocity.x += da.x;
    body->mAngularVelocity.y += da.y;
    body->mAngularVelocity.z += da.z;
}

// The pulley joint core
extern "C" void setFlags__11PulleyJointFUi(PulleyJoint* self, u32 flags);
extern "C" void setMotor__11PulleyJointFRC11NxMotorDesc(PulleyJoint* self, const NxMotorDesc& motor);             // setMotor
extern "C" bool getMotor__11PulleyJointCFR11NxMotorDesc(PulleyJoint* self, NxMotorDesc& motor);                   // getMotor
extern "C" void pulleyJointRelease(Joint* self);                                          // release
extern "C" void loadFromDesc__11PulleyJointFRC11NvJointDescRC17NvJointPulleyDesc(PulleyJoint* self, void* a, void* b);                        // loadFromDesc

// The pulley joint's own description (0x34 bytes): its two pulleys, the rope's distance, stiffness and ratio, the
// motor and the flags
struct NvJointPulleyDesc {
  NxVec3 pulley[2];
  f32 distance;
  f32 stiffness;
  f32 ratio;
  f32 velTarget;
  f32 maxForce;
  u32 freeSpin;
  u32 flags;
};

#include "physx/NpJointDesc.h"

// The pulley part of a joint description (NvJointPulleyDesc): the pulleys, the rope's distance,
// stiffness and ratio, the motor, the flags
struct sPulleyJointCoreDesc {
  NxVec3 pulley[2];
  f32 distance;
  f32 stiffness;
  f32 ratio;
  NxMotorDesc motor;
  u32 flags;
};

extern "C" Joint* __ct__5JointFUlRC11NvJointDesc(void* self, u32 type, const NvJointDesc& desc);
extern "C" const void* __vt__11PulleyJoint[]; // the pulley core's three tables

// the Np pulley joint's thunks
static inline PulleyJoint* pulleyOf(u8* base)
{
    return (PulleyJoint*)(base - 4);
}

// The revolute joint core
#include "physx/RevoluteJoint.h"
extern "C" void* __dt__5JointFv(Joint* self, int flag); // Joint's destructor
extern "C" NxMat33 multiply(const NxMat33& first, const NxMat33& second); // Actor.cpp: the product
struct sPulleyJointCoreDesc;
extern "C" Joint* __ct__11PulleyJointFRC11NvJointDescRC17NvJointPulleyDesc(PulleyJoint* self, const NvJointDesc& desc, const sPulleyJointCoreDesc* pulley); // the pulley joint

// The three joint cores' deleting destructors (Joint's, then the SDK allocator's free under the flag), their
// release (through the virtual destructor), their loadFromDesc (Joint's) and their empty methods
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
extern "C" void addLimitPlane__5JointFRC6NxVec3R6NxVec3();
extern "C" void constraintGetBodyFromNvJoint();
extern "C" void jointGetNpJoint();
extern "C" void jointSetMaxDistance();
extern "C" void jointSetMinDistance();
extern "C" void jointSetDistanceFlags();
extern "C" void jointGetMaxDistance();
extern "C" void jointGetMinDistance();
extern "C" void jointGetDistanceFlags();
extern "C" void jointSetLimits();
extern "C" void jointGetLimits();
extern "C" void jointSetSpring();
extern "C" void jointGetSpring();
extern "C" void jointSetProjection();
extern "C" void jointGetProjection();
extern "C" void jointGetAngleExternal();
extern "C" void jointSetSphereTwistLimit();
extern "C" void jointGetSphereTwistLimit();
extern "C" void jointSetSwingLimit();
extern "C" void jointGetSwingLimit();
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
extern "C" void jointGetSwingLimitViaNv();
extern "C" void jointSetSwingLimitViaNv();
extern "C" void jointGetSphereTwistLimitViaNv();
extern "C" void jointSetSphereTwistLimitViaNv();
extern "C" void jointGetAngleExternalViaNv();
extern "C" void jointGetProjectionViaNv();
extern "C" void jointSetProjectionViaNv();
extern "C" void jointGetSpringViaNv();
extern "C" void jointSetSpringViaNv();
extern "C" void jointGetLimitsViaNv();
extern "C" void jointSetLimitsViaNv();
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
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC13NvJointD6Desc();
extern "C" void processLimitsToAxisConstraints__5JointFPvf();
extern "C" void projectPose__5JointFPv();
extern "C" void breakJoint__5JointFv();
extern "C" void notifyMaxForceExceeded__5JointFPvf();
extern "C" void applyImpulse__5JointFR6NxVec3ff();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC20NvJointPrismaticDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointCylindricalDesc();

extern "C" void bodyRowResponse(SolverBodyData* body, const SpatialVec* row, SpatialVec* response);
extern "C" void getBreakForce__5JointCFRfRf(Joint* self, f32& maxForce, f32& maxTorque);

// the pulley joint core's constructor: Joint's (type 0x1000), the three table pointers, the
// motor's defaults, then the description's pulley part
extern "C" Joint* __ct__11PulleyJointFRC11NvJointDescRC17NvJointPulleyDesc(PulleyJoint* self, const NvJointDesc& desc, const sPulleyJointCoreDesc* pulley)
{
    __ct__5JointFUlRC11NvJointDesc(self, 0x1000, desc);
    ((const void**)self)[2] = __vt__11PulleyJoint;
    ((const void**)self)[0] = &__vt__11PulleyJoint[2];
    ((const void**)self)[1] = &__vt__11PulleyJoint[8];
    NxMotorDesc& motor = *(NxMotorDesc*)&self->mMotorVelTarget;
    motor.velTarget = 3.402823466e+38f;
    motor.maxForce = 0.0f;
    motor.freeSpin = 0;
    self->mPulley[0] = pulley->pulley[0];
    self->mPulley[1] = pulley->pulley[1];
    self->mDistance = pulley->distance;
    self->mStiffness = pulley->stiffness;
    self->mRatio = pulley->ratio;
    motor = pulley->motor;
    self->mPulleyFlags = pulley->flags;
    return self;
}

// loadFromDesc: Joint's description, then the pulley part
extern "C" void loadFromDesc__11PulleyJointFRC11NvJointDescRC17NvJointPulleyDesc(PulleyJoint* self, void* a, void* b)
{
    self->Joint::loadFromDesc(*(const NvJointDesc*)a);
    const NvJointPulleyDesc& pulley = *(const NvJointPulleyDesc*)b;
    u32 flags, freeSpin;
    f32 maxForce, velTarget, ratio, stiffness, distance, z1, y1, x1, z0, y0, x0;
    x0 = pulley.pulley[0].x;
    y0 = pulley.pulley[0].y;
    z0 = pulley.pulley[0].z;
    x1 = pulley.pulley[1].x;
    y1 = pulley.pulley[1].y;
    z1 = pulley.pulley[1].z;
    distance = pulley.distance;
    stiffness = pulley.stiffness;
    ratio = pulley.ratio;
    velTarget = pulley.velTarget;
    maxForce = pulley.maxForce;
    freeSpin = pulley.freeSpin;
    flags = pulley.flags;
    self->mPulley[0].x = x0;
    self->mPulley[0].y = y0;
    self->mPulley[0].z = z0;
    self->mPulley[1].x = x1;
    self->mPulley[1].y = y1;
    self->mPulley[1].z = z1;
    self->mDistance = distance;
    self->mStiffness = stiffness;
    self->mRatio = ratio;
    self->mMotorVelTarget = velTarget;
    self->mMotorMaxForce = maxForce;
    self->mMotorFreeSpin = freeSpin;
    self->mPulleyFlags = flags;
}

extern "C" PulleyJoint* __dt__11PulleyJointFv(PulleyJoint* self, int flag)
{
    jointDelete(self, flag);
    return self;
}

extern "C" void pulleyJointRelease(Joint* self)
{
    delete self;
}
extern "C" void __opR5Joint__11PulleyJointFv(Joint*) {}
extern "C" void getJoint__11PulleyJointFv(Joint*) {}
extern "C" void isPulleyJoint__11PulleyJointFv(Joint*) {}

// the pulley core's flags and motor (flag 2)
extern "C" void setFlags__11PulleyJointFUi(PulleyJoint* self, u32 flags)
{
    self->mPulleyFlags = flags;
}

extern "C" void setMotor__11PulleyJointFRC11NxMotorDesc(PulleyJoint* self, const NxMotorDesc& motor)
{
    self->mMotorVelTarget = motor.velTarget;
    self->mMotorMaxForce = motor.maxForce;
    self->mMotorFreeSpin = motor.freeSpin;
    self->mPulleyFlags |= 2;
}

extern "C" bool getMotor__11PulleyJointCFR11NxMotorDesc(PulleyJoint* self, NxMotorDesc& motor)
{
    motor.velTarget = self->mMotorVelTarget;
    motor.maxForce = self->mMotorMaxForce;
    motor.freeSpin = self->mMotorFreeSpin;
    return (self->mPulleyFlags >> 1) & 1;
}

// the pulley's rows: each body's anchor and its rope towards its pulley, the rope's stiffness
// impulse factor, a limit row when the rope is too long (or rigid), the two motor rows, then each body's rope rows and
// their response for the impulse
extern "C" void pulleyJointAddRows(PulleyJoint* self, sAxisConstraintRowPool* rows, f32 dt)
{
    NxVec3 points[2];
    NxVec3 arms[2];
    NxVec3 dirs[2];
    f32 lengths[2];
    for (u32 i = 0; i < 2; i++) {
        if (self->mBody[i]) {
            bodyLocalToWorldVector(self->mBody[i], *jointGetFrameOrigin(self, i), &arms[i]);
            points[i] = arms[i] + *bodyGetPosition(self->mBody[i]);
        } else {
            arms[i] = *jointGetFrameOrigin(self, i);
            points[i] = *jointGetFrameOrigin(self, i);
        }
        dirs[i] = self->mPulley[i] - points[i];
        lengths[i] = dirs[i].normalize();
    }
    lengths[1] *= self->mRatio;
    f32 length = lengths[0] + lengths[1];
    self->mBias = self->mStiffness * (self->mDistance - length) / dt;
    self->mSolverBody0 = self->mBody[0] ? (u32)bodyGetSolverBody(self->mBody[0]) : 0;
    self->mSolverBody1 = self->mBody[1] ? (u32)bodyGetSolverBody(self->mBody[1]) : 0;
    if (self->mBias < 0.0f || (self->mPulleyFlags & 1)) {
        sAxisConstraintRow* row = jointAddRow(self, rows);
        initCallbackRow__14AxisConstraintFP8SolvableP10SolverBodyP10SolverBody(row, self, (sJointSolverBody*)self->mSolverBody0, (sJointSolverBody*)self->mSolverBody1);
    }
    if ((self->mPulleyFlags & 2) && self->mMotorVelTarget != 0.0f) {
        f32 force = absInline__6NxMathFf(self->mMotorVelTarget);
        f32 sign = sign__6NxMathFf(self->mMotorVelTarget);
        f32 range = 0.1f * self->mDistance;
        if (sign > 0.0f && lengths[0] < range) {
            f32 scale = lengths[0] / range;
            if (scale < 0.0f) {
                scale = 0.0f;
            }
            force *= scale;
        }
        if (sign < 0.0f && lengths[0] > self->mDistance - range) {
            f32 scale = (self->mDistance - lengths[0]) / range;
            if (scale < 0.0f) {
                scale = 0.0f;
            }
            force *= scale;
        }
        sAxisConstraintRow* row = jointAddRow(self, rows);
        if (self->mMotorFreeSpin) {
            axisConstraintInit(row, 0, (sJointSolverBody*)self->mSolverBody0, 0, &arms[0], &NxVec3(0.0f, 0.0f, 0.0f),
                        &(dirs[0] * sign), self, 0.0f, self->mMotorMaxForce);
        } else {
            axisConstraintInit(row, 1, (sJointSolverBody*)self->mSolverBody0, 0, &arms[0], &NxVec3(0.0f, 0.0f, 0.0f),
                        &(dirs[0] * sign), self, sign * (self->mDistance - length), self->mMotorMaxForce);
        }
        setTargetVelocity__14AxisConstraintFf((NxJointLimitSoftDesc*)row, force * self->mRatio);
        setBreakExempt__14AxisConstraintFv(row);
        sAxisConstraintRow* row1 = jointAddRow(self, rows);
        if (self->mMotorFreeSpin) {
            axisConstraintInit(row1, 0, (sJointSolverBody*)self->mSolverBody1, 0, &arms[1], &NxVec3(0.0f, 0.0f, 0.0f),
                        &(dirs[1] * -sign), self, 0.0f, self->mMotorMaxForce);
        } else {
            axisConstraintInit(row1, 1, (sJointSolverBody*)self->mSolverBody1, 0, &arms[1], &NxVec3(0.0f, 0.0f, 0.0f),
                        &(dirs[1] * -sign), self, sign * -(self->mDistance - length), self->mMotorMaxForce);
        }
        setTargetVelocity__14AxisConstraintFf((NxJointLimitSoftDesc*)row1, force);
        setBreakExempt__14AxisConstraintFv(row1);
    }
    *(NxVec3*)&self->mDir0X = dirs[0];
    *(NxVec3*)&self->mDir1X = dirs[1];
    ((NxVec3*)&self->mAngular0X)->cross(arms[0], *(NxVec3*)&self->mDir0X);
    ((NxVec3*)&self->mAngular1X)->cross(arms[1], *(NxVec3*)&self->mDir1X);
    self->mAppliedImpulseSum = 0.0f;
    self->mImpulseSum = 0.0f;
    SpatialVec response0;
    SpatialVec response1;
    SpatialVec row;
    if (self->mSolverBody0) {
        row.mTop = *(NxVec3*)&self->mDir0X;
        row.mBottom = *(NxVec3*)&self->mAngular0X;
        bodyRowResponse((SolverBodyData*)self->mSolverBody0, &row, &response0);
    }
    if (self->mSolverBody1) {
        row.mTop = *(NxVec3*)&self->mDir1X;
        row.mBottom = *(NxVec3*)&self->mAngular1X;
        bodyRowResponse((SolverBodyData*)self->mSolverBody1, &row, &response1);
    }
    NxVec3 unused0;
    NxVec3 unused1;
    f32 mass;
    if (self->mSolverBody0) {
        mass = ((NxVec3*)&self->mAngular0X)->dot(response0.mTop) + ((NxVec3*)&self->mDir0X)->dot(response0.mBottom);
    } else {
        mass = 0.0f;
    }
    if (self->mSolverBody1) {
        mass += ((NxVec3*)&self->mAngular1X)->dot(response1.mTop) + ((NxVec3*)&self->mDir1X)->dot(response1.mBottom);
    }
    self->mEffectiveMass = (double)(mass != 0.0f ? 1.0f / mass : 0.0f);
    f32 relaxation = 0.7f;
    self->mSoftEffectiveMass = self->mEffectiveMass * relaxation;
}

// a row's response on a body: its angular part through the inverse inertia, its linear part times the inverse mass
extern "C" void bodyRowResponse(SolverBodyData* body, const SpatialVec* row, SpatialVec* response)
{
    const NxMat33& m = body->mInvInertia;
    const NxVec3& v = row->mBottom;
    f32 x = m.m[0][0] * v.x + m.m[0][1] * v.y + m.m[0][2] * v.z;
    f32 y = m.m[1][0] * v.x + m.m[1][1] * v.y + m.m[1][2] * v.z;
    f32 z = m.m[2][0] * v.x + m.m[2][1] * v.y + m.m[2][2] * v.z;
    response->mTop = NxVec3(x, y, z);
    f32 invMass = body->mInvMass;
    response->mBottom = nxVecScaled(row->mTop, invMass);
}

// the rope's impulse: the bodies' velocity along it against the rope's stiffness, the total kept
// under the break force (a break record when it is crossed), then applied to the bodies
extern "C" void pulleyApplyImpulse(PulleyJoint* self)
{
    if (jointIsBroken(self)) {
        return;
    }
    SolverBodyData* body0 = (SolverBodyData*)self->mSolverBody0;
    f32 velocity;
    if (body0) {
        velocity = pulleyVelocity(body0, *(NxVec3*)&self->mDir0X, *(NxVec3*)&self->mAngular0X);
    } else {
        velocity = 0.0f;
    }
    SolverBodyData* body1 = (SolverBodyData*)self->mSolverBody1;
    if (body1) {
        velocity += pulleyVelocity(body1, *(NxVec3*)&self->mDir1X, *(NxVec3*)&self->mAngular1X);
    }
    f32 target = 0.0f;
    f32 delta = (target - velocity) * self->mEffectiveMass;
    f32 total = self->mImpulseSum + delta;
    if (self->mMaxForce < 3.402823466e+38f) {
        if (total > self->mMaxForce) {
            JOINT_SET_STATE(self->mFlags, JOINT_BROKEN);
            sceneQueueEvent(self->mScene, new (0x1B) sJointBreakRecord(*self, total));
            total = self->mMaxForce;
            delta = total - self->mImpulseSum;
        }
        self->mImpulseSum = total;
    }
    f32 impulse = delta - self->mBias * self->mSoftEffectiveMass;
    self->mImpulseSum = total;
    self->mAppliedImpulseSum += impulse;
    if (impulse != 0.0f) {
        NxVec3 angular;
        NxVec3 linear;
        body0 = (SolverBodyData*)self->mSolverBody0;
        if (body0) {
            linear = nxVecScaled(*(NxVec3*)&self->mDir0X, impulse);
            angular = *(NxVec3*)&self->mAngular0X;
            angular.x *= impulse;
            angular.y *= impulse;
            angular.z *= impulse;
            pulleyApply(body0, linear, angular);
        }
        body1 = (SolverBodyData*)self->mSolverBody1;
        if (body1) {
            linear = nxVecScaled(*(NxVec3*)&self->mDir1X, impulse);
            angular = *(NxVec3*)&self->mAngular1X;
            angular.x *= impulse;
            angular.y *= impulse;
            angular.z *= impulse;
            pulleyApply(body1, linear, angular);
        }
    }
}

extern "C" void visualize__11PulleyJointFRQ212NxFoundation15DebugRenderable() {}

// getPulley
extern "C" void setPulley__11PulleyJointFUiRC6NxVec3(PulleyJoint* self, int i, const NxVec3& pulley)
{
    self->mPulley[i] = pulley;
}

extern "C" void setTargetDistance__11PulleyJointFf(PulleyJoint* self, f32 distance)
{
    self->mDistance = distance;
}

extern "C" void setStiffness__11PulleyJointFf(PulleyJoint* self, f32 stiffness)
{
    self->mStiffness = stiffness;
}

extern "C" void setRatio__11PulleyJointFf(PulleyJoint* self, f32 ratio)
{
    self->mRatio = ratio;
}

extern "C" void getPulley__11PulleyJointCFUi(NxVec3* result, PulleyJoint* self, u32 i)
{
    *result = self->mPulley[i];
}

extern "C" f32 getTargetDistance__11PulleyJointCFv(const PulleyJoint* self)
{
    return self->mDistance;
}

extern "C" f32 getStiffness__11PulleyJointCFv(const PulleyJoint* self)
{
    return self->mStiffness;
}

extern "C" f32 getRatio__11PulleyJointCFv(const PulleyJoint* self)
{
    return self->mRatio;
}

extern "C" u32 getFlags__11PulleyJointCFv(const PulleyJoint* self)
{
    return self->mPulleyFlags;
}

extern "C" void zeroBias__11PulleyJointFv(PulleyJoint* self)
{
    self->mBias = 0.0f;
}

extern "C" u32 pulleyJointGetFlagsViaNv(u8* base)
{
    return getFlags__11PulleyJointCFv(pulleyOf(base));
}

extern "C" void pulleyJointSetFlagsViaNv(u8* base, u32 flags)
{
    setFlags__11PulleyJointFUi(pulleyOf(base), flags);
}

extern "C" bool pulleyJointGetMotorViaNv(u8* base, NxMotorDesc& motor)
{
    return getMotor__11PulleyJointCFR11NxMotorDesc(pulleyOf(base), motor);
}

extern "C" void pulleyJointSetMotorViaNv(u8* base, const NxMotorDesc& motor)
{
    setMotor__11PulleyJointFRC11NxMotorDesc(pulleyOf(base), motor);
}

extern "C" f32 pulleyJointGetRatioViaNv(u8* base)
{
    return getRatio__11PulleyJointCFv(pulleyOf(base));
}

extern "C" f32 pulleyJointGetStiffnessViaNv(u8* base)
{
    return getStiffness__11PulleyJointCFv(pulleyOf(base));
}

extern "C" f32 pulleyJointGetTargetDistanceViaNv(u8* base)
{
    return getTargetDistance__11PulleyJointCFv(pulleyOf(base));
}

extern "C" void pulleyJointGetPulleyViaNv(NxVec3* result, u8* base, u32 i)
{
    getPulley__11PulleyJointCFUi(result, pulleyOf(base), i);
}

extern "C" void pulleyJointSetRatioViaNv(u8* base, f32 ratio)
{
    setRatio__11PulleyJointFf(pulleyOf(base), ratio);
}

extern "C" void pulleyJointSetStiffnessViaNv(u8* base, f32 stiffness)
{
    setStiffness__11PulleyJointFf(pulleyOf(base), stiffness);
}

extern "C" void pulleyJointSetTargetDistanceViaNv(u8* base, f32 distance)
{
    setTargetDistance__11PulleyJointFf(pulleyOf(base), distance);
}

extern "C" void pulleyJointSetPulleyViaNv(u8* base, int i, const NxVec3& pulley)
{
    setPulley__11PulleyJointFUiRC6NxVec3(pulleyOf(base), i, pulley);
}

extern "C" void pulleyJointReleaseViaNv(u8* base)
{
    pulleyJointRelease(pulleyOf(base));
}

extern "C" void pulleyJointLoadFromDescViaNv(u8* base, void* a, void* b)
{
    loadFromDesc__11PulleyJointFRC11NvJointDescRC17NvJointPulleyDesc(pulleyOf(base), a, b);
}

extern "C" const void* __vt__11PulleyJoint[] = {
    0, 0, 0, 0, (void*)pulleyApplyImpulse, (void*)zeroBias__11PulleyJointFv, (void*)notifyMaxForceExceeded__5JointFPvf,
    (void*)applyImpulse__5JointFR6NxVec3ff, 0, 0, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC20NvJointPrismaticDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointCylindricalDesc,
    (void*)loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointPointOnLineDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC23NvJointPointOnPlaneDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC16NvJointFixedDesc,
    (void*)loadFromDesc__7NvJointFRC11NvJointDescRC19NvJointRevoluteDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC21NvJointSphereicalDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC19NvJointDistanceDesc,
    (void*)pulleyJointLoadFromDescViaNv, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC13NvJointD6Desc, (void*)pulleyJointReleaseViaNv, (void*)jointGetSceneViaNv,
    (void*)jointSetNpJointViaNv, (void*)jointGetNpJointViaNv, (void*)jointGetFramePViaNv, (void*)jointGetFrameQViaNv, (void*)jointSetFramePViaNv,
    (void*)jointSetFrameQViaNv, (void*)jointSetFrameViaNv, (void*)jointGetBreakForceViaNv, (void*)jointSetBreakForceViaNv, (void*)jointBreakViaNv,
    (void*)jointGetStateViaNv, (void*)constraintGetBodyFromNvJoint, (void*)jointGetTypeViaNv, (void*)jointSetPublicFlagsViaNv, (void*)jointGetPublicFlagsViaNv,
    (void*)jointSetProjectionModeViaNv, (void*)jointGetProjectionModeViaNv, (void*)jointGetNextInSceneViaNv, (void*)jointSetLimitPointViaNv, (void*)jointGetLimitPointViaNv,
    (void*)jointAddLimitPlaneViaNv, (void*)jointPurgeLimitPlanesViaNv, (void*)jointResetLimitPlaneIteratorViaNv, (void*)jointHasMoreLimitPlanesViaNv, (void*)jointGetNextLimitPlaneViaNv,
    (void*)jointSetMaxDistanceViaNv, (void*)jointSetMinDistanceViaNv, (void*)jointSetDistanceFlagsViaNv, (void*)jointGetMaxDistanceViaNv, (void*)jointGetMinDistanceViaNv,
    (void*)jointGetDistanceFlagsViaNv, (void*)pulleyJointSetPulleyViaNv, (void*)pulleyJointSetTargetDistanceViaNv, (void*)pulleyJointSetStiffnessViaNv, (void*)pulleyJointSetRatioViaNv,
    (void*)pulleyJointGetPulleyViaNv, (void*)pulleyJointGetTargetDistanceViaNv, (void*)pulleyJointGetStiffnessViaNv, (void*)pulleyJointGetRatioViaNv, (void*)jointSetLimitsViaNv,
    (void*)jointGetLimitsViaNv, (void*)pulleyJointSetMotorViaNv, (void*)pulleyJointGetMotorViaNv, (void*)jointSetSpringViaNv, (void*)jointGetSpringViaNv,
    (void*)jointSetProjectionViaNv, (void*)jointGetProjectionViaNv, (void*)jointGetAngleExternalViaNv, (void*)jointSetSphereTwistLimitViaNv, (void*)jointGetSphereTwistLimitViaNv,
    (void*)jointSetSwingLimitViaNv, (void*)jointGetSwingLimitViaNv, (void*)pulleyJointSetFlagsViaNv, (void*)pulleyJointGetFlagsViaNv, (void*)jointSetTwistSpringViaNv,
    (void*)jointSetSwingSpringViaNv, (void*)jointSetJointSpringViaNv, (void*)jointGetTwistSpringViaNv, (void*)jointGetSwingSpringViaNv, (void*)jointGetJointSpringViaNv,
    (void*)jointSetSwingAxisViaNv, (void*)jointGetSwingAxisViaNv, (void*)jointSetProjectionDistanceViaNv, (void*)jointGetProjectionDistanceViaNv, (void*)jointGetLinMotionViaNv,
    (void*)jointGetAngMotionViaNv, (void*)jointGetLinearLimitViaNv, (void*)jointGetSwing1LimitViaNv, (void*)jointGetSwing2LimitViaNv, (void*)jointGetTwistLimitViaNv,
    (void*)jointGetLinDriveViaNv, (void*)jointGetSwingDriveViaNv, (void*)jointGetTwistDriveViaNv, (void*)jointGetSlerpDriveViaNv, (void*)jointGetDrivePQViaNv,
    (void*)jointGetDriveVelViaNv, (void*)jointGetProjectionParamsViaNv, (void*)jointSetDrivePViaNv, (void*)jointSetDriveQViaNv, (void*)jointSetDriveLinearVelocityViaNv,
    (void*)jointSetDriveAngularVelocityViaNv, (void*)jointGetGearRatioViaNv, (void*)getBody__10ConstraintFUi, (void*)visualize__11PulleyJointFRQ212NxFoundation15DebugRenderable,
    (void*)getFrameP__5JointFUi, (void*)getFrameQ__5JointFUi, (void*)setFrameP__5JointFUiRC6NxVec3,
    (void*)setFrameQ__5JointFUiRC6NxQuat, (void*)setFrame__5JointFUiRC6NxVec3RC6NxQuat,
    (void*)loadFromDesc__5JointFRC11NvJointDesc, (void*)jointSetMaxDistance, (void*)jointSetMinDistance, (void*)jointSetDistanceFlags,
    (void*)jointGetMaxDistance, (void*)jointGetMinDistance, (void*)jointGetDistanceFlags, (void*)getBreakForce__5JointCFRfRf,
    (void*)setBreakForce__5JointFff, (void*)setPulley__11PulleyJointFUiRC6NxVec3, (void*)setTargetDistance__11PulleyJointFf,
    (void*)setStiffness__11PulleyJointFf, (void*)setRatio__11PulleyJointFf, (void*)getPulley__11PulleyJointCFUi,
    (void*)getTargetDistance__11PulleyJointCFv, (void*)getStiffness__11PulleyJointCFv,
    (void*)getRatio__11PulleyJointCFv, (void*)jointSetLimits, (void*)jointGetLimits, (void*)setMotor__11PulleyJointFRC11NxMotorDesc, (void*)getMotor__11PulleyJointCFR11NxMotorDesc,
    (void*)jointSetSpring, (void*)jointGetSpring, (void*)jointSetProjection, (void*)jointGetProjection, (void*)jointGetAngleExternal,
    (void*)jointSetSphereTwistLimit, (void*)jointGetSphereTwistLimit, (void*)jointSetSwingLimit, (void*)jointGetSwingLimit, (void*)jointSetTwistSpring,
    (void*)jointSetSwingSpring, (void*)jointSetJointSpring, (void*)jointGetTwistSpring, (void*)jointGetSwingSpring, (void*)jointGetJointSpring,
    (void*)jointSetSwingAxis, (void*)jointGetSwingAxis, (void*)jointSetProjectionDistance, (void*)jointGetProjectionDistance, (void*)jointSetLinMotion,
    (void*)jointGetLinMotion, (void*)jointSetAngMotion, (void*)jointGetAngMotion, (void*)jointSetLinearLimit, (void*)jointSetSwing1Limit,
    (void*)jointSetSwing2Limit, (void*)jointSetTwistLimit, (void*)jointGetLinearLimit, (void*)jointGetSwing1Limit, (void*)jointGetSwing2Limit,
    (void*)jointGetTwistLimit, (void*)jointSetLinDrive, (void*)jointGetLinDrive, (void*)jointSetSwingDrive, (void*)jointGetSwingDrive,
    (void*)jointSetTwistDrive, (void*)jointGetTwistDrive, (void*)jointSetSlerpDrive, (void*)jointGetSlerpDrive, (void*)setFlags__11PulleyJointFUi,
    (void*)getFlags__11PulleyJointCFv, (void*)jointSetDrivePQ, (void*)jointGetDrivePQ, (void*)jointSetDriveVel, (void*)jointGetDriveVel,
    (void*)jointSetProjectionParams, (void*)jointGetProjectionParams, (void*)jointSetDriveP, (void*)jointSetDriveQ, (void*)jointSetDriveLinearVelocity,
    (void*)jointSetDriveAngularVelocity, (void*)jointSetGearRatio, (void*)jointGetGearRatio, (void*)getState__5JointFv,
    (void*)setLimitPoint__5JointFR6NxVec3i, (void*)getLimitPoint__5JointFR6NxVec3,
    (void*)addLimitPlane__5JointFRC6NxVec3R6NxVec3, (void*)purgeLimitPlanes__5JointFv,
    (void*)resetLimitPlaneIterator__5JointFv, (void*)hasMoreLimitPlanes__5JointFv,
    (void*)getNextLimitPlane__5JointFR6NxVec3Rf, (void*)getType__5JointFv, (void*)getNextInScene__5JointFv,
    (void*)notifyMaxForceExceeded__5JointFPvf, (void*)__dt__11PulleyJointFv, (void*)pulleyJointAddRows, (void*)processLimitsToAxisConstraints__5JointFPvf,
    (void*)projectPose__5JointFPv, (void*)jointComShiftUpdate, (void*)applyImpulse__5JointFR6NxVec3ff, (void*)breakJoint__5JointFv,
    (void*)setPublicFlags__5JointFUi, (void*)getPublicFlags__5JointCFv, (void*)getScene__5JointFv,
    (void*)setNpJoint__5JointFP7NpJoint, (void*)jointGetNpJoint, (void*)setProjectionMode__5JointF21NxJointProjectionMode,
    (void*)getProjectionMode__5JointFv, (void*)pulleyJointRelease, (void*)__opR5Joint__11PulleyJointFv, (void*)getJoint__11PulleyJointFv,
    (void*)isPulleyJoint__11PulleyJointFv, (void*)loadFromDesc__11PulleyJointFRC11NvJointDescRC17NvJointPulleyDesc, (void*)pulleyApplyImpulse, (void*)zeroBias__11PulleyJointFv, 0,
};
