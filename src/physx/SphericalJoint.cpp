// SphericalJoint.cpp: the spherical joint: its swing and twist limits, springs and projection.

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

// A solver body as the rows see it: the record reads its inverse inertia.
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
  NxVec3 mAngular0Response;               // body 0's inverse inertia times the angular part
  f32 mAccumulatedForce;
  NxVec3 mAngular1Response;               // body 1's inverse inertia times the angular part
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
    inline u32 addRow();
    inline u32 addRowChained();  // createAxisConstraint is its out of line form
    sAxisConstraintRow* getRow(u32 index);

  sJointSolverBody* mpDefaultBody;   // a new row's two bodies
  AxisConstraintRowAllocator* allocator;
  sAxisConstraintRow* rows;
  u32 capacity;
  u32 count;
};

extern "C" sAxisConstraintRow* jointAddRow(Joint* joint, sAxisConstraintRowPool* rows);
extern "C" void sceneQueueEvent(Scene* scene, sJointBreakRecord* record);                // Scene.cpp: links it into the queued events

#define JOINT_STATE(flags) (((flags) >> 3) & 3)
#define JOINT_SET_STATE(flags, state) ((flags) = ((flags) & ~0x18) | ((state) << 3))
#define JOINT_BROKEN 2

inline void Joint::operator delete(void* block)
{
    gPxAllocator->free(block);
}

// r = m v (r may be v)

// r = transpose(m) v (r may be v)
static inline void rotateTranspose(NxVec3& r, const NxMat33& m, const NxVec3& v)
{
    f32 z, y, x;
    x = m.m[0][0] * v.x + m.m[1][0] * v.y + m.m[2][0] * v.z;
    y = m.m[0][1] * v.x + m.m[1][1] * v.y + m.m[2][1] * v.z;
    z = m.m[0][2] * v.x + m.m[1][2] * v.y + m.m[2][2] * v.z;
    r.x = x;
    r.y = y;
    r.z = z;
}

static inline void sub(NxVec3& r, const NxVec3& a, const NxVec3& b)
{
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
}

static inline void add(NxVec3& r, const NxVec3& a, const NxVec3& b)
{
    assign(r, a.x + b.x, a.y + b.y, a.z + b.z);
}

// r = v * s (the SDK's NxVec3 operator*, inline)
static inline void scaled(NxVec3& r, const NxVec3& v, f32 s)
{
    assign(r, v.x * s, v.y * s, v.z * s);
}

// a - b
static inline NxVec3 differenceOfZyxDeclXyz(const NxVec3& a, const NxVec3& b)
{
    f32 x, y, z;
    z = a.z - b.z;
    y = a.y - b.y;
    x = a.x - b.x;
    return NxVec3(x, y, z);
}

static inline NxVec3 productOf(const NxVec3& v, f32 f)
{
    f32 x = v.x * f;
    f32 y = v.y * f;
    f32 z = v.z * f;
    return NxVec3(x, y, z);
}

// a + b
static inline NxVec3 sumOfZyxDeclXyz(const NxVec3& a, const NxVec3& b)
{
    f32 x, y, z;
    z = a.z + b.z;
    y = a.y + b.y;
    x = a.x + b.x;
    return NxVec3(x, y, z);
}

extern "C" void jointUpdateFrame(Joint* joint, u32 i);

// Recomputes the frames of the bodies that moved since the last time (by the body's pose stamp), then tells the
// derived joint (comShiftUpdate).
static inline void updateFrames(Joint* joint)
{
    int updated = 0;
    for (u32 i = 0; i < 2; i++) {
        if (joint->mBody[i] && joint->mPoseStamp[i] != joint->mBody[i]->mPoseVersion) {
            jointUpdateFrame(joint, i);
            updated++;
        }
    }
    if (updated) {
        joint->comShiftUpdate();
    }
}

// The SDK's getState() == NX_JS_BROKEN as an inline test (its flags read inside the inline, not shared with the next
// update of mFlags)
static inline bool jointIsBroken(const Joint* joint)
{
    return JOINT_STATE(joint->mFlags) == JOINT_BROKEN;
}

inline u32 sAxisConstraintRowPool::addRow()
{
    if (count >= capacity) {
        capacity = capacity ? capacity * 2 : 4;
        sAxisConstraintRow* grown = allocator->allocate(capacity);
        if (count) {
            memcpy(grown, rows, count * sizeof(sAxisConstraintRow));
        }
        if (rows) {
            allocator->release(rows);
        }
        rows = grown;
    }
    sAxisConstraintRow* row = &rows[count];
    row->mBody1 = row->mBody0 = mpDefaultBody;
    NxVec3 product0 = nxMatTimes(row->mBody0->mInvInertia, row->mAngular0);
    row->mAngular0Response = product0;
    NxVec3 product1;
    row->mBody1->mInvInertia.multiply(row->mAngular1, product1);
    row->mAngular1Response = product1;
    count++;
    return count - 1;
}

// addRow with the products as nxMatTimes results
inline u32 sAxisConstraintRowPool::addRowChained()
{
    if (count >= capacity) {
        capacity = capacity ? capacity * 2 : 4;
        sAxisConstraintRow* grown = allocator->allocate(capacity);
        if (count) {
            memcpy(grown, rows, count * sizeof(sAxisConstraintRow));
        }
        if (rows) {
            allocator->release(rows);
        }
        rows = grown;
    }
    sAxisConstraintRow* row = &rows[count];
    row->mBody1 = row->mBody0 = mpDefaultBody;
    row->mAngular0Response = nxMatTimes(row->mBody0->mInvInertia, row->mAngular0);
    row->mAngular1Response = nxMatTimes(row->mBody1->mInvInertia, row->mAngular1);
    count++;
    return count - 1;
}

inline void* AxisConstraint::operator new[](unsigned long size)
{
    return gPxAllocator->malloc(size, 4);
}

inline void AxisConstraint::operator delete[](void* block)
{
    gPxAllocator->free(block);
}
#include "physx/SphericalJoint.h"
extern "C" double cos(double);

// The swing axis, and the same in body 0's frame
static inline void sphericalSetSwingAxis(SphericalJoint* self, const NxVec3& axis)
{
    NxMat33 frame;
    *(NxVec3*)&self->mSwingAxisX = axis;
    frame.m[0][0] = self->mFrameAxis0[0].x;
    frame.m[1][0] = self->mFrameAxis0[0].y;
    frame.m[2][0] = self->mFrameAxis0[0].z;
    frame.m[0][1] = self->mFrameAxis1[0].x;
    frame.m[1][1] = self->mFrameAxis1[0].y;
    frame.m[2][1] = self->mFrameAxis1[0].z;
    frame.m[0][2] = self->mFrameAxis2[0].x;
    frame.m[1][2] = self->mFrameAxis2[0].y;
    frame.m[2][2] = self->mFrameAxis2[0].z;
    f32 z, y, x;
    x = frame.m[0][0] * axis.x + frame.m[0][1] * axis.y + frame.m[0][2] * axis.z;
    y = frame.m[1][0] * axis.x + frame.m[1][1] * axis.y + frame.m[1][2] * axis.z;
    z = frame.m[2][0] * axis.x + frame.m[2][1] * axis.y + frame.m[2][2] * axis.z;
    self->mSwingAxisLocalX = x;
    self->mSwingAxisLocalY = y;
    self->mSwingAxisLocalZ = z;
}

// The spherical joint's description after NvJointDesc's (its twist limit pair copied whole)
struct JointLimitPairDesc {
  NvJointLimitDesc low;
  NvJointLimitDesc high;
};

