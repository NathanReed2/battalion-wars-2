// RevoluteJoint.cpp: the revolute joint: its limits, motor, spring and projection.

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

// What a row's body points to: the solver body (its inverse inertia).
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
  NxVec3 mAngular0Response;               // body 0's inverse inertia times mAngular0
  f32 mAccumulatedForce;
  NxVec3 mAngular1Response;               // body 1's inverse inertia times mAngular1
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
    inline u32 addRowChained();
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

// differenceOf with the components computed z, y, x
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

// sumOf with the components computed z, y, x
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
// derived joint.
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

// The SDK's getState() == NX_JS_BROKEN as an inline test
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
extern "C" double cos(double);
extern "C" void initCallbackRow__14AxisConstraintFP8SolvableP10SolverBodyP10SolverBody(sAxisConstraintRow* row, Joint* joint, sJointSolverBody* body0, sJointSolverBody* body1);  // Articulation.cpp

#include "physx/NpJointDesc.h"

extern "C" Joint* __ct__5JointFUlRC11NvJointDesc(void* self, u32 type, const NvJointDesc& desc);

// The revolute joint core: its members as C symbols
#include "physx/RevoluteJoint.h"

extern "C" double sin(double);
extern "C" void* __dt__5JointFv(Joint* self, int flag); // Joint's destructor

// The core's revolute description (NxRevoluteJointDesc's own part)
struct sRevoluteJointCoreDesc {
  NxJointLimitPairDesc limit;
  NxMotorDesc motor;
  NxSpringDesc spring;
  int projectionMode;
  f32 projectionDistance;
  f32 projectionAngle;
  int flags;
};

extern "C" double cos(double);
extern "C" const void* __vt__13RevoluteJoint[]; // the revolute core's three tables

#include "game/msl_math_calls.h"

// a joint's frame axes
extern "C" inline NxVec3* jointGetFrameAxis0(Joint* joint, u32 i)
{
    return &joint->mFrameAxis0[i];
}

extern "C" inline NxVec3* jointGetFrameAxis1(Joint* joint, u32 i)
{
    return &joint->mFrameAxis1[i];
}

// By-value vector forms (the SDK's NxVec3 operators, inline)
extern "C" void PxMat33FromToRotation(NxVec3* src, NxVec3* dst, NxMat33* out);
extern "C" NxMat33 multiply(const NxMat33& first, const NxMat33& second); // Actor.cpp: the product
extern "C" void jointProjMoveTo__4BodyFRC6NxVec3RC6NxQuat(Body* body, const NxVec3* position, const NxQuat* orientation); // the body's pose
extern "C" void getLocalPointsDistance__10ConstraintCFRC6NxVec3RC6NxVec3R6NxVec3(Joint* self, const NxVec3* anchor0, const NxVec3* anchor1, NxVec3* out);

extern "C" NxVec3 PxCrossByValueRevoluteJoint(const NxVec3& a, const NxVec3& b);

// A solver body's velocity at an arm: its linear velocity plus the spin there.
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

extern "C" NxVec3 __er__6NxVec3CFRC6NxVec3(const NxVec3& a, const NxVec3& b); // Articulation.cpp: a x b
extern "C" f32 __or__6NxVec3CFRC6NxVec3(const NxVec3* a, const NxVec3* b);     // Articulation.cpp: the dot product
extern "C" inline void bodyComputeImpulseResponse(Body* body, const NxVec3* axis, const NxVec3* arm, SpatialVec* response);
extern "C" inline bool getInverse__7NxMat33CFR7NxMat33(const NxMat33* self, NxMat33* dest);

// A body's column of the point constraint's mass matrix: the response to a unit impulse along an axis at its arm.
#define REVOLUTE_COLUMN(k, i, joint, b, arm, response, x, y, z)                                                 \
    bodyComputeImpulseResponse((joint)->mBody[b], &NxVec3(x, y, z), &(arm), &(response));                \
    (response).mBottom += PxCrossByValueRevoluteJoint((response).mTop, arm);                                                  \
    (k)->setColumn(i, (response).mBottom)

// NxMat33::getInverse (the SDK's inline, out of line): the adjugate over the determinant, the identity and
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
extern "C" Joint* __ct__13RevoluteJointFRC11NvJointDescRC19NvJointRevoluteDesc(RevoluteJoint* self, const NvJointDesc& desc, const sRevoluteJointCoreDesc* revolute); // the revolute joint

// An angular row (types 2 / 3) along axis, as Joint::processLimitsToAxisConstraints's row without lever arms (inline)
static inline void jointAngularRow(Joint* joint, sAxisConstraintRow* row, sJointSolverBody* solver0,
                                   sJointSolverBody* solver1, const NxVec3& axis, int type, f32 bias, f32 maxForce)
{
    if (solver0) {
        row->mBody0 = solver0;
    }
    if (solver1) {
        row->mBody1 = solver1;
    }
    row->mLinear = axis;
    row->mType = type;
    row->mUnilateral = row->mType == 0 || row->mType == 2;
    row->mAngularOnly = 1;
    row->mDisabled = 0;
    row->mFrictionSaturated = 0;
    row->mBreakExempt = 0;
    row->mContactForceDwordOffset = 0;
    row->mError = bias;
    row->mTargetVelocity = 0.0f;
    row->mAccumulatedImpulse = 0.0f;
    row->mAccumulatedForce = 0.0f;
    row->mMaxForce = maxForce;
    row->mpOwner = joint;
    f32 unitResponse;
    reinterpret_cast<AxisConstraint*>(row)->computeUnitResponse(&unitResponse, &row->mErrorGain);
    row->mInvResponse = row->mErrorGain;
    u32 t = row->mType;
    if (t == 0 || t == 2) {
        row->mErrorGain *= gPhysicsParameterValues[0];
    } else if (t == 1 || t == 3) {
        row->mErrorGain *= 0.7f;
    }
}

