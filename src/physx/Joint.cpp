// Joint.cpp: the joint core: construction from the descriptor, destruction, its scene and bodies, breaking, the frames,
// the limit point and limit planes and their rows.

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

extern "C" int PxReportError(int code, char* file, int line, u8* pFlag, char* fmt, ...); // Actor.cpp

// A limit plane: normal . x + d = 0, in the space of the joint's mLimitPlaneBody.
struct sJointLimitPlane {
    sJointLimitPlane() {}
    static void* operator new(unsigned long size, int type)
    {
        return gPxAllocator->malloc(size, type);
    }

  NxVec3 normal;
  f32 d;
  sJointLimitPlane* next;
};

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
extern "C" void sceneAddToDeadJointList(Scene* scene, Joint* joint);                              // Scene.cpp: links it into the dead joint list
extern "C" void sceneQueueEvent(Scene* scene, sJointBreakRecord* record);                // Scene.cpp: links it into the event queue

static sJointLimitPlane* sLimitPlaneIterator; // resetLimitPlaneIterator / getNextLimitPlane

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

// to = from, read before written
static inline void set(NxVec3& to, const NxVec3& from)
{
    f32 x = from.x;
    f32 y = from.y;
    f32 z = from.z;
    to.x = x;
    to.y = y;
    to.z = z;
}

static inline void column(NxVec3& r, const NxMat33& m, int i)
{
    r.x = m.m[0][i];
    r.y = m.m[1][i];
    r.z = m.m[2][i];
}

extern "C" void jointUpdateFrame(Joint* joint, u32 i);
extern "C" void jointSetBodies(Joint* joint, Body* body0, Body* body1);

// Recomputes the frames of the bodies that moved since the last time (by the body's stamp), then tells the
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

// The SDK's NxMat34::operator% (by value: a named destination, then multiplyByInverseRT)
static inline NxVec3 inverseRTTimes(const NxMat34& m, const NxVec3& src)
{
    NxVec3 dest;
    m.multiplyByInverseRT(src, dest);
    return dest;
}

// getState() == NX_JS_BROKEN
static inline bool jointIsBroken(const Joint* joint)
{
    return JOINT_STATE(joint->mFlags) == JOINT_BROKEN;
}

extern "C" f32 jointLimitPlaneDistance(Joint* joint, sJointLimitPlane* plane, NxVec3& point, NxVec3& normal, f32& d);

// NxJointState 1 (simulating), with the frames current.
static inline void enterSimulating(Joint* joint)
{
    updateFrames(joint);
    JOINT_SET_STATE(joint->mFlags, 1);
}

extern "C" void disableAxCons__5JointFv(Joint* joint);

// r = v in the space of pose (the inverse of a rigid transform)
static inline const NxVec3& multiplyByInverseRT(NxVec3& r, const NxMat34& pose, const NxVec3& v)
{
    NxVec3 d;
    sub(d, v, pose.translation);
    rotateTranspose(r, pose.rotation, d);
    return r;
}

extern "C" void* __dt__5JointFv(Joint* self, int flag); // Joint's destructor
extern "C" NxMat33 multiply(const NxMat33& first, const NxMat33& second); // Actor.cpp: the product
extern "C" f32 PxFastSqrt(f32 x);                                                            // IceContainer: the square root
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
extern "C" void visualize__5JointFv();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointPointOnLineDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC23NvJointPointOnPlaneDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC16NvJointFixedDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC19NvJointRevoluteDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC21NvJointSphereicalDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC19NvJointDistanceDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC17NvJointPulleyDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC13NvJointD6Desc();
extern "C" void processToAxisConstraints__5JointFPvf();
extern "C" void processLimitsToAxisConstraints__5JointFPvf();
extern "C" void projectPose__5JointFPv();
extern "C" void breakJoint__5JointFv();
extern "C" void notifyMaxForceExceeded__5JointFPvf();
extern "C" void applyImpulse__5JointFR6NxVec3ff();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC20NvJointPrismaticDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointCylindricalDesc();