struct SphericalJointDesc {
  NvJointLimitDesc swingLimit;
  JointLimitPairDesc twistLimit;
  NvSpringDesc twistSpring;
  NvSpringDesc swingSpring;
  NvSpringDesc jointSpring;
  NxVec3 swingAxis;
  u32 projectionMode;
  f32 projectionDistance;
  u32 flags;
};
extern "C" void initCallbackRow__14AxisConstraintFP8SolvableP10SolverBodyP10SolverBody(sAxisConstraintRow* row, Joint* joint, sJointSolverBody* body0, sJointSolverBody* body1); // Articulation.cpp
extern "C" void* __dt__5JointFv(Joint* self, int flag); // Joint's destructor

extern "C" double cos(double);

#include "game/msl_math_calls.h"
extern "C" NxMat33 multiply(const NxMat33& first, const NxMat33& second); // Actor.cpp: the product
extern "C" void getLocalPointsDistance__10ConstraintCFRC6NxVec3RC6NxVec3R6NxVec3(Joint* self, const NxVec3* anchor0, const NxVec3* anchor1, NxVec3* out);

// a x b
extern "C" inline NxVec3 PxCrossByValueRevoluteJoint(const NxVec3& a, const NxVec3& b)
{
    NxVec3 result;
    result.x = a.y * b.z - a.z * b.y;
    result.y = a.z * b.x - a.x * b.z;
    result.z = a.x * b.y - a.y * b.x;
    return result;
}

// A solver body's velocity at an arm: its linear velocity plus the spin there
static inline void pointVelocity(NxVec3& r, const SolverBodyData* body, const NxVec3& spin)
{
    add(r, body->mLinearVelocity, spin);
}

// An impulse on a solver body: its velocities change by its inverse mass and inertia times its parts
static inline void revoluteImpulse(SolverBodyData* body, const sPxImpulse& impulse)
{
    addTo(body->mLinearVelocity, productOf(impulse.linear, body->mInvMass));
    addTo(body->mAngularVelocity, nxMatTimes(body->mInvInertia, impulse.angular));
}
extern "C" inline void bodyComputeImpulseResponse(Body* body, const NxVec3* axis, const NxVec3* arm, SpatialVec* response);
extern "C" inline bool getInverse__7NxMat33CFR7NxMat33(const NxMat33* self, NxMat33* dest);

// A body's column of the point constraint's mass matrix: the response to a unit impulse along an axis at its arm.
// Written as statements in the caller, not an inline function.
#define REVOLUTE_COLUMN(k, i, joint, b, arm, response, x, y, z)                                                 \
    bodyComputeImpulseResponse((joint)->mBody[b], &NxVec3(x, y, z), &(arm), &(response));                \
    (response).mBottom += PxCrossByValueRevoluteJoint((response).mTop, arm);                                                  \
    (k)->setColumn(i, (response).mBottom)

// NxMat33::getInverse (the SDK's inline): the adjugate over the determinant, the identity and
// false when it is singular
extern "C" inline bool getInverse__7NxMat33CFR7NxMat33(const NxMat33* self, NxMat33* dest)
{
    f32 b00, b01, b02, b10, b11, b12, b20, b21, b22;
    b00 = self->m[1][1] * self->m[2][2] - self->m[1][2] * self->m[2][1];
    b01 = self->m[0][2] * self->m[2][1] - self->m[0][1] * self->m[2][2];
    b02 = self->m[0][1] * self->m[1][2] - self->m[0][2] * self->m[1][1];
    b10 = self->m[1][2] * self->m[2][0] - self->m[1][0] * self->m[2][2];
    b11 = self->m[0][0] * self->m[2][2] - self->m[0][2] * self->m[2][0];
    b12 = self->m[0][2] * self->m[1][0] - self->m[0][0] * self->m[1][2];
    b20 = self->m[1][0] * self->m[2][1] - self->m[1][1] * self->m[2][0];
    b21 = self->m[0][1] * self->m[2][0] - self->m[0][0] * self->m[2][1];
    b22 = self->m[0][0] * self->m[1][1] - self->m[0][1] * self->m[1][0];
    f32 d = b00 * self->m[0][0] + b01 * self->m[1][0] + b02 * self->m[2][0];
    if (d == 0.0f) {
        dest->m[0][0] = 1.0f;
        dest->m[0][1] = 0.0f;
        dest->m[0][2] = 0.0f;
        dest->m[1][0] = 0.0f;
        dest->m[1][1] = 1.0f;
        dest->m[1][2] = 0.0f;
        dest->m[2][0] = 0.0f;
        dest->m[2][1] = 0.0f;
        dest->m[2][2] = 1.0f;
        return false;
    }
    d = 1.0f / d;
    dest->m[0][0] = b00 * d;
    dest->m[0][1] = b01 * d;
    dest->m[0][2] = b02 * d;
    dest->m[1][0] = b10 * d;
    dest->m[1][1] = b11 * d;
    dest->m[1][2] = b12 * d;
    dest->m[2][0] = b20 * d;
    dest->m[2][1] = b21 * d;
    dest->m[2][2] = b22 * d;
    return true;
}

// a row's response on a body: the arm cross the axis through the body's world inverse inertia, the axis times
// its inverse mass
extern "C" inline void bodyComputeImpulseResponse(Body* body, const NxVec3* axis, const NxVec3* arm, SpatialVec* response)
{
    NxVec3 angular;
    NxVec3 torque;
    f32 invMass;
    // The cross product with its components declared first
    f32 x, y, z;
    x = arm->y * axis->z - arm->z * axis->y;
    y = arm->z * axis->x - arm->x * axis->z;
    z = arm->x * axis->y - arm->y * axis->x;
    torque.x = x;
    torque.y = y;
    torque.z = z;
    body->mWorldInvInertia.multiply(torque, angular);
    response->mTop = angular;
    NxVec3 linear;
    invMass = body->mInverseMass;
    scaled(linear, *axis, invMass);
    response->mBottom = linear;
}

extern "C" f32* __vc__6NxVec3Fi(NxVec3* v, int i);                // &v[i]
extern "C" inline NxVec3 __mi__6NxVec3CFv(const NxVec3* v)
{
    return NxVec3(-v->x, -v->y, -v->z);
}
extern "C" void jointProjMoveTo__4BodyFRC6NxVec3(Body* self, const NxVec3* position); // moves the body to a position
extern "C" f32* __cl__7NxMat33Fii(NxMat33* m, u32 row, u32 col); // NxMat33::operator()

// A limit row's bounce through the row's motor force: the restitution times the approach speed. Written as
// statements in the caller, not an inline function.
#define SPHERICAL_BOUNCE(row, restitution)                                                                             \
    if (0.0f != (restitution)) {                                                                                     \
        f32 v = reinterpret_cast<AxisConstraint*>(row)->computeRelativeVelocity();                                   \
        if (v < gPhysicsParameterValues[4]) {                                                                                   \
            setTargetVelocity__14AxisConstraintFf((NxJointLimitSoftDesc*)(row), (restitution) * -v);                                                 \
        }                                                                                                            \
    }

// The twist limit pair (two limit records of three floats, the low then the high)
struct NvJointTwistLimitPairDesc {
  NvJointLimitDesc low;
  NvJointLimitDesc high;
};

// the Np spherical joint's thunks (this - 4)
static inline SphericalJoint* sphericalOf(u8* base)
{
    return (SphericalJoint*)(base - 4);
}
extern "C" f32 PxFastSqrt(f32 x);                                                            // IceContainer: the square root
extern "C" void addLimitPlane__5JointFRC6NxVec3R6NxVec3();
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
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC19NvJointDistanceDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC17NvJointPulleyDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC13NvJointD6Desc();
extern "C" void breakJoint__5JointFv();
extern "C" void notifyMaxForceExceeded__5JointFPvf();
extern "C" void applyImpulse__5JointFR6NxVec3ff();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC20NvJointPrismaticDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointCylindricalDesc();