// A limit row's bounce: the restitution times the approach speed, when it exceeds the bounce threshold
static inline void limitBounce(sAxisConstraintRow* row, const NxJointLimitDesc& limit)
{
    if (0.0f != limit.restitution) {
        f32 v = reinterpret_cast<AxisConstraint*>(row)->computeRelativeVelocity();
        if (v < gPhysicsParameterValues[4]) {
            row->mTargetVelocity = limit.restitution * -v;
        }
    }
}

// ---- the revolute joint core's last members and its Np thunks, the sweep and prune pieces, the scene's pair
// flags ----

extern "C" f32 revoluteJointGetAngle(RevoluteJoint* self);  // the angle

// the Np revolute joint's thunks
static inline RevoluteJoint* revoluteOf(u8* base)
{
    return (RevoluteJoint*)(base - 4);
}

extern "C" bool needContacts__5SceneCFRC5ShapeRC5Shape(Scene* scene, Shape* a, Shape* b);
extern "C" int needPairContacts__5SceneFP5ShapeP5ShapeUi(Scene* scene, Shape* shape0, Shape* shape1, int stamp); // a pair test

// The compound shape's children (CompoundShape.h does not compile next to Shape.h here)
struct sCompoundShapeChildren {
  u8 pad_00[0x128];
  NxArray<Shape*> children;
};

extern "C" bool needContacts__5SceneCFRC5ShapeRC5Shape(Scene* scene, Shape* a, Shape* b);
extern "C" int needPairContacts__5SceneFP5ShapeP5ShapeUi(Scene* scene, Shape* shape0, Shape* shape1, int stamp); // a pair test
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
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC21NvJointSphereicalDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC19NvJointDistanceDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC17NvJointPulleyDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC13NvJointD6Desc();
extern "C" void breakJoint__5JointFv();
extern "C" void notifyMaxForceExceeded__5JointFPvf();
extern "C" void applyImpulse__5JointFR6NxVec3ff();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC20NvJointPrismaticDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointCylindricalDesc();

extern "C" void getGlobalAxis__5JointCFR6NxVec3(Joint* joint, NxVec3& axis);
extern "C" void getBreakForce__5JointCFRfRf(Joint* self, f32& maxForce, f32& maxTorque);

// the revolute joint core's constructor: Joint's (type 0x40), the three table pointers, the
// limits', motor's and spring's defaults, then the description's revolute part (the projection angle kept as its
// cosine and sine)
extern "C" Joint* __ct__13RevoluteJointFRC11NvJointDescRC19NvJointRevoluteDesc(RevoluteJoint* self, const NvJointDesc& desc, const sRevoluteJointCoreDesc* revolute)
{
    __ct__5JointFUlRC11NvJointDesc(self, 0x40, desc);
    ((const void**)self)[2] = __vt__13RevoluteJoint;
    ((const void**)self)[0] = &__vt__13RevoluteJoint[2];
    ((const void**)self)[1] = &__vt__13RevoluteJoint[8];
    self->mLimit.low.value = 0.0f;
    self->mLimit.low.restitution = 0.0f;
    self->mLimit.low.hardness = 1.0f;
    self->mLimit.high.value = 0.0f;
    self->mLimit.high.restitution = 0.0f;
    self->mLimit.high.hardness = 1.0f;
    self->mMotor.velTarget = 3.402823466e+38f;
    self->mMotor.maxForce = 0.0f;
    self->mMotor.freeSpin = 0;
    self->mSpring.spring = 0.0f;
    self->mSpring.damper = 0.0f;
    self->mSpring.targetValue = 0.0f;
    new (&self->mEffMass00) NxMat33;
    self->mLimit = revolute->limit;
    self->mMotor = revolute->motor;
    self->mSpring = revolute->spring;
    f32 angle = revolute->projectionAngle;
    f32 distance = revolute->projectionDistance;
    self->mProjectionDistance = distance;
    self->mProjectionCos = cos(angle);
    self->mProjectionSin = sin(angle);
    self->mRevoluteFlags = revolute->flags;
    self->mProjectionMode = revolute->projectionMode;
    return self;
}

// the projection distance and the angle's cosine / sine
extern "C" void setProjection__13RevoluteJointFff(RevoluteJoint* self, f32 distance, f32 angle)
{
    self->mProjectionDistance = distance;
    self->mProjectionCos = cos(angle);
    self->mProjectionSin = sin(angle);
}

// Joint's description, then the revolute part
extern "C" void loadFromDesc__13RevoluteJointFRC11NvJointDescRC19NvJointRevoluteDesc(RevoluteJoint* self, const NvJointDesc& desc, const sRevoluteJointCoreDesc& revolute)
{
    self->Joint::loadFromDesc(desc);
    self->mLimit = revolute.limit;
    self->mMotor = revolute.motor;
    self->mSpring = revolute.spring;
    f32 angle = revolute.projectionAngle;
    f32 distance = revolute.projectionDistance;
    self->mProjectionDistance = distance;
    self->mProjectionCos = cos(angle);
    self->mProjectionSin = sin(angle);
    self->mRevoluteFlags = revolute.flags;
    self->mProjectionMode = revolute.projectionMode;
}