Joint::Joint(u32 typeMask, const NvJointDesc& desc)
{
    mNpJoint = 0;
    mTypeMask = typeMask;
    mpRows = 0;
    mNpJoint = desc.npJoint;
    mType = desc.type;
    mScene = 0;
    mFlags = 0;
    mpNextInScene = 0;
    mpNextJointOfBody0 = 0;
    mpNextJointOfBody1 = 0;
    mImpulseAccumulator.x = mImpulseAccumulator.y = mImpulseAccumulator.z = 0.0f;
    mLimitPoint.x = mLimitPoint.y = mLimitPoint.z = 0.0f;
    mLimitPlanes = 0;
    mProjectionMode = 0;
    mMaxForce = desc.maxForce;
    mMaxTorque = desc.maxTorque;
    mBody[0] = desc.body[0];
    mBody[1] = desc.body[1];
    mPoseStamp[0] = -1;
    mPoseStamp[1] = -1;
    mLimitPointBody = desc.body[1];
    mLimitPlaneBody = desc.body[0];
    mGlobalFrameP[0] = desc.frameP[0];
    mGlobalFrameP[1] = desc.frameP[1];
    mGlobalFrameQ[0] = desc.frameQ[0];
    mGlobalFrameQ[1] = desc.frameQ[1];
    jointUpdateFrame(this, 0);
    jointUpdateFrame(this, 1);
    setPublicFlags(desc.publicFlags);
}

void Joint::loadFromDesc(const NvJointDesc& desc)
{
    mMaxForce = desc.maxForce;
    mMaxTorque = desc.maxTorque;
    jointSetBodies(this, desc.body[0], desc.body[1]);
    mGlobalFrameP[0] = desc.frameP[0];
    mGlobalFrameP[1] = desc.frameP[1];
    mGlobalFrameQ[0] = desc.frameQ[0];
    mGlobalFrameQ[1] = desc.frameQ[1];
    jointUpdateFrame(this, 0);
    jointUpdateFrame(this, 1);
    setPublicFlags(desc.publicFlags);
}

Joint::~Joint()
{
    if (mScene) {
        mScene->removeJoint(static_cast<NvJoint*>(this));
    }
    Joint::purgeLimitPlanes();
}

void Joint::setScene(Scene* scene)
{
    mScene = scene;
    if (!scene) {
        mFlags &= ~1;
    }
}

Scene* Joint::getScene()
{
    return mScene;
}

// body i's frame in the body's space (the description gives it in world space), cached by the body's stamp.
extern "C" void jointUpdateFrame(Joint* joint, u32 i)
{
    NxMat33 rotation;
    nxQuatToMat(rotation, joint->mGlobalFrameQ[i]);
    NxVec3 axis0;
    column(axis0, rotation, 0);
    NxVec3 axis1;
    NxVec3 axis2;
    NxQuat bodyQ;
    column(axis1, rotation, 1);
    column(axis2, rotation, 2);
    NxVec3 neg(-axis1.x, -axis1.y, -axis1.z);
    axis1 = neg;
    if (joint->mBody[i]) {
        NxVec3 frameAxis0;
        rotateTranspose(frameAxis0, joint->mBody[i]->mCMassLocalPose.rotation, axis0);
        joint->mFrameAxis0[i] = frameAxis0;
        NxVec3 frameAxis1;
        rotateTranspose(frameAxis1, joint->mBody[i]->mCMassLocalPose.rotation, axis1);
        joint->mFrameAxis1[i] = frameAxis1;
        NxVec3 frameAxis2;
        rotateTranspose(frameAxis2, joint->mBody[i]->mCMassLocalPose.rotation, axis2);
        joint->mFrameAxis2[i] = frameAxis2;
        NxVec3 frameP = inverseRTTimes(joint->mBody[i]->mCMassLocalPose, joint->mGlobalFrameP[i]);
        joint->mFrameP[i] = frameP;
        nxMatToQuat(bodyQ, joint->mBody[i]->mCMassLocalPose.rotation);
        joint->mFrameQ[i] = !bodyQ * joint->mGlobalFrameQ[i];
        joint->mPoseStamp[i] = joint->mBody[i]->mPoseVersion;
    } else {
        joint->mFrameAxis0[i] = axis0;
        joint->mFrameAxis1[i] = axis1;
        joint->mFrameAxis2[i] = axis2;
        joint->mFrameP[i] = joint->mGlobalFrameP[i];
        joint->mFrameQ[i] = joint->mGlobalFrameQ[i];
    }
}