extern "C" void getBreakForce__5JointCFRfRf(Joint* self, f32& maxForce, f32& maxTorque);

// the spherical joint core's constructor: Joint's (type 8), the limits' defaults, the springs zeroed, then
// loadFromDesc's members
SphericalJoint::SphericalJoint(const NvJointDesc& desc, const SphericalJointDesc& d)
    : Joint(8, desc)
{
    SphericalJoint* self = this;
    self->mSwingLimitValue = 0.0f;
    self->mTwistLowValue = 0.0f;
    self->mSwingLimitHardness = 1.0f;
    self->mTwistLowRestitution = 0.0f;
    self->mTwistLowHardness = 1.0f;
    self->mTwistHighValue = 0.0f;
    self->mTwistHighRestitution = 0.0f;
    self->mTwistHighHardness = 1.0f;
    self->mSwingLimitRestitution = 0.0f;
    self->mTwistSpring = 0.0f;
    self->mTwistSpringDamper = 0.0f;
    self->mTwistSpringTarget = 0.0f;
    self->mSwingSpring = 0.0f;
    self->mSwingSpringDamper = 0.0f;
    self->mSwingSpringTarget = 0.0f;
    self->mJointSpring = 0.0f;
    self->mJointSpringDamper = 0.0f;
    self->mJointSpringTarget = 0.0f;
    *(JointLimitPairDesc*)&self->mTwistLowValue = d.twistLimit;
    self->mSwingLimitValue = d.swingLimit.value;
    self->mSwingLimitRestitution = d.swingLimit.restitution;
    self->mSwingLimitHardness = d.swingLimit.hardness;
    f32 c = cos(self->mSwingLimitValue);
    self->mSwingLimitCos = c;
    self->mSwingSpring = d.swingSpring.spring;
    self->mSwingSpringDamper = d.swingSpring.damper;
    self->mSwingSpringTarget = d.swingSpring.targetValue;
    self->mTwistSpring = d.twistSpring.spring;
    self->mTwistSpringDamper = d.twistSpring.damper;
    self->mTwistSpringTarget = d.twistSpring.targetValue;
    self->mJointSpring = d.jointSpring.spring;
    self->mJointSpringDamper = d.jointSpring.damper;
    self->mJointSpringTarget = d.jointSpring.targetValue;
    sphericalSetSwingAxis(self, d.swingAxis);
    self->mSphericalFlags = d.flags;
    self->mProjectionMode = d.projectionMode;
    self->mProjectionDistance = d.projectionDistance;
}

// the limit and its cosine
extern "C" void setSwingLimit__14SphericalJointFRC16NxJointLimitDesc(SphericalJoint* self, const NvJointLimitDesc& limit)
{
    self->mSwingLimitValue = limit.value;
    self->mSwingLimitRestitution = limit.restitution;
    self->mSwingLimitHardness = limit.hardness;
    self->mSwingLimitCos = cos(self->mSwingLimitValue);
}

extern "C" void setSwingAxis__14SphericalJointFRC6NxVec3(SphericalJoint* self, const NxVec3& axis)
{
    sphericalSetSwingAxis(self, axis);
}

// the description: Joint's, then the twist limits, the swing limit (its cosine), the three
// springs, the swing axis, the projection and the flags
extern "C" void loadFromDesc__14SphericalJointFRC11NvJointDescRC21NvJointSphereicalDesc(SphericalJoint* self, const NvJointDesc& desc, const void* kind)
{
    const SphericalJointDesc& d = *(const SphericalJointDesc*)kind;
    self->Joint::loadFromDesc(desc);
    *(JointLimitPairDesc*)&self->mTwistLowValue = d.twistLimit;
    self->mSwingLimitValue = d.swingLimit.value;
    self->mSwingLimitRestitution = d.swingLimit.restitution;
    self->mSwingLimitHardness = d.swingLimit.hardness;
    f32 c = cos(self->mSwingLimitValue);
    self->mSwingLimitCos = c;
    self->mSwingSpring = d.swingSpring.spring;
    self->mSwingSpringDamper = d.swingSpring.damper;
    self->mSwingSpringTarget = d.swingSpring.targetValue;
    self->mTwistSpring = d.twistSpring.spring;
    self->mTwistSpringDamper = d.twistSpring.damper;
    self->mTwistSpringTarget = d.twistSpring.targetValue;
    self->mJointSpring = d.jointSpring.spring;
    self->mJointSpringDamper = d.jointSpring.damper;
    self->mJointSpringTarget = d.jointSpring.targetValue;
    sphericalSetSwingAxis(self, d.swingAxis);
    self->mSphericalFlags = d.flags;
    self->mProjectionMode = d.projectionMode;
    self->mProjectionDistance = d.projectionDistance;
}

// ---- the spherical joint core's small members and its Np thunks, NxVec3::arrayMultiply ----

// the spherical joint core's deleting destructor (Joint's, then the SDK allocator's free under the flag)
extern "C" SphericalJoint* __dt__14SphericalJointFv(SphericalJoint* self, int flag)
{
    if (self) {
        __dt__5JointFv(self, 0);
        if (flag > 0) {
            gPxAllocator->free(self);
        }
    }
    return self;
}

// released through the virtual destructor
extern "C" void sphericalJointRelease(Joint* self)
{
    delete self;
}