// the deleting destructor (Joint's, then the SDK allocator's free under the flag)
extern "C" RevoluteJoint* __dt__13RevoluteJointFv(RevoluteJoint* self, int flag)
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
extern "C" void revoluteJointRelease(Joint* joint)
{
    delete joint;
}

// the flags, the limits (flag 1), the motor (flag 2), the spring (flag 4)
extern "C" void setFlags__13RevoluteJointFUi(RevoluteJoint* self, u32 flags)
{
    self->mRevoluteFlags = flags;
}

extern "C" void setLimits__13RevoluteJointFRC20NxJointLimitPairDesc(RevoluteJoint* self, const NxJointLimitPairDesc& limits)
{
    self->mLimit = limits;
    self->mRevoluteFlags |= 1;
}

extern "C" u32 getLimits__13RevoluteJointFR20NxJointLimitPairDesc(RevoluteJoint* self, NxJointLimitPairDesc& limits)
{
    limits = self->mLimit;
    return self->mRevoluteFlags & 1;
}

extern "C" void setMotor__13RevoluteJointFRC11NxMotorDesc(RevoluteJoint* self, const NxMotorDesc& motor)
{
    self->mMotor = motor;
    self->mRevoluteFlags |= 2;
}

extern "C" u32 getMotor__13RevoluteJointCFR11NxMotorDesc(RevoluteJoint* self, NxMotorDesc& motor)
{
    motor = self->mMotor;
    return (self->mRevoluteFlags >> 1) & 1;
}

extern "C" void setSpring__13RevoluteJointFRC12NxSpringDesc(RevoluteJoint* self, const NxSpringDesc& spring)
{
    self->mSpring = spring;
    self->mRevoluteFlags |= 4;
}

extern "C" u32 getSpring__13RevoluteJointCFR12NxSpringDesc(RevoluteJoint* self, NxSpringDesc& spring)
{
    spring = self->mSpring;
    return (self->mRevoluteFlags >> 2) & 1;
}

// the hinge angle: the frames updated, body 0's axis against body 1's (acos of their dot), signed by body
// 0's second axis
extern "C" f32 getAngle__13RevoluteJointCFv(RevoluteJoint* self)
{
    updateFrames(self);
    NxVec3 axis0;
    NxVec3 normal0;
    if (!self->mBody[0]) {
        f32 nz, ny, nx, az, ay, ax;
        ax = self->mFrameAxis0[0].x;
        ay = self->mFrameAxis0[0].y;
        az = self->mFrameAxis0[0].z;
        nx = self->mFrameAxis1[0].x;
        ny = self->mFrameAxis1[0].y;
        nz = self->mFrameAxis1[0].z;
        axis0.x = ax;
        axis0.y = ay;
        axis0.z = az;
        normal0.x = nx;
        normal0.y = ny;
        normal0.z = nz;
    } else {
        const NxMat33& m = self->mBody[0]->mPose.rotation;
        const NxVec3& a = *jointGetFrameAxis0(self, 0);
        const NxVec3& n = *jointGetFrameAxis1(self, 0);
        f32 ax = m.m[0][0] * a.x + m.m[0][1] * a.y + m.m[0][2] * a.z;
        f32 ay = m.m[1][0] * a.x + m.m[1][1] * a.y + m.m[1][2] * a.z;
        f32 az = m.m[2][0] * a.x + m.m[2][1] * a.y + m.m[2][2] * a.z;
        f32 nx = m.m[0][0] * n.x + m.m[0][1] * n.y + m.m[0][2] * n.z;
        f32 ny = m.m[1][0] * n.x + m.m[1][1] * n.y + m.m[1][2] * n.z;
        f32 nz = m.m[2][0] * n.x + m.m[2][1] * n.y + m.m[2][2] * n.z;
        axis0.x = ax;
        axis0.y = ay;
        axis0.z = az;
        normal0.x = nx;
        normal0.y = ny;
        normal0.z = nz;
    }
    NxVec3 axis1;
    if (!self->mBody[1]) {
        axis1 = self->mFrameAxis0[1];
    } else {
        self->mBody[1]->mPose.rotation.multiply(self->mFrameAxis0[1], axis1);
    }
    f32 angle = NxMath::acos(nxDot(axis0, axis1));
    return angle * (nxDot(normal0, axis1) >= 0.0f ? 1.0f : -1.0f);
}

// the hinge angle as getAngle, with each body's rotation from its pose times its mass frame
extern "C" f32 revoluteJointGetAngle(RevoluteJoint* self)
{
    updateFrames(self);
    NxVec3 axis0;
    NxVec3 normal0;
    if (!self->mBody[0]) {
        f32 nz, ny, nx, az, ay, ax;
        ax = self->mFrameAxis0[0].x;
        ay = self->mFrameAxis0[0].y;
        az = self->mFrameAxis0[0].z;
        nx = self->mFrameAxis1[0].x;
        ny = self->mFrameAxis1[0].y;
        nz = self->mFrameAxis1[0].z;
        axis0.x = ax;
        axis0.y = ay;
        axis0.z = az;
        normal0.x = nx;
        normal0.y = ny;
        normal0.z = nz;
    } else {
        Body* body = self->mBody[0];
        NxMat34 world = PxMultiplyMat34(NxMat34(NxMat33(body->mActor2WorldQ), body->mActor2WorldP), body->mCMassLocalPose);
        NxMat33 m = world.rotation;
        axis0 = nxMatTimes(m, self->mFrameAxis0[0]);
        normal0 = nxMatTimes(m, self->mFrameAxis1[0]);
    }
    NxVec3 axis1;
    if (!self->mBody[1]) {
        axis1 = self->mFrameAxis0[1];
    } else {
        Body* body = self->mBody[1];
        NxMat34 world = PxMultiplyMat34(NxMat34(NxMat33(body->mActor2WorldQ), body->mActor2WorldP), body->mCMassLocalPose);
        NxMat33 m = world.rotation;
        axis1 = nxMatTimes(m, self->mFrameAxis0[1]);
    }
    f32 angle = NxMath::acos(nxDot(axis0, axis1));
    return angle * (nxDot(normal0, axis1) >= 0.0f ? 1.0f : -1.0f);
}