// frame axis 2 of body 0 in world space (revoluteJointAddLimitMotorRows)
extern "C" void getGlobalAxis__5JointCFR6NxVec3(Joint* joint, NxVec3& axis)
{
    updateFrames(joint);
    if (joint->mBody[0]) {
        joint->mBody[0]->mPose.rotation.multiply(joint->mFrameAxis2[0], axis);
    } else {
        axis = joint->mFrameAxis2[0];
    }
}

// Scene::removeBody's call: a joint on the removed body breaks.
extern "C" void jointBreakIfAttached(Joint* joint, Body* body)
{
    if (body == joint->mBody[0] || body == joint->mBody[1]) {
        if (joint->mBody[0]) {
            joint->mBody[0]->wakeUp(20.0f * 0.02f);
        }
        if (joint->mBody[1]) {
            joint->mBody[1]->wakeUp(20.0f * 0.02f);
        }
        joint->mBody[0] = 0;
        Scene* scene = joint->mScene;
        joint->mBody[1] = 0;
        scene->removeJoint(static_cast<NvJoint*>(joint));
        JOINT_SET_STATE(joint->mFlags, JOINT_BROKEN);
        sceneAddToDeadJointList(scene, joint);
    }
}

// the joint breaks (state 2) and leaves the scene's list.
void Joint::breakJoint()
{
    Scene* scene = mScene;
    scene->removeJoint(static_cast<NvJoint*>(this));
    JOINT_SET_STATE(mFlags, JOINT_BROKEN);
    if (mBody[0]) {
        mBody[0]->wakeUp(20.0f * 0.02f);
    }
    if (mBody[1]) {
        mBody[1]->wakeUp(20.0f * 0.02f);
    }
    mBody[0] = 0;
    mBody[1] = 0;
    sceneAddToDeadJointList(scene, this);
}

int Joint::getType()
{
    return mType;
}

void Joint::setBreakForce(f32 maxForce, f32 maxTorque)
{
    mMaxForce = maxForce;
    mMaxTorque = maxTorque;
}

// ---- getBreakForce ----

extern "C" void getBreakForce__5JointCFRfRf(Joint* self, f32& maxForce, f32& maxTorque)
{
    maxForce = self->mMaxForce;
    maxTorque = self->mMaxTorque;
}

// a new pair of bodies; a joint that had bodies leaves the scene's list and comes back.
extern "C" void jointSetBodies(Joint* joint, Body* body0, Body* body1)
{
    if (body0 == joint->mBody[0] && body1 == joint->mBody[1]) {
        return;
    }
    Scene* scene = joint->mScene;
    bool wasFree;
    if (joint->mBody[0] || joint->mBody[1]) {
        wasFree = false;
        scene->removeJoint(static_cast<NvJoint*>(joint));
        joint->mBody[0] = 0;
        joint->mBody[1] = 0;
        JOINT_SET_STATE(joint->mFlags, JOINT_BROKEN);
    } else {
        wasFree = true;
    }
    joint->mBody[0] = body0;
    joint->mBody[1] = body1;
    joint->mPoseStamp[0] = -1;
    joint->mPoseStamp[1] = -1;
    if (joint->mFlags & 2) {
        joint->mLimitPointBody = body0;
        joint->mLimitPlaneBody = body1;
    } else {
        joint->mLimitPointBody = body1;
        joint->mLimitPlaneBody = body0;
    }
    if (!wasFree) {
        scene->addJoint(*joint);
    }
}