// the spherical joint's twist: the frames updated, the bisector of the bodies' twist axes (frame axis 2,
// unit) out in axis, the twist rows' scale out (1, or 1 + the axes' cosine past 90 degrees), and the angle of body 1's
// frame axis 0 in the frame (bisector x body 0's axis 0, that x the bisector, the bisector), negated
extern "C" f32 getTwist__14SphericalJointFR6NxVec3Rf(SphericalJoint* self, NxVec3* axis, f32* scale)
{
    updateFrames(self);
    NxVec3 twist1;
    NxVec3 twist0;
    NxVec3 normal1;
    NxVec3 normal0;
    if (!self->mBody[0]) {
        f32 nz, ny, nx, tz, ty, tx;
        tx = self->mFrameAxis2[0].x;
        ty = self->mFrameAxis2[0].y;
        tz = self->mFrameAxis2[0].z;
        nx = self->mFrameAxis0[0].x;
        ny = self->mFrameAxis0[0].y;
        nz = self->mFrameAxis0[0].z;
        twist0.x = tx;
        twist0.y = ty;
        twist0.z = tz;
        normal0.x = nx;
        normal0.y = ny;
        normal0.z = nz;
    } else {
        const NxMat33& m = self->mBody[0]->mPose.rotation;
        const NxVec3& t = self->mFrameAxis2[0];
        const NxVec3& n = self->mFrameAxis0[0];
        f32 tx = m.m[0][0] * t.x + m.m[0][1] * t.y + m.m[0][2] * t.z;
        f32 ty = m.m[1][0] * t.x + m.m[1][1] * t.y + m.m[1][2] * t.z;
        f32 tz = m.m[2][0] * t.x + m.m[2][1] * t.y + m.m[2][2] * t.z;
        f32 nx = m.m[0][0] * n.x + m.m[0][1] * n.y + m.m[0][2] * n.z;
        f32 ny = m.m[1][0] * n.x + m.m[1][1] * n.y + m.m[1][2] * n.z;
        f32 nz = m.m[2][0] * n.x + m.m[2][1] * n.y + m.m[2][2] * n.z;
        twist0.x = tx;
        twist0.y = ty;
        twist0.z = tz;
        normal0.x = nx;
        normal0.y = ny;
        normal0.z = nz;
    }
    if (!self->mBody[1]) {
        f32 nz, ny, nx, tz, ty, tx;
        tx = self->mFrameAxis2[1].x;
        ty = self->mFrameAxis2[1].y;
        tz = self->mFrameAxis2[1].z;
        nx = self->mFrameAxis0[1].x;
        ny = self->mFrameAxis0[1].y;
        nz = self->mFrameAxis0[1].z;
        twist1.x = tx;
        twist1.y = ty;
        twist1.z = tz;
        normal1.x = nx;
        normal1.y = ny;
        normal1.z = nz;
    } else {
        const NxMat33& m = self->mBody[1]->mPose.rotation;
        const NxVec3& t = self->mFrameAxis2[1];
        const NxVec3& n = self->mFrameAxis0[1];
        f32 tx = m.m[0][0] * t.x + m.m[0][1] * t.y + m.m[0][2] * t.z;
        f32 ty = m.m[1][0] * t.x + m.m[1][1] * t.y + m.m[1][2] * t.z;
        f32 tz = m.m[2][0] * t.x + m.m[2][1] * t.y + m.m[2][2] * t.z;
        f32 nx = m.m[0][0] * n.x + m.m[0][1] * n.y + m.m[0][2] * n.z;
        f32 ny = m.m[1][0] * n.x + m.m[1][1] * n.y + m.m[1][2] * n.z;
        f32 nz = m.m[2][0] * n.x + m.m[2][1] * n.y + m.m[2][2] * n.z;
        twist1.x = tx;
        twist1.y = ty;
        twist1.z = tz;
        normal1.x = nx;
        normal1.y = ny;
        normal1.z = nz;
    }
    f32 cosine = nxDot(twist0, twist1);
    if (cosine < 0.0f) {
        *scale = 1.0f + cosine;
    } else {
        *scale = 1.0f;
    }
    *axis = sumOfZyxDeclXyz(twist0, twist1);
    f32 inv = 1.0f / PxFastSqrt(nxDot(*axis, *axis));
    axis->x *= inv;
    axis->y *= inv;
    axis->z *= inv;
    NxVec3 frame0;
    nxCrossInto(frame0, *axis, normal0);
    f32 m = PxFastSqrt(nxDot(frame0, frame0));
    if (m) {
        f32 il = 1.0f / m;
        frame0.x *= il;
        frame0.y *= il;
        frame0.z *= il;
    }
    NxVec3 frame1;
    f32 z, y, x;
    x = frame0.y * axis->z - frame0.z * axis->y;
    y = frame0.z * axis->x - frame0.x * axis->z;
    z = frame0.x * axis->y - frame0.y * axis->x;
    frame1.x = x;
    frame1.y = y;
    frame1.z = z;
    NxMat33 frame;
    frame.m[0][0] = frame0.x;
    frame.m[1][0] = frame0.y;
    frame.m[2][0] = frame0.z;
    frame.m[0][1] = frame1.x;
    frame.m[1][1] = frame1.y;
    frame.m[2][1] = frame1.z;
    frame.m[0][2] = axis->x;
    frame.m[1][2] = axis->y;
    frame.m[2][2] = axis->z;
    NxVec3 local;
    rotateTranspose(local, frame, normal1);
    return -(f32)atan2(local.x, local.y);
}

// the spherical anchors' relative velocity: each body's velocity at its arm, body 0's minus
// body 1's
extern "C" void computeRelativeVelocity__14SphericalJointFR6NxVec3(SphericalJoint* self, NxVec3* velocity)
{
    NxVec3 other;
    if (self->mBody[0]) {
        SolverBodyData* body = (SolverBodyData*)self->mBody[0]->mpSolverBody;
        NxVec3 spin;
        const NxVec3& arm = *(NxVec3*)&self->mArm0X;
        f32 x = body->mAngularVelocity.y * arm.z - body->mAngularVelocity.z * arm.y;
        f32 y = body->mAngularVelocity.z * arm.x - body->mAngularVelocity.x * arm.z;
        f32 z = body->mAngularVelocity.x * arm.y - body->mAngularVelocity.y * arm.x;
        spin.x = x;
        spin.y = y;
        spin.z = z;
        NxVec3 point;
        pointVelocity(point, body, spin);
        *velocity = point;
    } else {
        velocity->x = velocity->y = velocity->z = 0.0f;
    }
    if (self->mBody[1]) {
        SolverBodyData* body = (SolverBodyData*)self->mBody[1]->mpSolverBody;
        NxVec3 spin;
        const NxVec3& arm = *(NxVec3*)&self->mArm1X;
        f32 z, y, x;
        x = body->mAngularVelocity.y * arm.z - body->mAngularVelocity.z * arm.y;
        y = body->mAngularVelocity.z * arm.x - body->mAngularVelocity.x * arm.z;
        z = body->mAngularVelocity.x * arm.y - body->mAngularVelocity.y * arm.x;
        spin.x = x;
        spin.y = y;
        spin.z = z;
        NxVec3 point;
        pointVelocity(point, body, spin);
        other = point;
        sub(*velocity, *velocity, other);
    }
}

// the point impulse: the anchors' relative velocity (scaled per axis under flag 0x10), the break test and record,
// the bias, the effective mass, applied at the arms
extern "C" void solve__14SphericalJointFf(SphericalJoint* self)
{
    if (jointIsBroken(self)) {
        return;
    }
    sPxImpulse impulse;
    NxVec3 velocity;
    computeRelativeVelocity__14SphericalJointFR6NxVec3(self, &velocity);
    if (self->mSphericalFlags & 0x10) {
        velocity.x *= self->mSpringScaleX;
        velocity.y *= self->mSpringScaleY;
        velocity.z *= self->mSpringScaleZ;
    }
    if (self->mMaxForce < 3.402823466e+38f) {
        NxVec3& total = *(NxVec3*)&self->mImpulseSumX;
        NxVec3 sum;
        add(sum, total, velocity);
        f32 sumSq = nxDot(sum, sum);
        if (sumSq > self->mMaxForceSq) {
            f32 magnitude = PxFastSqrt(sumSq);
            JOINT_SET_STATE(self->mFlags, JOINT_BROKEN);
            sceneQueueEvent(self->mScene, new (0x1B) sJointBreakRecord(*self, magnitude));
            f32 f = PxFastSqrt(self->mMaxForceSq) / magnitude;
            sum.x *= f;
            sum.y *= f;
            sum.z *= f;
            velocity = differenceOfZyxDeclXyz(sum, total);
            total = sum;
        } else {
            total = sum;
        }
    }
    velocity.x += self->mBiasX;
    velocity.y += self->mBiasY;
    velocity.z += self->mBiasZ;
    velocity = nxVecNeg(velocity);
    ((const NxMat33*)&self->mEffMass00)->multiply(velocity, impulse.linear);
    nxCrossInto(impulse.angular, *(NxVec3*)&self->mArm0X, impulse.linear);
    if (self->mBody[0]) {
        revoluteImpulse((SolverBodyData*)self->mBody[0]->mpSolverBody, impulse);
    }
    impulse.linear = nxVecNeg(impulse.linear);
    nxCrossInto(impulse.angular, *(NxVec3*)&self->mArm1X, impulse.linear);
    if (self->mBody[1]) {
        revoluteImpulse((SolverBodyData*)self->mBody[1]->mpSolverBody, impulse);
    }
}

void NxVec3::arrayMultiply(const NxVec3& a, const NxVec3& b)
{
    x = a.x * b.x;
    y = a.y * b.y;
    z = a.z * b.z;
}