// the body's pose projected back onto the joint: the anchors' separation beyond the projection
// distance moves it, the axes' angle beyond the projection angle turns it about its anchor
extern "C" void revoluteJointProjectBody(RevoluteJoint* self, Body* body)
{
    NxVec3 position = body->mPose.translation;
    NxQuat orientation = body->mPoseQuat;
    int changed = 0;
    updateFrames(self);

    NxVec3 error;
    NxVec3 axis0;
    getLocalPointsDistance__10ConstraintCFRC6NxVec3RC6NxVec3R6NxVec3(self, &self->mFrameP[0], &self->mFrameP[1], &error);
    f32 errorSq = nxDot(error, error);
    if (errorSq >= self->mProjectionDistance * self->mProjectionDistance) {
        if (body == self->mBody[0]) {
            error = nxVecNeg(error);
        }
        if (errorSq != 0.0f) {
            f32 length = PxFastSqrt(errorSq);
            f32 f = (length - self->mProjectionDistance) / length;
            error *= f;
        }
        position += error;
        changed = 1;
    }

    if (self->mBody[0]) {
        self->mBody[0]->mPose.rotation.multiply(self->mFrameAxis2[0], axis0);
    } else {
        axis0 = self->mFrameAxis2[0];
    }
    NxVec3 axis1;
    if (self->mBody[1]) {
        self->mBody[1]->mPose.rotation.multiply(self->mFrameAxis2[1], axis1);
    } else {
        axis1 = self->mFrameAxis2[1];
    }

    f32 cosine = nxDot(axis0, axis1);
    if (cosine < self->mProjectionCos) {
        const NxVec3& local = self->mFrameP[body == self->mBody[1]];
        NxVec3 anchor = nxMat34Times(body->mPose, local);
        anchor += error;
        NxVec3* other;
        NxVec3* own;
        if (body == self->mBody[0]) {
            other = &axis1;
            own = &axis0;
        } else {
            other = &axis0;
            own = &axis1;
        }
        NxVec3 normal = *own - *other * cosine;
        f32 sine = PxFastSqrt(1.0f - cosine * cosine);
        f32 inv = 1.0f / sine;
        normal *= inv;
        NxVec3 goal = *other * self->mProjectionCos + normal * self->mProjectionSin;
        NxMat33 rotation;
        PxMat33FromToRotation(own, &goal, &rotation);
        NxMat33 newRotation = multiply(rotation, body->mPose.rotation);
        position = anchor - nxMatTimes(newRotation, local);
        NxQuat q;
        nxMatToQuat(q, newRotation);
        nxQuatNormalize(q);
        orientation = q;
        changed = 1;
    }
    if (changed) {
        jointProjMoveTo__4BodyFRC6NxVec3RC6NxQuat(body, &position, &orientation);
    }
}

// a x b, a second out of line copy
extern "C" NxVec3 PxCrossByValueRevoluteJoint(const NxVec3& a, const NxVec3& b)
{
    NxVec3 result;
    result.x = a.y * b.z - a.z * b.y;
    result.y = a.z * b.x - a.x * b.z;
    result.z = a.x * b.y - a.y * b.x;
    return result;
}

// the revolute anchors' relative velocity: each body's velocity at its arm, body 0's
// minus body 1's
extern "C" void computeRelativeVelocity__13RevoluteJointFR6NxVec3(RevoluteJoint* self, NxVec3* velocity)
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