int Joint::getState()
{
    return JOINT_STATE(mFlags);
}

void Joint::setLimitPoint(NxVec3& point, int pointIsOnBody1)
{
    if (jointIsBroken(this)) {
        PxReportError(1, "Joint.cpp", 434, 0, "Joint::setLimitPoint: Joint is broken. Broken joints can't be manipulated!");
        return;
    }
    if (pointIsOnBody1) {
        mFlags &= ~2;
    } else {
        mFlags |= 2;
    }
    mLimitPointBody = pointIsOnBody1 ? mBody[1] : mBody[0];
    mLimitPlaneBody = pointIsOnBody1 ? mBody[0] : mBody[1];
    Body* body = mLimitPointBody;
    if (body) {
        NxVec3 offset;
        sub(offset, point, body->mPose.translation);
        rotateTranspose(mLimitPoint, body->mPose.rotation, offset);
    } else {
        set(mLimitPoint, point);
    }
    Joint::purgeLimitPlanes();
}

bool Joint::getLimitPoint(NxVec3& point)
{
    Body* body = mLimitPointBody;
    if (body) {
        NxVec3 world;
        NxVec3 rotated = nxMatTimes(body->mPose.rotation, mLimitPoint);
        add(world, rotated, body->mPose.translation);
        point = world;
    } else {
        point = mLimitPoint;
    }
    return !(mFlags & 2);
}

bool Joint::addLimitPlane(const NxVec3& normal, NxVec3& pointInPlane)
{
    sJointLimitPlane* plane = new (0x17) sJointLimitPlane;
    updateFrames(this);
    Body* body = mLimitPlaneBody;
    if (body) {
        rotateTranspose(plane->normal, body->mPose.rotation, normal);
    } else {
        plane->normal = normal;
    }
    f32 length = PxFastSqrt(plane->normal.x * plane->normal.x + plane->normal.y * plane->normal.y +
                             plane->normal.z * plane->normal.z);
    if (length) {
        f32 scale = 1.0f / length;
        plane->normal.x *= scale;
        plane->normal.y *= scale;
        plane->normal.z *= scale;
    }
    NxVec3 local;
    body = mLimitPlaneBody;
    if (body) {
        NxVec3 offset;
        sub(offset, pointInPlane, body->mPose.translation);
        rotateTranspose(local, body->mPose.rotation, offset);
    } else {
        local = pointInPlane;
    }
    plane->d = -1.0f * nxDot(plane->normal, local);
    plane->next = mLimitPlanes;
    mLimitPlanes = plane;
    return true;
}

void Joint::resetLimitPlaneIterator()
{
    sLimitPlaneIterator = mLimitPlanes;
}

bool Joint::hasMoreLimitPlanes()
{
    return sLimitPlaneIterator != 0;
}

bool Joint::getNextLimitPlane(NxVec3& normal, f32& d)
{
    updateFrames(this);
    if (!sLimitPlaneIterator) {
        PxReportError(2, "Joint.cpp", 555, 0, "Joint::getNextLimitPlane: you didn't call resetLimitPlaneIterator first!");
        return false;
    }
    NxVec3 point;
    getLimitPoint(point);
    bool restitution = jointLimitPlaneDistance(this, sLimitPlaneIterator, point, normal, d) > 0.0f;
    sLimitPlaneIterator = sLimitPlaneIterator->next;
    return restitution;
}

void Joint::applyImpulse(NxVec3& vector, f32 a, f32 b)
{
    NxVec3 scaled;
    assign(scaled, vector.x * (a / b), vector.y * (a / b), vector.z * (a / b));
    mImpulseAccumulator.x += scaled.x;
    mImpulseAccumulator.y += scaled.y;
    mImpulseAccumulator.z += scaled.z;
}