// the spherical joint's point rows: the arms, the bias and the point constraint's effective mass, one point row,
// softened per axis under flag 0x10 (the joint spring); three linear rows when the mass matrix has no inverse;
// the break impulse squared
extern "C" void processToAxisConstraints__14SphericalJointFR18AxisConstraintPoolf(SphericalJoint* self, sAxisConstraintRowPool* rows, f32 dt)
{
    NxVec3 arm0;
    NxVec3 arm1;
    sJointSolverBody* body0;
    if (self->mBody[0]) {
        bodyLocalToWorldVector(self->mBody[0], *jointGetFrameOrigin(self, 0), &arm0);
        body0 = bodyGetSolverBody(self->mBody[0]);
    } else {
        arm0 = *jointGetFrameOrigin(self, 0);
        body0 = 0;
    }
    sJointSolverBody* body1;
    if (self->mBody[1]) {
        bodyLocalToWorldVector(self->mBody[1], *jointGetFrameOrigin(self, 1), &arm1);
        body1 = bodyGetSolverBody(self->mBody[1]);
    } else {
        arm1 = *jointGetFrameOrigin(self, 1);
        body1 = 0;
    }
    NxVec3 offset;
    constraintGetRotatedPointsDistance(self, &arm0, &arm1, &offset);
    NxMat33 k;
    NxMat33* k1 = (NxMat33*)&self->mEffMass00;
    {
        SpatialVec response;
        *(NxVec3*)&self->mArm0X = arm0;
        *(NxVec3*)&self->mArm1X = arm1;
        *(NxVec3*)&self->mBiasX = offset;
        *(NxVec3*)&self->mBiasX *= gPhysicsParameterValues[0] / dt;
        if (self->mBody[0]) {
            REVOLUTE_COLUMN(&k, 0, self, 0, arm0, response, 1.0f, 0.0f, 0.0f);
            REVOLUTE_COLUMN(&k, 1, self, 0, arm0, response, 0.0f, 1.0f, 0.0f);
            REVOLUTE_COLUMN(&k, 2, self, 0, arm0, response, 0.0f, 0.0f, 1.0f);
        } else {
            k.zero();
        }
        if (self->mBody[1]) {
            REVOLUTE_COLUMN(k1, 0, self, 1, arm1, response, 1.0f, 0.0f, 0.0f);
            REVOLUTE_COLUMN(k1, 1, self, 1, arm1, response, 0.0f, 1.0f, 0.0f);
            REVOLUTE_COLUMN(k1, 2, self, 1, arm1, response, 0.0f, 0.0f, 1.0f);
            k += *k1;
        }
        if (getInverse__7NxMat33CFR7NxMat33(&k, k1)) {
            initCallbackRow__14AxisConstraintFP8SolvableP10SolverBodyP10SolverBody(jointAddRow(self, rows), self, body0, body1);
            if (self->mSphericalFlags & 0x10) {
                f32 a;
                f32 b;
                implicitSpring__14AxisConstraintFfffRfRf(&a, &b, self->mJointSpring, self->mJointSpringDamper, dt);
                NxVec3 scale;
                for (u32 i = 0; i < 3; i++) {
                    *__vc__6NxVec3Fi((NxVec3*)&self->mSpringScaleX, i) = 1.0f / (a * *__cl__7NxMat33Fii(k1, i, i) + 1.0f);
                    *__vc__6NxVec3Fi(&scale, i) = b * *__vc__6NxVec3Fi((NxVec3*)&self->mSpringScaleX, i);
                }
                ((NxVec3*)&self->mBiasX)->arrayMultiply(*(NxVec3*)&self->mBiasX, scale);
            }
            if (self->mMaxForce < 3.402823466e+38f) {
                self->mMaxForceSq = self->mMaxForce * self->mMaxForce;
                if (self->mMaxForceSq == 0.0f) {
                    self->mMaxForceSq = 1.1920929e-7f;
                }
                ((NxVec3*)&self->mImpulseSumX)->zero();
            }
        } else {
            f32 ex = offset.x / dt;
            f32 ey = offset.y / dt;
            f32 ez = offset.z / dt;
            if (self->mSphericalFlags & 0x10) {
                f32 a;
                f32 b;
                implicitSpring__14AxisConstraintFfffRfRf(&a, &b, self->mJointSpring, self->mJointSpringDamper, dt);
                init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3RC6NxVec3RC6NxVec3ffffR8Solvable(jointAddRow(self, rows), 1, body0, body1, &arm0, &arm1, &gNxVec3AxisX, self, ex, self->mMaxForce, a, b);
                init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3RC6NxVec3RC6NxVec3ffffR8Solvable(jointAddRow(self, rows), 1, body0, body1, &arm0, &arm1, &gNxVec3AxisY, self, ey, self->mMaxForce, a, b);
                init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3RC6NxVec3RC6NxVec3ffffR8Solvable(jointAddRow(self, rows), 1, body0, body1, &arm0, &arm1, &gNxVec3AxisZ, self, ez, self->mMaxForce, a, b);
            } else {
                axisConstraintInit(jointAddRow(self, rows), 1, body0, body1, &arm0, &arm1, &gNxVec3AxisX, self, ex, self->mMaxForce);
                axisConstraintInit(jointAddRow(self, rows), 1, body0, body1, &arm0, &arm1, &gNxVec3AxisY, self, ey, self->mMaxForce);
                axisConstraintInit(jointAddRow(self, rows), 1, body0, body1, &arm0, &arm1, &gNxVec3AxisZ, self, ez, self->mMaxForce);
            }
        }
    }
}