// the anchors' point impulse: their relative velocity plus the bias through the effective
// mass, the total kept under the break impulse (squared; a break record when it is crossed),
// then applied to the bodies at their arms
extern "C" void revoluteJointApplyImpulse(RevoluteJoint* self)
{
    if (jointIsBroken(self)) {
        return;
    }
    sPxImpulse impulse;
    NxVec3 velocity;
    computeRelativeVelocity__13RevoluteJointFR6NxVec3(self, &velocity);
    if (self->mMaxForce < 3.402823466e+38f) {
        NxVec3& total = *(NxVec3*)&self->mImpulseSumX;
        NxVec3 sum = sumOfZyxDeclXyz(total, velocity);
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
    velocity.x *= -1.0f;
    velocity.y *= -1.0f;
    velocity.z *= -1.0f;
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

// the revolute joint's rows: the anchors' arms, the bias and the point constraint's effective mass, the
// break impulse squared, then two angular rows holding the hinge axes together
extern "C" void revoluteJointAddRows(RevoluteJoint* self, sAxisConstraintRowPool* rows, f32 dt)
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
    f32 invDt = 1.0f / dt;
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
        }
        if (self->mMaxForce < 3.402823466e+38f) {
            self->mMaxForceSq = self->mMaxForce * self->mMaxForce;
            if (self->mMaxForceSq == 0.0f) {
                self->mMaxForceSq = 1.1920929e-7f;
            }
            ((NxVec3*)&self->mImpulseSumX)->zero();
        }
        NxVec3 axis0;
        NxVec3 normal0;
        if (self->mBody[0]) {
            bodyLocalToWorldVector(self->mBody[0], *jointGetFrameAxis0(self, 0), &axis0);
            bodyLocalToWorldVector(self->mBody[0], *jointGetFrameAxis1(self, 0), &normal0);
        } else {
            axis0 = *jointGetFrameAxis0(self, 0);
            normal0 = *jointGetFrameAxis1(self, 0);
        }
        NxVec3 hinge0;
        NxVec3 hinge1;
        if (self->mBody[0]) {
            bodyLocalToWorldVector(self->mBody[0], *jointGetFrameAxis(self, 0), &hinge0);
        } else {
            hinge0 = *jointGetFrameAxis(self, 0);
        }
        if (self->mBody[1]) {
            bodyLocalToWorldVector(self->mBody[1], *jointGetFrameAxis(self, 1), &hinge1);
        } else {
            hinge1 = *jointGetFrameAxis(self, 1);
        }
        NxVec3 error = __er__6NxVec3CFRC6NxVec3(hinge0, hinge1);
        f32 error0 = -invDt * __or__6NxVec3CFRC6NxVec3(&error, &axis0);
        f32 error1 = -invDt * __or__6NxVec3CFRC6NxVec3(&error, &normal0);
        init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3ffR8Solvable(jointAddRow(self, rows), 3, body0, body1, &axis0, self, error0, self->mMaxTorque);
        init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3ffR8Solvable(jointAddRow(self, rows), 3, body0, body1, &normal0, self, error1, self->mMaxTorque);
    }
}

// the revolute joint's limit, motor and spring rows: the nearer violated limit (the angle compared
// across the wrap) as an angular row with its bounce, else Joint's limit planes; the motor (free spin: a one-sided row
// the speed) or the spring (the angle's error, wrapped to [-pi, pi]) about frame axis 2
extern "C" void revoluteJointAddLimitMotorRows(RevoluteJoint* self, sAxisConstraintRowPool* rows, f32 dt)
{
    f32 size;
    sJointSolverBody* body0 = self->mBody[0] ? (sJointSolverBody*)self->mBody[0]->mpSolverBody : 0;
    sJointSolverBody* body1 = self->mBody[1] ? (sJointSolverBody*)self->mBody[1]->mpSolverBody : 0;
    if ((self->mRevoluteFlags & 1) && self->mLimit.low.value < self->mLimit.high.value) {
        f32 angle = getAngle__13RevoluteJointCFv(self);
        f32 low = self->mLimit.low.value - angle;
        f32 high = angle - self->mLimit.high.value;
        if (low > 0.0f) {
            high = angle + (6.2831855f - self->mLimit.high.value);
            if (high < low) {
                low = 0.0f;
            }
        } else if (high > 0.0f) {
            low = self->mLimit.low.value + (6.2831855f - angle);
            if (!(low < high)) {
                low = 0.0f;
            }
        } else {
            low = 0.0f;
            high = 0.0f;
        }
        if (low) {
            NxVec3 axis;
            getGlobalAxis__5JointCFR6NxVec3(self, axis);
            f32 bias = -low / dt;
            sAxisConstraintRow* row = jointAddRow(self, rows);
            jointAngularRow(self, row, body0, body1, axis, 2, bias, 3.402823466e+38f);
            limitBounce(row, self->mLimit.low);
        } else if (high) {
            NxVec3 axis;
            getGlobalAxis__5JointCFR6NxVec3(self, axis);
            axis = nxVecNeg(axis);
            f32 bias = -high / dt;
            sAxisConstraintRow* row = jointAddRow(self, rows);
            jointAngularRow(self, row, body0, body1, axis, 2, bias, 3.402823466e+38f);
            limitBounce(row, self->mLimit.high);
        }
    } else {
        self->Joint::processLimitsToAxisConstraints(rows, dt);
    }
    if ((self->mRevoluteFlags & 2) && self->mMotor.maxForce != 0.0f) {
        NxVec3 axis;
        getGlobalAxis__5JointCFR6NxVec3(self, axis);
        f32 bias = 0.0f;
        sAxisConstraintRow* row = jointAddRow(self, rows);
        if (self->mMotor.freeSpin) {
            if (self->mMotor.velTarget < 0.0f) {
                axis = nxVecNeg(axis);
            }
            jointAngularRow(self, row, body0, body1, axis, 2, bias, self->mMotor.maxForce);
            row->mTargetVelocity = fabs(self->mMotor.velTarget);
        } else {
            jointAngularRow(self, row, body0, body1, axis, 3, bias, self->mMotor.maxForce);
            row->mTargetVelocity = self->mMotor.velTarget;
        }
        row->mBreakExempt = 1;
    } else if ((self->mRevoluteFlags & 4) && (self->mSpring.spring != 0.0f || self->mSpring.damper != 0.0f)) {
        sAxisConstraintRow* row = jointAddRow(self, rows);
        NxVec3 axis;
        getGlobalAxis__5JointCFR6NxVec3(self, axis);
        f32 error = getAngle__13RevoluteJointCFv(self) - self->mSpring.targetValue;
        size = fabs(error);
        if (size > NxPiF32) {
            f32 remainder = 6.2831855f - size;
            error = remainder * -(error >= 0.0f ? 1.0f : -1.0f);
        }
        f32 bias = error / dt;
        f32 a, b;
        implicitSpring__14AxisConstraintFfffRfRf(&a, &b, self->mSpring.spring, self->mSpring.damper, dt);
        if (body0) {
            row->mBody0 = body0;
        }
        if (body1) {
            row->mBody1 = body1;
        }
        row->mLinear = axis;
        row->mType = 3;
        row->mUnilateral = row->mType == 0 || row->mType == 2;
        row->mAngularOnly = row->mType == 2 || row->mType == 3 || row->mType == 5;
        row->mDisabled = 0;
        row->mFrictionSaturated = 0;
        row->mBreakExempt = 0;
        row->mContactForceDwordOffset = 0;
        row->mError = bias;
        row->mTargetVelocity = 0.0f;
        row->mAccumulatedImpulse = 0.0f;
        row->mAccumulatedForce = 0.0f;
        row->mMaxForce = 3.402823466e+38f;
        row->mpOwner = self;
        reinterpret_cast<AxisConstraint*>(row)->computeSpringDamper(a, b);
    }
}