void Joint::purgeLimitPlanes()
{
    while (mLimitPlanes) {
        sJointLimitPlane* plane = mLimitPlanes;
        mLimitPlanes = plane->next;
        if (plane) {
            gPxAllocator->free(plane);
        }
    }
    sLimitPlaneIterator = 0;
}

// the plane in world space (into normal / d) and the point's distance to it.
extern "C" f32 jointLimitPlaneDistance(Joint* joint, sJointLimitPlane* plane, NxVec3& point, NxVec3& normal, f32& d)
{
    updateFrames(joint);
    if (joint->mLimitPlaneBody) {
        joint->mLimitPlaneBody->mPose.rotation.multiply(plane->normal, normal);
        d = plane->d - nxDot(normal, joint->mLimitPlaneBody->mPose.translation);
    } else {
        normal = plane->normal;
        d = plane->d;
    }
    return d + nxDot(normal, point);
}

void Joint::processToAxisConstraints(void* rows, f32 dt)
{
    if (bodiesFixed(this) || jointIsBroken(this)) {
        return;
    }
    enterSimulating(this);
    processLimitsToAxisConstraints(rows, dt);
    processToAxisConstraints(rows, dt);
}

// one row per limit plane the limit point is behind.
void Joint::processLimitsToAxisConstraints(void* container, f32 dt)
{
    sAxisConstraintRow* row;
    sJointLimitPlane* plane;
    sAxisConstraintRowPool* rows = (sAxisConstraintRowPool*)container;
    mImpulseAccumulator.x = mImpulseAccumulator.y = mImpulseAccumulator.z = 0.0f;
    plane = mLimitPlanes;
    NxVec3 point;
    getLimitPoint(point);
    for (; plane; plane = plane->next) {
        NxVec3 normal;
        f32 d;
        f32 distance = jointLimitPlaneDistance(this, plane, point, normal, d);
        if (distance < 0.0f) {
            Body* body0 = mLimitPointBody;
            NxVec3 arm0;
            arm0 = point;
            if (body0) {
                sub(arm0, point, body0->mPose.translation);
            }
            Body* body1 = mLimitPlaneBody;
            NxVec3 arm1;
            arm1 = point;
            if (body1) {
                sub(arm1, point, body1->mPose.translation);
            }
            f32 bias = (distance + gPhysicsParameterValues[1]) / dt;
            sJointSolverBody* solver1 = body1 ? (sJointSolverBody*)body1->mpSolverBody : 0;
            sJointSolverBody* solver0 = body0 ? (sJointSolverBody*)body0->mpSolverBody : 0;
            row = jointAddRow(this, rows);
            axisConstraintInit(row, 0, solver0, solver1, &arm0, &arm1, &normal, this, bias, 3.402823466e+38f);
        }
    }
}

void Joint::notifyMaxForceExceeded(void* row, f32 impulse)
{
    if (((sAxisConstraintRow*)row)->mBreakExempt) {
        return;
    }
    if (jointIsBroken(this)) {
        return;
    }
    JOINT_SET_STATE(mFlags, JOINT_BROKEN);
    disableAxCons__5JointFv(this);
    sceneQueueEvent(mScene, new (0x1B) sJointBreakRecord(*this, impulse));
}

void Joint::projectPose(void*)
{
}

// marks this joint's rows
extern "C" void disableAxCons__5JointFv(Joint* joint)
{
    u32 end = joint->mFirstRow + joint->mRowCount;
    for (u32 i = joint->mFirstRow; i < end; i++) {
        ((sAxisConstraintRowPool*)joint->mpRows)->rows[i].mDisabled = 1;
    }
}