// the spherical joint's limit and spring rows: the twist spring (flag 4: the twist
// angle's error against the twist spring target), the swing spring (flag 8: two soft rows about the swing plane's
// normals, the error against the swing spring target), the twist limit (flag 1: low and high compared across the
// wrap; one locked row when they are equal), the swing limit (flag 2: when the swing's cosine is below the limit's),
// then Joint's rows
#pragma dont_inline on
extern "C" void processLimitsToAxisConstraints__14SphericalJointFR18AxisConstraintPoolf(SphericalJoint* self, sAxisConstraintRowPool* rows, f32 dt)
{
    NxVec3 twistAxis;
    NxVec3 swingAxis;
    sJointSolverBody* body0 = self->mBody[0] ? bodyGetSolverBody(self->mBody[0]) : 0;
    sJointSolverBody* body1 = self->mBody[1] ? bodyGetSolverBody(self->mBody[1]) : 0;
    f32 twist;
    f32 scale;
    if ((self->mSphericalFlags & 4) || (self->mSphericalFlags & 1)) {
        NxVec3 axis;
        twist = getTwist__14SphericalJointFR6NxVec3Rf(self, &axis, &scale);
    }
    if ((self->mSphericalFlags & 2) || (self->mSphericalFlags & 8) || (self->mSphericalFlags & 4) || (self->mSphericalFlags & 1)) {
        if (self->mBody[1]) {
            bodyLocalToWorldVector(self->mBody[1], *jointGetFrameAxis(self, 1), &twistAxis);
        } else {
            twistAxis = *jointGetFrameAxis(self, 1);
        }
    }
    f32 cosSwing;
    if ((self->mSphericalFlags & 2) || (self->mSphericalFlags & 8)) {
        if (self->mBody[0]) {
            bodyLocalToWorldVector(self->mBody[0], *(NxVec3*)&self->mSwingAxisLocalX, &swingAxis);
        } else {
            swingAxis = *(NxVec3*)&self->mSwingAxisLocalX;
        }
        cosSwing = swingAxis.dot(twistAxis);
    }
    if (self->mSphericalFlags & 4) {
        f32 bias = (twist - self->mTwistSpringTarget) / dt;
        f32 a;
        f32 b;
        implicitSpring__14AxisConstraintFfffRfRf(&a, &b, self->mTwistSpring, self->mTwistSpringDamper, dt);
        bias *= scale;
        init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3fffR8Solvable(jointAddRow(self, rows), 3, body0, body1, &twistAxis, self, bias, a, b);
    }
    if (self->mSphericalFlags & 8) {
        NxVec3 normal;
        normal.cross(swingAxis, twistAxis);
        if (normal.normalize() > 0.0001f) {
            f32 bias = -(NxMath::acos(cosSwing) - self->mSwingSpringTarget) / dt;
            f32 a;
            f32 b;
            implicitSpring__14AxisConstraintFfffRfRf(&a, &b, self->mSwingSpring, self->mSwingSpringDamper, dt);
            init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3fffR8Solvable(jointAddRow(self, rows), 3, body0, body1, &normal, self, bias, a, b);
            NxVec3 binormal;
            binormal.cross(swingAxis, normal);
            binormal.normalize();
            init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3fffR8Solvable(jointAddRow(self, rows), 3, body0, body1, &binormal, self, 0.0f, a, b);
        }
    }
    if (self->mSphericalFlags & 1) {
        f32 low = self->mTwistLowValue - twist;
        f32 high = twist - self->mTwistHighValue;
        if (low > 0.0f) {
            high = twist + (6.2831855f - self->mTwistHighValue);
            if (high < low) {
                low = 0.0f;
            }
        } else if (high > 0.0f) {
            low = self->mTwistLowValue + (6.2831855f - twist);
            if (!(low < high)) {
                low = 0.0f;
            }
        } else {
            low = 0.0f;
            high = 0.0f;
        }
        if (self->mTwistLowValue == self->mTwistHighValue) {
            if (self->mTwistHighValue != twist) {
                f32 bias = (twist - self->mTwistHighValue) / dt;
                bias *= scale;
                init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3ffR8Solvable(jointAddRow(self, rows), 3, body0, body1, &twistAxis, self, bias, 3.402823466e+38f);
            }
        } else if (low) {
            f32 bias = -low / dt;
            bias *= scale;
            sAxisConstraintRow* row = jointAddRow(self, rows);
            init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3ffR8Solvable(row, 2, body0, body1, &twistAxis, self, bias, 3.402823466e+38f);
            SPHERICAL_BOUNCE(row, self->mTwistLowRestitution)
        } else if (high) {
            f32 bias = -high / dt;
            bias *= scale;
            sAxisConstraintRow* row = jointAddRow(self, rows);
            init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3ffR8Solvable(row, 2, body0, body1, &__mi__6NxVec3CFv(&twistAxis), self, bias, 3.402823466e+38f);
            SPHERICAL_BOUNCE(row, self->mTwistHighRestitution)
        }
    }
    if ((self->mSphericalFlags & 2) && cosSwing < self->mSwingLimitCos) {
        NxVec3 normal;
        normal.cross(swingAxis, twistAxis);
        normal.normalize();
        f32 bias = -(NxMath::acos(cosSwing) - self->mSwingLimitValue) / dt;
        sAxisConstraintRow* row = jointAddRow(self, rows);
        init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3ffR8Solvable(row, 2, body0, body1, &normal, self, bias, 3.402823466e+38f);
        SPHERICAL_BOUNCE(row, self->mSwingLimitRestitution)
    }
    self->Joint::processLimitsToAxisConstraints(rows, dt);
}
#pragma dont_inline reset

// the projection: the anchors' separation beyond the projection distance moves
// the body
extern "C" void projectPose__14SphericalJointFP4Body(SphericalJoint* self, Body* body)
{
    updateFrames(self);
    NxVec3 error;
    getLocalPointsDistance__10ConstraintCFRC6NxVec3RC6NxVec3R6NxVec3(self, &self->mFrameP[0], &self->mFrameP[1], &error);
    f32 errorSq = nxDot(error, error);
    if (errorSq >= self->mProjectionDistance * self->mProjectionDistance) {
        if (body == self->mBody[0]) {
            NxVec3 n = nxVecNeg(error);
            error = n;
        }
        if (errorSq != 0.0f) {
            f32 length = PxFastSqrt(errorSq);
            f32 f = (length - self->mProjectionDistance) / length;
            error.x *= f;
            error.y *= f;
            error.z *= f;
        }
        NxVec3 position = sumOfZyxDeclXyz(error, body->mPose.translation);
        jointProjMoveTo__4BodyFRC6NxVec3(body, &position);
    }
}

extern "C" void visualize__14SphericalJointFRQ212NxFoundation15DebugRenderable(SphericalJoint*) {}

// the twist limits in (a record copy) and out (the hidden result, each float in turn)
extern "C" void setSphereTwistLimit__14SphericalJointFRC20NxJointLimitPairDesc(SphericalJoint* self, const NvJointTwistLimitPairDesc& limits)
{
    *(NvJointTwistLimitPairDesc*)&self->mTwistLowValue = limits;
}

extern "C" void getSphereTwistLimit__14SphericalJointCFv(NvJointTwistLimitPairDesc* limits, SphericalJoint* self)
{
    limits->low.value = self->mTwistLowValue;
    limits->low.restitution = self->mTwistLowRestitution;
    limits->low.hardness = self->mTwistLowHardness;
    limits->high.value = self->mTwistHighValue;
    limits->high.restitution = self->mTwistHighRestitution;
    limits->high.hardness = self->mTwistHighHardness;
}

// the swing limit out (setSwingLimit's three floats)
extern "C" void getSwingLimit__14SphericalJointCFv(NvJointLimitDesc* limit, SphericalJoint* self)
{
    limit->value = self->mSwingLimitValue;
    limit->restitution = self->mSwingLimitRestitution;
    limit->hardness = self->mSwingLimitHardness;
}

// the spherical flags
extern "C" void setFlags__14SphericalJointFUi(SphericalJoint* self, u32 flags)
{
    self->mSphericalFlags = flags;
}

extern "C" u32 getFlags__14SphericalJointCFv(const SphericalJoint* self)
{
    return self->mSphericalFlags;
}

// the three spring and damper records (twist, swing, joint)
extern "C" void setTwistSpring__14SphericalJointFRC12NxSpringDesc(SphericalJoint* self, const NxVec3* v)
{
    f32 z, y, x;
    x = v->x;
    y = v->y;
    z = v->z;
    self->mTwistSpring = x;
    self->mTwistSpringDamper = y;
    self->mTwistSpringTarget = z;
}

extern "C" void setSwingSpring__14SphericalJointFRC12NxSpringDesc(SphericalJoint* self, const NxVec3* v)
{
    f32 z, y, x;
    x = v->x;
    y = v->y;
    z = v->z;
    self->mSwingSpring = x;
    self->mSwingSpringDamper = y;
    self->mSwingSpringTarget = z;
}

extern "C" void setJointSpring__14SphericalJointFRC12NxSpringDesc(SphericalJoint* self, const NxVec3* v)
{
    f32 z, y, x;
    x = v->x;
    y = v->y;
    z = v->z;
    self->mJointSpring = x;
    self->mJointSpringDamper = y;
    self->mJointSpringTarget = z;
}

// the three records and the swing axis out (the hidden result)
extern "C" void getTwistSpring__14SphericalJointCFv(NxVec3* v, SphericalJoint* self)
{
    v->x = self->mTwistSpring;
    v->y = self->mTwistSpringDamper;
    v->z = self->mTwistSpringTarget;
}