extern "C" void visualize__13RevoluteJointFRQ212NxFoundation15DebugRenderable(RevoluteJoint*) {}

// the projection distance and angle (setProjection's cosine back through acos)
extern "C" void getProjection__13RevoluteJointCFRfRf(RevoluteJoint* self, f32& distance, f32& angle)
{
    distance = self->mProjectionDistance;
    angle = NxMath::acos(self->mProjectionCos);
}

extern "C" u32 getFlags__13RevoluteJointCFv(const RevoluteJoint* self)
{
    return self->mRevoluteFlags;
}

// the bias cleared
extern "C" void zeroBias__13RevoluteJointFv(RevoluteJoint* self)
{
    self->mBiasX = self->mBiasY = self->mBiasZ = 0.0f;
}

extern "C" u32 revoluteJointGetFlagsViaNv(u8* base)
{
    return getFlags__13RevoluteJointCFv(revoluteOf(base));
}

extern "C" void revoluteJointSetFlagsViaNv(u8* base, u32 flags)
{
    setFlags__13RevoluteJointFUi(revoluteOf(base), flags);
}

extern "C" f32 revoluteJointGetAngleViaNv(u8* base)
{
    return revoluteJointGetAngle(revoluteOf(base));
}

extern "C" void revoluteJointGetProjectionViaNv(u8* base, f32& distance, f32& angle)
{
    getProjection__13RevoluteJointCFRfRf(revoluteOf(base), distance, angle);
}

extern "C" void revoluteJointSetProjectionViaNv(u8* base, f32 distance, f32 angle)
{
    setProjection__13RevoluteJointFff(revoluteOf(base), distance, angle);
}

extern "C" u32 revoluteJointGetSpringViaNv(u8* base, NxSpringDesc& spring)
{
    return getSpring__13RevoluteJointCFR12NxSpringDesc(revoluteOf(base), spring);
}

extern "C" void revoluteJointSetSpringViaNv(u8* base, const NxSpringDesc& spring)
{
    setSpring__13RevoluteJointFRC12NxSpringDesc(revoluteOf(base), spring);
}

extern "C" u32 revoluteJointGetMotorViaNv(u8* base, NxMotorDesc& motor)
{
    return getMotor__13RevoluteJointCFR11NxMotorDesc(revoluteOf(base), motor);
}

extern "C" void revoluteJointSetMotorViaNv(u8* base, const NxMotorDesc& motor)
{
    setMotor__13RevoluteJointFRC11NxMotorDesc(revoluteOf(base), motor);
}

extern "C" u32 revoluteJointGetLimitsViaNv(u8* base, NxJointLimitPairDesc& limits)
{
    return getLimits__13RevoluteJointFR20NxJointLimitPairDesc(revoluteOf(base), limits);
}

extern "C" void revoluteJointSetLimitsViaNv(u8* base, const NxJointLimitPairDesc& limits)
{
    setLimits__13RevoluteJointFRC20NxJointLimitPairDesc(revoluteOf(base), limits);
}

extern "C" void revoluteJointReleaseViaNv(u8* base)
{
    revoluteJointRelease(revoluteOf(base));
}

extern "C" void revoluteJointLoadFromDescViaNv(u8* base, const NvJointDesc& desc, const sRevoluteJointCoreDesc& revolute)
{
    loadFromDesc__13RevoluteJointFRC11NvJointDescRC19NvJointRevoluteDesc(revoluteOf(base), desc, revolute);
}

// a shape pair the broad phase drops: with a compound (type 9) shape, true when no child pair passes the
// scene's pair filter; else true when the scene's pair test fails
extern "C" bool sapIsShapePairFiltered(Shape* shape0, Shape* shape1, Scene* scene)
{
    Shape** other;
    if (shape0->mType == 9) {
        if (shape1->mType == 9) {
            u32 count0 = shape0->getNbShapes();
            Shape** children0 = ((sCompoundShapeChildren*)shape0)->children.mBegin;
            u32 count1 = shape1->getNbShapes();
            Shape** children1 = ((sCompoundShapeChildren*)shape1)->children.mBegin;
            bool found = false;
            for (u32 i = 0; i < count0; i++) {
                other = children1;
                Shape* child = *children0++;
                for (u32 j = 0; j < count1; j++) {
                    if (needContacts__5SceneCFRC5ShapeRC5Shape(scene, child, *other)) {
                        found = true;
                        break;
                    }
                    other++;
                }
            }
            if (!found) {
                return true;
            }
        } else {
            int count = shape0->getNbShapes();
            Shape** children = ((sCompoundShapeChildren*)shape0)->children.mBegin;
            bool found = false;
            while (count--) {
                if (needContacts__5SceneCFRC5ShapeRC5Shape(scene, *children++, shape1)) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                return true;
            }
        }
    } else if (shape1->mType == 9) {
        int count = shape1->getNbShapes();
        Shape** children = ((sCompoundShapeChildren*)shape1)->children.mBegin;
        bool found = false;
        while (count--) {
            if (needContacts__5SceneCFRC5ShapeRC5Shape(scene, *children++, shape0)) {
                found = true;
                break;
            }
        }
        if (!found) {
            return true;
        }
    } else if (!needPairContacts__5SceneFP5ShapeP5ShapeUi(scene, shape0, shape1, scene->mTimeStamp)) {
        return true;
    }
    return false;
}