// appends a row to the container and counts it as this joint's
extern "C" sAxisConstraintRow* jointAddRow(Joint* joint, sAxisConstraintRowPool* rows)
{
    if (rows->count >= rows->capacity) {
        rows->capacity = rows->capacity ? rows->capacity * 2 : 4;
        sAxisConstraintRow* grown = rows->allocator->allocate(rows->capacity);
        if (rows->count) {
            memcpy(grown, rows->rows, rows->count * sizeof(sAxisConstraintRow));
        }
        if (rows->rows) {
            rows->allocator->release(rows->rows);
        }
        rows->rows = grown;
    }
    sAxisConstraintRow* row = &rows->rows[rows->count];
    row->mBody1 = row->mBody0 = rows->mpDefaultBody;
    row->mAngular0Response = nxMatTimes(row->mBody0->mInvInertia, row->mAngular0);
    row->mAngular1Response = nxMatTimes(row->mBody1->mInvInertia, row->mAngular1);
    rows->count++;
    u32 index = rows->count - 1;
    joint->mpRows = rows;
    if (joint->mRowCount == 0) {
        joint->mFirstRow = index;
        joint->mRowCount = 1;
    } else {
        joint->mRowCount++;
    }
    return &rows->rows[index];
}

NxVec3 Joint::getFrameP(unsigned int i)
{
    return mGlobalFrameP[i];
}

NxQuat Joint::getFrameQ(unsigned int i)
{
    return mGlobalFrameQ[i];
}

// the frame origin; no new rotation, so only the origin in the body's space changes.
void Joint::setFrameP(unsigned int i, const NxVec3& p)
{
    mGlobalFrameP[i] = p;
    Body* body = mBody[i];
    NxVec3 local;
    mFrameP[i] = body ? multiplyByInverseRT(local, body->mCMassLocalPose, mGlobalFrameP[i]) : mGlobalFrameP[i];
}

void Joint::setFrameQ(unsigned int i, const NxQuat& q)
{
    mGlobalFrameQ[i] = q;
    jointUpdateFrame(this, i);
}

void Joint::setFrame(unsigned int i, const NxVec3& p, const NxQuat& q)
{
    mGlobalFrameP[i] = p;
    mGlobalFrameQ[i] = q;
    jointUpdateFrame(this, i);
}

void Joint::visualize()
{
}