extern "C" void getSwingSpring__14SphericalJointCFv(NxVec3* v, SphericalJoint* self)
{
    v->x = self->mSwingSpring;
    v->y = self->mSwingSpringDamper;
    v->z = self->mSwingSpringTarget;
}

extern "C" void getJointSpring__14SphericalJointCFv(NxVec3* v, SphericalJoint* self)
{
    v->x = self->mJointSpring;
    v->y = self->mJointSpringDamper;
    v->z = self->mJointSpringTarget;
}

extern "C" void getSwingAxis__14SphericalJointCFv(NxVec3* v, SphericalJoint* self)
{
    v->x = self->mSwingAxisX;
    v->y = self->mSwingAxisY;
    v->z = self->mSwingAxisZ;
}

// the projection distance
extern "C" void setProjectionDistance__14SphericalJointFf(SphericalJoint* self, f32 distance)
{
    self->mProjectionDistance = distance;
}

extern "C" f32 getProjectionDistance__14SphericalJointCFv(const SphericalJoint* self)
{
    return self->mProjectionDistance;
}

// the bias cleared
extern "C" void zeroBias__14SphericalJointFv(SphericalJoint* self)
{
    self->mBiasX = self->mBiasY = self->mBiasZ = 0.0f;
}

extern "C" f32 sphericalJointGetProjectionDistanceViaNv(u8* base)
{
    return getProjectionDistance__14SphericalJointCFv(sphericalOf(base));
}

extern "C" void sphericalJointSetProjectionDistanceViaNv(u8* base, f32 distance)
{
    setProjectionDistance__14SphericalJointFf(sphericalOf(base), distance);
}

extern "C" void sphericalJointGetSwingAxisViaNv(NxVec3* v, u8* base)
{
    getSwingAxis__14SphericalJointCFv(v, sphericalOf(base));
}

extern "C" void sphericalJointSetSwingAxisViaNv(u8* base, void* a)
{
    setSwingAxis__14SphericalJointFRC6NxVec3(sphericalOf(base), *(const NxVec3*)a);
}

extern "C" void sphericalJointGetJointSpringViaNv(NxVec3* v, u8* base)
{
    getJointSpring__14SphericalJointCFv(v, sphericalOf(base));
}

extern "C" void sphericalJointGetSwingSpringViaNv(NxVec3* v, u8* base)
{
    getSwingSpring__14SphericalJointCFv(v, sphericalOf(base));
}

extern "C" void sphericalJointGetTwistSpringViaNv(NxVec3* v, u8* base)
{
    getTwistSpring__14SphericalJointCFv(v, sphericalOf(base));
}

extern "C" void sphericalJointSetJointSpringViaNv(u8* base, const NxVec3* v)
{
    setJointSpring__14SphericalJointFRC12NxSpringDesc(sphericalOf(base), v);
}

extern "C" void sphericalJointSetSwingSpringViaNv(u8* base, const NxVec3* v)
{
    setSwingSpring__14SphericalJointFRC12NxSpringDesc(sphericalOf(base), v);
}

extern "C" void sphericalJointSetTwistSpringViaNv(u8* base, const NxVec3* v)
{
    setTwistSpring__14SphericalJointFRC12NxSpringDesc(sphericalOf(base), v);
}

extern "C" u32 sphericalJointGetFlagsViaNv(u8* base)
{
    return getFlags__14SphericalJointCFv(sphericalOf(base));
}

extern "C" void sphericalJointSetFlagsViaNv(u8* base, u32 flags)
{
    setFlags__14SphericalJointFUi(sphericalOf(base), flags);
}

extern "C" void sphericalJointGetSwingLimitViaNv(NvJointLimitDesc* limit, u8* base)
{
    getSwingLimit__14SphericalJointCFv(limit, sphericalOf(base));
}

extern "C" void sphericalJointSetSwingLimitViaNv(u8* base, const NvJointLimitDesc& limit)
{
    setSwingLimit__14SphericalJointFRC16NxJointLimitDesc(sphericalOf(base), limit);
}

extern "C" void sphericalJointGetSphereTwistLimitViaNv(NvJointTwistLimitPairDesc* limits, u8* base)
{
    getSphereTwistLimit__14SphericalJointCFv(limits, sphericalOf(base));
}

extern "C" void sphericalJointSetSphereTwistLimitViaNv(u8* base, const NvJointTwistLimitPairDesc& limits)
{
    setSphereTwistLimit__14SphericalJointFRC20NxJointLimitPairDesc(sphericalOf(base), limits);
}

extern "C" void sphericalJointReleaseViaNv(u8* base)
{
    sphericalJointRelease(sphericalOf(base));
}

extern "C" void sphericalJointLoadFromDescViaNv(u8* base, const NvJointDesc& desc, const void* kind)
{
    loadFromDesc__14SphericalJointFRC11NvJointDescRC21NvJointSphereicalDesc(sphericalOf(base), desc, kind);
}