extern "C" const void* __vt__13RevoluteJoint[] = {
    0, 0, 0, 0, (void*)revoluteJointApplyImpulse, (void*)zeroBias__13RevoluteJointFv, (void*)notifyMaxForceExceeded__5JointFPvf, (void*)applyImpulse__5JointFR6NxVec3ff, 0,
    0, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC20NvJointPrismaticDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointCylindricalDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointPointOnLineDesc,
    (void*)loadFromDesc__7NvJointFRC11NvJointDescRC23NvJointPointOnPlaneDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC16NvJointFixedDesc, (void*)revoluteJointLoadFromDescViaNv,
    (void*)loadFromDesc__7NvJointFRC11NvJointDescRC21NvJointSphereicalDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC19NvJointDistanceDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC17NvJointPulleyDesc,
    (void*)loadFromDesc__7NvJointFRC11NvJointDescRC13NvJointD6Desc, (void*)revoluteJointReleaseViaNv, (void*)jointGetSceneViaNv, (void*)jointSetNpJointViaNv,
    (void*)jointGetNpJointViaNv, (void*)jointGetFramePViaNv, (void*)jointGetFrameQViaNv, (void*)jointSetFramePViaNv, (void*)jointSetFrameQViaNv,
    (void*)jointSetFrameViaNv, (void*)jointGetBreakForceViaNv, (void*)jointSetBreakForceViaNv, (void*)jointBreakViaNv, (void*)jointGetStateViaNv,
    (void*)constraintGetBodyFromNvJoint, (void*)jointGetTypeViaNv, (void*)jointSetPublicFlagsViaNv, (void*)jointGetPublicFlagsViaNv, (void*)jointSetProjectionModeViaNv,
    (void*)jointGetProjectionModeViaNv, (void*)jointGetNextInSceneViaNv, (void*)jointSetLimitPointViaNv, (void*)jointGetLimitPointViaNv, (void*)jointAddLimitPlaneViaNv,
    (void*)jointPurgeLimitPlanesViaNv, (void*)jointResetLimitPlaneIteratorViaNv, (void*)jointHasMoreLimitPlanesViaNv, (void*)jointGetNextLimitPlaneViaNv, (void*)jointSetMaxDistanceViaNv,
    (void*)jointSetMinDistanceViaNv, (void*)jointSetDistanceFlagsViaNv, (void*)jointGetMaxDistanceViaNv, (void*)jointGetMinDistanceViaNv, (void*)jointGetDistanceFlagsViaNv,
    (void*)jointSetPulleyViaNv, (void*)jointSetTargetDistanceViaNv, (void*)jointSetStiffnessViaNv, (void*)jointSetRatioViaNv, (void*)jointGetPulleyViaNv,
    (void*)jointGetTargetDistanceViaNv, (void*)jointGetStiffnessViaNv, (void*)jointGetRatioViaNv, (void*)revoluteJointSetLimitsViaNv, (void*)revoluteJointGetLimitsViaNv,
    (void*)revoluteJointSetMotorViaNv, (void*)revoluteJointGetMotorViaNv, (void*)revoluteJointSetSpringViaNv, (void*)revoluteJointGetSpringViaNv, (void*)revoluteJointSetProjectionViaNv,
    (void*)revoluteJointGetProjectionViaNv, (void*)revoluteJointGetAngleViaNv, (void*)jointSetSphereTwistLimitViaNv, (void*)jointGetSphereTwistLimitViaNv, (void*)jointSetSwingLimitViaNv,
    (void*)jointGetSwingLimitViaNv, (void*)revoluteJointSetFlagsViaNv, (void*)revoluteJointGetFlagsViaNv, (void*)jointSetTwistSpringViaNv, (void*)jointSetSwingSpringViaNv,
    (void*)jointSetJointSpringViaNv, (void*)jointGetTwistSpringViaNv, (void*)jointGetSwingSpringViaNv, (void*)jointGetJointSpringViaNv, (void*)jointSetSwingAxisViaNv,
    (void*)jointGetSwingAxisViaNv, (void*)jointSetProjectionDistanceViaNv, (void*)jointGetProjectionDistanceViaNv, (void*)jointGetLinMotionViaNv, (void*)jointGetAngMotionViaNv,
    (void*)jointGetLinearLimitViaNv, (void*)jointGetSwing1LimitViaNv, (void*)jointGetSwing2LimitViaNv, (void*)jointGetTwistLimitViaNv, (void*)jointGetLinDriveViaNv,
    (void*)jointGetSwingDriveViaNv, (void*)jointGetTwistDriveViaNv, (void*)jointGetSlerpDriveViaNv, (void*)jointGetDrivePQViaNv, (void*)jointGetDriveVelViaNv,
    (void*)jointGetProjectionParamsViaNv, (void*)jointSetDrivePViaNv, (void*)jointSetDriveQViaNv, (void*)jointSetDriveLinearVelocityViaNv, (void*)jointSetDriveAngularVelocityViaNv,
    (void*)jointGetGearRatioViaNv, (void*)getBody__10ConstraintFUi, (void*)visualize__13RevoluteJointFRQ212NxFoundation15DebugRenderable, (void*)getFrameP__5JointFUi,
    (void*)getFrameQ__5JointFUi, (void*)setFrameP__5JointFUiRC6NxVec3, (void*)setFrameQ__5JointFUiRC6NxQuat,
    (void*)setFrame__5JointFUiRC6NxVec3RC6NxQuat, (void*)loadFromDesc__5JointFRC11NvJointDesc, (void*)jointSetMaxDistance,
    (void*)jointSetMinDistance, (void*)jointSetDistanceFlags, (void*)jointGetMaxDistance, (void*)jointGetMinDistance, (void*)jointGetDistanceFlags,
    (void*)getBreakForce__5JointCFRfRf, (void*)setBreakForce__5JointFff, (void*)jointSetPulley, (void*)jointSetTargetDistance,
    (void*)jointSetStiffness, (void*)jointSetRatio, (void*)jointGetPulley, (void*)jointGetTargetDistance, (void*)jointGetStiffness,
    (void*)jointGetRatio, (void*)setLimits__13RevoluteJointFRC20NxJointLimitPairDesc, (void*)getLimits__13RevoluteJointFR20NxJointLimitPairDesc, (void*)setMotor__13RevoluteJointFRC11NxMotorDesc, (void*)getMotor__13RevoluteJointCFR11NxMotorDesc,
    (void*)setSpring__13RevoluteJointFRC12NxSpringDesc, (void*)getSpring__13RevoluteJointCFR12NxSpringDesc, (void*)setProjection__13RevoluteJointFff, (void*)getProjection__13RevoluteJointCFRfRf,
    (void*)revoluteJointGetAngle, (void*)jointSetSphereTwistLimit, (void*)jointGetSphereTwistLimit, (void*)jointSetSwingLimit, (void*)jointGetSwingLimit,
    (void*)jointSetTwistSpring, (void*)jointSetSwingSpring, (void*)jointSetJointSpring, (void*)jointGetTwistSpring, (void*)jointGetSwingSpring,
    (void*)jointGetJointSpring, (void*)jointSetSwingAxis, (void*)jointGetSwingAxis, (void*)jointSetProjectionDistance, (void*)jointGetProjectionDistance,
    (void*)jointSetLinMotion, (void*)jointGetLinMotion, (void*)jointSetAngMotion, (void*)jointGetAngMotion, (void*)jointSetLinearLimit,
    (void*)jointSetSwing1Limit, (void*)jointSetSwing2Limit, (void*)jointSetTwistLimit, (void*)jointGetLinearLimit, (void*)jointGetSwing1Limit,
    (void*)jointGetSwing2Limit, (void*)jointGetTwistLimit, (void*)jointSetLinDrive, (void*)jointGetLinDrive, (void*)jointSetSwingDrive,
    (void*)jointGetSwingDrive, (void*)jointSetTwistDrive, (void*)jointGetTwistDrive, (void*)jointSetSlerpDrive, (void*)jointGetSlerpDrive,
    (void*)setFlags__13RevoluteJointFUi, (void*)getFlags__13RevoluteJointCFv, (void*)jointSetDrivePQ, (void*)jointGetDrivePQ,
    (void*)jointSetDriveVel, (void*)jointGetDriveVel, (void*)jointSetProjectionParams, (void*)jointGetProjectionParams, (void*)jointSetDriveP,
    (void*)jointSetDriveQ, (void*)jointSetDriveLinearVelocity, (void*)jointSetDriveAngularVelocity, (void*)jointSetGearRatio, (void*)jointGetGearRatio,
    (void*)getState__5JointFv, (void*)setLimitPoint__5JointFR6NxVec3i, (void*)getLimitPoint__5JointFR6NxVec3,
    (void*)addLimitPlane__5JointFRC6NxVec3R6NxVec3, (void*)purgeLimitPlanes__5JointFv,
    (void*)resetLimitPlaneIterator__5JointFv, (void*)hasMoreLimitPlanes__5JointFv,
    (void*)getNextLimitPlane__5JointFR6NxVec3Rf, (void*)getType__5JointFv, (void*)getNextInScene__5JointFv,
    (void*)notifyMaxForceExceeded__5JointFPvf, (void*)__dt__13RevoluteJointFv, (void*)revoluteJointAddRows, (void*)revoluteJointAddLimitMotorRows, (void*)revoluteJointProjectBody,
    (void*)jointComShiftUpdate, (void*)applyImpulse__5JointFR6NxVec3ff, (void*)breakJoint__5JointFv, (void*)setPublicFlags__5JointFUi,
    (void*)getPublicFlags__5JointCFv, (void*)getScene__5JointFv, (void*)setNpJoint__5JointFP7NpJoint,
    (void*)jointGetNpJoint, (void*)setProjectionMode__5JointF21NxJointProjectionMode, (void*)getProjectionMode__5JointFv,
    (void*)revoluteJointRelease, (void*)loadFromDesc__13RevoluteJointFRC11NvJointDescRC19NvJointRevoluteDesc, (void*)revoluteJointApplyImpulse, (void*)zeroBias__13RevoluteJointFv,
};