extern "C" void* __vt__5Joint[] = {
    0, 0, 0, 0, (void*)solve__8SolvableFf, (void*)zeroBias__8SolvableFv, (void*)notifyMaxForceExceeded__5JointFPvf, (void*)applyImpulse__5JointFR6NxVec3ff, 0,
    0, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC20NvJointPrismaticDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointCylindricalDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointPointOnLineDesc,
    (void*)loadFromDesc__7NvJointFRC11NvJointDescRC23NvJointPointOnPlaneDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC16NvJointFixedDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC19NvJointRevoluteDesc,
    (void*)loadFromDesc__7NvJointFRC11NvJointDescRC21NvJointSphereicalDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC19NvJointDistanceDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC17NvJointPulleyDesc,
    (void*)loadFromDesc__7NvJointFRC11NvJointDescRC13NvJointD6Desc, 0, (void*)jointGetSceneViaNv, (void*)jointSetNpJointViaNv, (void*)jointGetNpJointViaNv,
    (void*)jointGetFramePViaNv, (void*)jointGetFrameQViaNv, (void*)jointSetFramePViaNv, (void*)jointSetFrameQViaNv, (void*)jointSetFrameViaNv,
    (void*)jointGetBreakForceViaNv, (void*)jointSetBreakForceViaNv, (void*)jointBreakViaNv, (void*)jointGetStateViaNv, (void*)constraintGetBodyFromNvJoint,
    (void*)jointGetTypeViaNv, (void*)jointSetPublicFlagsViaNv, (void*)jointGetPublicFlagsViaNv, (void*)jointSetProjectionModeViaNv, (void*)jointGetProjectionModeViaNv,
    (void*)jointGetNextInSceneViaNv, (void*)jointSetLimitPointViaNv, (void*)jointGetLimitPointViaNv, (void*)jointAddLimitPlaneViaNv, (void*)jointPurgeLimitPlanesViaNv,
    (void*)jointResetLimitPlaneIteratorViaNv, (void*)jointHasMoreLimitPlanesViaNv, (void*)jointGetNextLimitPlaneViaNv, (void*)jointSetMaxDistanceViaNv, (void*)jointSetMinDistanceViaNv,
    (void*)jointSetDistanceFlagsViaNv, (void*)jointGetMaxDistanceViaNv, (void*)jointGetMinDistanceViaNv, (void*)jointGetDistanceFlagsViaNv, (void*)jointSetPulleyViaNv,
    (void*)jointSetTargetDistanceViaNv, (void*)jointSetStiffnessViaNv, (void*)jointSetRatioViaNv, (void*)jointGetPulleyViaNv, (void*)jointGetTargetDistanceViaNv,
    (void*)jointGetStiffnessViaNv, (void*)jointGetRatioViaNv, (void*)jointSetLimitsViaNv, (void*)jointGetLimitsViaNv, (void*)jointSetMotorViaNv,
    (void*)jointGetMotorViaNv, (void*)jointSetSpringViaNv, (void*)jointGetSpringViaNv, (void*)jointSetProjectionViaNv, (void*)jointGetProjectionViaNv,
    (void*)jointGetAngleExternalViaNv, (void*)jointSetSphereTwistLimitViaNv, (void*)jointGetSphereTwistLimitViaNv, (void*)jointSetSwingLimitViaNv, (void*)jointGetSwingLimitViaNv,
    (void*)jointSetFlagsViaNv, (void*)jointGetFlagsViaNv, (void*)jointSetTwistSpringViaNv, (void*)jointSetSwingSpringViaNv, (void*)jointSetJointSpringViaNv,
    (void*)jointGetTwistSpringViaNv, (void*)jointGetSwingSpringViaNv, (void*)jointGetJointSpringViaNv, (void*)jointSetSwingAxisViaNv, (void*)jointGetSwingAxisViaNv,
    (void*)jointSetProjectionDistanceViaNv, (void*)jointGetProjectionDistanceViaNv, (void*)jointGetLinMotionViaNv, (void*)jointGetAngMotionViaNv, (void*)jointGetLinearLimitViaNv,
    (void*)jointGetSwing1LimitViaNv, (void*)jointGetSwing2LimitViaNv, (void*)jointGetTwistLimitViaNv, (void*)jointGetLinDriveViaNv, (void*)jointGetSwingDriveViaNv,
    (void*)jointGetTwistDriveViaNv, (void*)jointGetSlerpDriveViaNv, (void*)jointGetDrivePQViaNv, (void*)jointGetDriveVelViaNv, (void*)jointGetProjectionParamsViaNv,
    (void*)jointSetDrivePViaNv, (void*)jointSetDriveQViaNv, (void*)jointSetDriveLinearVelocityViaNv, (void*)jointSetDriveAngularVelocityViaNv, (void*)jointGetGearRatioViaNv,
    (void*)getBody__10ConstraintFUi, (void*)visualize__5JointFv, (void*)getFrameP__5JointFUi,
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
    (void*)notifyMaxForceExceeded__5JointFPvf, (void*)__dt__5JointFv, (void*)processToAxisConstraints__5JointFPvf, (void*)processLimitsToAxisConstraints__5JointFPvf,
    (void*)projectPose__5JointFPv, (void*)jointComShiftUpdate, (void*)applyImpulse__5JointFR6NxVec3ff, (void*)breakJoint__5JointFv,
    (void*)setPublicFlags__5JointFUi, (void*)getPublicFlags__5JointCFv, (void*)getScene__5JointFv,
    (void*)setNpJoint__5JointFP7NpJoint, (void*)jointGetNpJoint, (void*)setProjectionMode__5JointF21NxJointProjectionMode,
    (void*)getProjectionMode__5JointFv,
};