// the spherical joint's tables
extern "C" void* __vt__14SphericalJoint[] = {
    0, 0, 0, 0, (void*)solve__14SphericalJointFf, (void*)zeroBias__14SphericalJointFv, (void*)notifyMaxForceExceeded__5JointFPvf, (void*)applyImpulse__5JointFR6NxVec3ff, 0,
    0, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC20NvJointPrismaticDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointCylindricalDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointPointOnLineDesc,
    (void*)loadFromDesc__7NvJointFRC11NvJointDescRC23NvJointPointOnPlaneDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC16NvJointFixedDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC19NvJointRevoluteDesc,
    (void*)sphericalJointLoadFromDescViaNv, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC19NvJointDistanceDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC17NvJointPulleyDesc,
    (void*)loadFromDesc__7NvJointFRC11NvJointDescRC13NvJointD6Desc, (void*)sphericalJointReleaseViaNv, (void*)jointGetSceneViaNv, (void*)jointSetNpJointViaNv,
    (void*)jointGetNpJointViaNv, (void*)jointGetFramePViaNv, (void*)jointGetFrameQViaNv, (void*)jointSetFramePViaNv, (void*)jointSetFrameQViaNv,
    (void*)jointSetFrameViaNv, (void*)jointGetBreakForceViaNv, (void*)jointSetBreakForceViaNv, (void*)jointBreakViaNv, (void*)jointGetStateViaNv,
    (void*)constraintGetBodyFromNvJoint, (void*)jointGetTypeViaNv, (void*)jointSetPublicFlagsViaNv, (void*)jointGetPublicFlagsViaNv, (void*)jointSetProjectionModeViaNv,
    (void*)jointGetProjectionModeViaNv, (void*)jointGetNextInSceneViaNv, (void*)jointSetLimitPointViaNv, (void*)jointGetLimitPointViaNv, (void*)jointAddLimitPlaneViaNv,
    (void*)jointPurgeLimitPlanesViaNv, (void*)jointResetLimitPlaneIteratorViaNv, (void*)jointHasMoreLimitPlanesViaNv, (void*)jointGetNextLimitPlaneViaNv, (void*)jointSetMaxDistanceViaNv,
    (void*)jointSetMinDistanceViaNv, (void*)jointSetDistanceFlagsViaNv, (void*)jointGetMaxDistanceViaNv, (void*)jointGetMinDistanceViaNv, (void*)jointGetDistanceFlagsViaNv,
    (void*)jointSetPulleyViaNv, (void*)jointSetTargetDistanceViaNv, (void*)jointSetStiffnessViaNv, (void*)jointSetRatioViaNv, (void*)jointGetPulleyViaNv,
    (void*)jointGetTargetDistanceViaNv, (void*)jointGetStiffnessViaNv, (void*)jointGetRatioViaNv, (void*)jointSetLimitsViaNv, (void*)jointGetLimitsViaNv,
    (void*)jointSetMotorViaNv, (void*)jointGetMotorViaNv, (void*)jointSetSpringViaNv, (void*)jointGetSpringViaNv, (void*)jointSetProjectionViaNv,
    (void*)jointGetProjectionViaNv, (void*)jointGetAngleExternalViaNv, (void*)sphericalJointSetSphereTwistLimitViaNv, (void*)sphericalJointGetSphereTwistLimitViaNv, (void*)sphericalJointSetSwingLimitViaNv,
    (void*)sphericalJointGetSwingLimitViaNv, (void*)sphericalJointSetFlagsViaNv, (void*)sphericalJointGetFlagsViaNv, (void*)sphericalJointSetTwistSpringViaNv, (void*)sphericalJointSetSwingSpringViaNv,
    (void*)sphericalJointSetJointSpringViaNv, (void*)sphericalJointGetTwistSpringViaNv, (void*)sphericalJointGetSwingSpringViaNv, (void*)sphericalJointGetJointSpringViaNv, (void*)sphericalJointSetSwingAxisViaNv,
    (void*)sphericalJointGetSwingAxisViaNv, (void*)sphericalJointSetProjectionDistanceViaNv, (void*)sphericalJointGetProjectionDistanceViaNv, (void*)jointGetLinMotionViaNv, (void*)jointGetAngMotionViaNv,
    (void*)jointGetLinearLimitViaNv, (void*)jointGetSwing1LimitViaNv, (void*)jointGetSwing2LimitViaNv, (void*)jointGetTwistLimitViaNv, (void*)jointGetLinDriveViaNv,
    (void*)jointGetSwingDriveViaNv, (void*)jointGetTwistDriveViaNv, (void*)jointGetSlerpDriveViaNv, (void*)jointGetDrivePQViaNv, (void*)jointGetDriveVelViaNv,
    (void*)jointGetProjectionParamsViaNv, (void*)jointSetDrivePViaNv, (void*)jointSetDriveQViaNv, (void*)jointSetDriveLinearVelocityViaNv, (void*)jointSetDriveAngularVelocityViaNv,
    (void*)jointGetGearRatioViaNv, (void*)getBody__10ConstraintFUi, (void*)visualize__14SphericalJointFRQ212NxFoundation15DebugRenderable, (void*)getFrameP__5JointFUi,
    (void*)getFrameQ__5JointFUi, (void*)setFrameP__5JointFUiRC6NxVec3, (void*)setFrameQ__5JointFUiRC6NxQuat,
    (void*)setFrame__5JointFUiRC6NxVec3RC6NxQuat, (void*)loadFromDesc__5JointFRC11NvJointDesc, (void*)jointSetMaxDistance,
    (void*)jointSetMinDistance, (void*)jointSetDistanceFlags, (void*)jointGetMaxDistance, (void*)jointGetMinDistance, (void*)jointGetDistanceFlags,
    (void*)getBreakForce__5JointCFRfRf, (void*)setBreakForce__5JointFff, (void*)jointSetPulley, (void*)jointSetTargetDistance,
    (void*)jointSetStiffness, (void*)jointSetRatio, (void*)jointGetPulley, (void*)jointGetTargetDistance, (void*)jointGetStiffness,
    (void*)jointGetRatio, (void*)jointSetLimits, (void*)jointGetLimits, (void*)jointSetMotor, (void*)jointGetMotor,
    (void*)jointSetSpring, (void*)jointGetSpring, (void*)jointSetProjection, (void*)jointGetProjection, (void*)jointGetAngleExternal,
    (void*)setSphereTwistLimit__14SphericalJointFRC20NxJointLimitPairDesc, (void*)getSphereTwistLimit__14SphericalJointCFv, (void*)setSwingLimit__14SphericalJointFRC16NxJointLimitDesc,
    (void*)getSwingLimit__14SphericalJointCFv, (void*)setTwistSpring__14SphericalJointFRC12NxSpringDesc, (void*)setSwingSpring__14SphericalJointFRC12NxSpringDesc, (void*)setJointSpring__14SphericalJointFRC12NxSpringDesc, (void*)getTwistSpring__14SphericalJointCFv,
    (void*)getSwingSpring__14SphericalJointCFv, (void*)getJointSpring__14SphericalJointCFv, (void*)setSwingAxis__14SphericalJointFRC6NxVec3, (void*)getSwingAxis__14SphericalJointCFv,
    (void*)setProjectionDistance__14SphericalJointFf, (void*)getProjectionDistance__14SphericalJointCFv,
    (void*)jointSetLinMotion, (void*)jointGetLinMotion, (void*)jointSetAngMotion, (void*)jointGetAngMotion, (void*)jointSetLinearLimit,
    (void*)jointSetSwing1Limit, (void*)jointSetSwing2Limit, (void*)jointSetTwistLimit, (void*)jointGetLinearLimit, (void*)jointGetSwing1Limit,
    (void*)jointGetSwing2Limit, (void*)jointGetTwistLimit, (void*)jointSetLinDrive, (void*)jointGetLinDrive, (void*)jointSetSwingDrive,
    (void*)jointGetSwingDrive, (void*)jointSetTwistDrive, (void*)jointGetTwistDrive, (void*)jointSetSlerpDrive, (void*)jointGetSlerpDrive,
    (void*)setFlags__14SphericalJointFUi, (void*)getFlags__14SphericalJointCFv, (void*)jointSetDrivePQ,
    (void*)jointGetDrivePQ, (void*)jointSetDriveVel, (void*)jointGetDriveVel, (void*)jointSetProjectionParams, (void*)jointGetProjectionParams,
    (void*)jointSetDriveP, (void*)jointSetDriveQ, (void*)jointSetDriveLinearVelocity, (void*)jointSetDriveAngularVelocity, (void*)jointSetGearRatio,
    (void*)jointGetGearRatio, (void*)getState__5JointFv, (void*)setLimitPoint__5JointFR6NxVec3i,
    (void*)getLimitPoint__5JointFR6NxVec3, (void*)addLimitPlane__5JointFRC6NxVec3R6NxVec3,
    (void*)purgeLimitPlanes__5JointFv, (void*)resetLimitPlaneIterator__5JointFv, (void*)hasMoreLimitPlanes__5JointFv,
    (void*)getNextLimitPlane__5JointFR6NxVec3Rf, (void*)getType__5JointFv, (void*)getNextInScene__5JointFv,
    (void*)notifyMaxForceExceeded__5JointFPvf, (void*)__dt__14SphericalJointFv, (void*)processToAxisConstraints__14SphericalJointFR18AxisConstraintPoolf, (void*)processLimitsToAxisConstraints__14SphericalJointFR18AxisConstraintPoolf, (void*)projectPose__14SphericalJointFP4Body,
    (void*)jointComShiftUpdate, (void*)applyImpulse__5JointFR6NxVec3ff, (void*)breakJoint__5JointFv, (void*)setPublicFlags__5JointFUi,
    (void*)getPublicFlags__5JointCFv, (void*)getScene__5JointFv, (void*)setNpJoint__5JointFP7NpJoint,
    (void*)jointGetNpJoint, (void*)setProjectionMode__5JointF21NxJointProjectionMode, (void*)getProjectionMode__5JointFv,
    (void*)sphericalJointRelease, (void*)loadFromDesc__14SphericalJointFRC11NvJointDescRC21NvJointSphereicalDesc, (void*)solve__14SphericalJointFf, (void*)zeroBias__14SphericalJointFv,
};
