// FixedJoint.cpp: the fixed joint.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/JointRows.h"
#include "physx/NxMatInline.h"
#include "physx/NxVecInline.h"

// Joint's constructor: the cores' constructors call it, then store their three tables
extern "C" Joint* __ct__5JointFUlRC11NvJointDesc(void* self, u32 type, const NvJointDesc& desc);

struct sAxisConstraintRowPool;   // Joint.cpp
extern "C" sAxisConstraintRow* jointAddRow(Joint* joint, sAxisConstraintRowPool* rows);

// Joint's destructor: a derived destructor calls it with flag 0 (an explicit call passes -1)
extern "C" void* __dt__5JointFv(Joint* self, int flag);

extern "C" void getBreakForce__5JointCFRfRf(const Joint* self, f32& maxForce, f32& maxTorque); // Joint.cpp
extern "C" void solve__8SolvableFf(CompoundShapeCore*); // Articulation.cpp
extern "C" void zeroBias__8SolvableFv(CompoundShapeCore*); // Articulation.cpp
extern "C" Body* getBody__10ConstraintFUi(Joint* self, u32 i); // Articulation.cpp
extern "C" Body* constraintGetBodyFromNvJoint(u8* base, u32 i); // Articulation.cpp

// The fixed joint core: Joint's members, then body 1's pose in body 0's frame
struct sFixedJointCore : public Joint {
  NxVec3 mRelativePosition;
  NxQuat mRelativeRotation;
};

extern "C" const void* __vt__10FixedJoint[]; // the fixed core's three tables

extern NxVec3 gNxVec3Zero; // PhysicsSDK.cpp: the zero vector
extern NxVec3 gNxVec3AxisX; // and the x, y, z axes
extern NxVec3 gNxVec3AxisY;
extern NxVec3 gNxVec3AxisZ;

// this *= q (the SDK's operator*=)
inline void NxQuat::operator*=(const NxQuat& q)
{
    f32 xx[4]; // the working quaternion: four words, three used
    xx[0] = w * q.w - q.x * x - y * q.y - q.z * z;
    xx[1] = w * q.x + q.w * x + y * q.z - q.y * z;
    xx[2] = w * q.y + q.w * y + z * q.x - q.z * x;
    z = w * q.z + q.w * z + x * q.y - q.x * y;
    w = xx[0];
    x = xx[1];
    y = xx[2];
}
class Body;

// The joint classes' vtables and the joint cores' three-part tables, written out as data: the classes are not
// declared with their virtual functions, so the compiler does not emit them. The entries name the functions by
// their symbols.
extern "C" void addLimitPlane__5JointFRC6NxVec3R6NxVec3();
extern "C" void getFrameP__5JointFUi();
extern "C" void getFrameQ__5JointFUi();
extern "C" void getLimitPoint__5JointFR6NxVec3();
extern "C" void getNextLimitPlane__5JointFR6NxVec3Rf();
extern "C" void getProjectionMode__5JointFv();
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
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointPointOnLineDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC23NvJointPointOnPlaneDesc();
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
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC20NvJointPrismaticDesc();
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointCylindricalDesc();

extern "C" void setNpJoint__5JointFP7NpJoint(Joint* self, NpJoint* npJoint);
extern "C" NpJoint* jointGetNpJoint(Joint* self);
extern "C" void setPublicFlags__5JointFUi(Joint* self, u32 flags);
extern "C" u32 getPublicFlags__5JointCFv(const Joint* self);
extern "C" void setProjectionMode__5JointF21NxJointProjectionMode(Joint* self, int mode);
extern "C" NvJoint* getNextInScene__5JointFv(Joint* self);
extern "C" void jointSetMaxDistance(Joint* self, f32);
extern "C" void jointSetMinDistance(Joint* self, f32);
extern "C" void jointSetDistanceFlags(Joint* self, int);
extern "C" f32 jointGetMaxDistance(Joint* self);
extern "C" f32 jointGetMinDistance(Joint* self);
extern "C" int jointGetDistanceFlags(Joint* self);
extern "C" void jointSetPulley(Joint* self, int, NxVec3&);
extern "C" void jointSetTargetDistance(Joint* self, f32);
extern "C" void jointSetStiffness(Joint* self, f32);
extern "C" void jointSetRatio(Joint* self, f32);
extern "C" void jointGetPulley(NxVec3* result, Joint* self, int);
extern "C" f32 jointGetTargetDistance(Joint* self);
extern "C" f32 jointGetStiffness(Joint* self);
extern "C" f32 jointGetRatio(Joint* self);
extern "C" void jointSetLimits(Joint* self, const NxJointLimitPairDesc&);
extern "C" bool jointGetLimits(Joint* self, NxJointLimitPairDesc&);
extern "C" void jointSetMotor(Joint* self, const NxMotorDesc&);
extern "C" bool jointGetMotor(Joint* self, NxMotorDesc&);
extern "C" void jointSetSpring(Joint* self, NxSpringDesc&);
extern "C" bool jointGetSpring(Joint* self, NxSpringDesc&);
extern "C" void jointSetProjection(Joint* self, f32, f32);
extern "C" void jointGetProjection(Joint* self, f32&, f32&);
extern "C" f32 jointGetAngleExternal(Joint* self);
extern "C" void jointSetSphereTwistLimit(Joint* self, void*);
extern "C" void jointGetSphereTwistLimit(NvJointLimitPairDesc* result, Joint* self);
extern "C" void jointSetSwingLimit(Joint* self, NvJointLimitDesc&);
extern "C" void jointGetSwingLimit(NvJointLimitDesc* result, Joint* self);
extern "C" void jointSetFlags(Joint* self, int);
extern "C" int jointGetFlags(Joint* self);
extern "C" void jointSetTwistSpring(Joint* self, NvSpringDesc&);
extern "C" void jointSetSwingSpring(Joint* self, NvSpringDesc&);
extern "C" void jointSetJointSpring(Joint* self, NvSpringDesc&);
extern "C" void jointGetTwistSpring(NvSpringDesc* result, Joint* self);
extern "C" void jointGetSwingSpring(NvSpringDesc* result, Joint* self);
extern "C" void jointGetJointSpring(NvSpringDesc* result, Joint* self);
extern "C" void jointSetSwingAxis(Joint* self, NxVec3&);
extern "C" void jointGetSwingAxis(NxVec3* result, Joint* self);
extern "C" void jointSetProjectionDistance(Joint* self, f32);
extern "C" f32 jointGetProjectionDistance(Joint* self);
extern "C" int jointGetLinMotion(Joint* self, int);
extern "C" int jointGetAngMotion(Joint* self, int);
extern "C" NxJointLimitSoftDesc jointGetLinearLimit(Joint* self);
extern "C" NxJointLimitSoftDesc jointGetSwing1Limit(Joint* self);
extern "C" NxJointLimitSoftDesc jointGetSwing2Limit(Joint* self);
extern "C" NxJointLimitSoftPairDesc jointGetTwistLimit(Joint* self);
extern "C" NxJointDriveDesc jointGetLinDrive(Joint* self, int);
extern "C" NxJointDriveDesc jointGetSwingDrive(Joint* self);
extern "C" NxJointDriveDesc jointGetTwistDrive(Joint* self);
extern "C" NxJointDriveDesc jointGetSlerpDrive(Joint* self);
extern "C" void jointGetDrivePQ(Joint* self, NxVec3&, NxQuat&);
extern "C" void jointGetDriveVel(Joint* self, NxVec3&, NxVec3&);
extern "C" void jointGetProjectionParams(Joint* self, f32&, f32&);
extern "C" void jointSetDriveP(Joint* self, NxVec3&);
extern "C" void jointSetDriveQ(Joint* self, NxQuat&);
extern "C" void jointSetDriveLinearVelocity(Joint* self, NxVec3&);
extern "C" void jointSetDriveAngularVelocity(Joint* self, NxVec3&);
extern "C" f32 jointGetGearRatio(Joint* self);
extern "C" void jointSetGearRatio(Joint* self, f32);
extern "C" void jointSetProjectionParams(Joint* self, f32, f32);
extern "C" void jointSetDriveVel(Joint* self, NxVec3&, NxVec3&);
extern "C" void jointSetDrivePQ(Joint* self, NxVec3&, NxQuat&);
extern "C" void jointSetSlerpDrive(Joint* self, NxJointDriveDesc&);
extern "C" void jointSetTwistDrive(Joint* self, NxJointDriveDesc&);
extern "C" void jointSetSwingDrive(Joint* self, NxJointDriveDesc&);
extern "C" void jointSetLinDrive(Joint* self, int, NxJointDriveDesc&);
extern "C" void jointSetTwistLimit(Joint* self, void*);
extern "C" void jointSetSwing2Limit(Joint* self, void*);
extern "C" void jointSetSwing1Limit(Joint* self, void*);
extern "C" void jointSetLinearLimit(Joint* self, void*);
extern "C" void jointSetAngMotion(Joint* self, int, void*);
extern "C" void jointSetLinMotion(Joint* self, int, void*);
extern "C" f32 jointGetGearRatioViaNv(u8* base);
extern "C" void jointSetDriveAngularVelocityViaNv(u8* base, NxVec3& a0);
extern "C" void jointSetDriveLinearVelocityViaNv(u8* base, NxVec3& a0);
extern "C" void jointSetDriveQViaNv(u8* base, NxQuat& a0);
extern "C" void jointSetDrivePViaNv(u8* base, NxVec3& a0);
extern "C" void jointGetProjectionParamsViaNv(u8* base, f32& a0, f32& a1);
extern "C" void jointGetDriveVelViaNv(u8* base, NxVec3& a0, NxVec3& a1);
extern "C" void jointGetDrivePQViaNv(u8* base, NxVec3& a0, NxQuat& a1);
extern "C" NxJointDriveDesc jointGetSlerpDriveViaNv(u8* base);
extern "C" NxJointDriveDesc jointGetTwistDriveViaNv(u8* base);
extern "C" NxJointDriveDesc jointGetSwingDriveViaNv(u8* base);
extern "C" NxJointDriveDesc jointGetLinDriveViaNv(u8* base, int a0);
extern "C" NxJointLimitSoftPairDesc jointGetTwistLimitViaNv(u8* base);
extern "C" NxJointLimitSoftDesc jointGetSwing2LimitViaNv(u8* base);
extern "C" NxJointLimitSoftDesc jointGetSwing1LimitViaNv(u8* base);
extern "C" NxJointLimitSoftDesc jointGetLinearLimitViaNv(u8* base);
extern "C" int jointGetAngMotionViaNv(u8* base, int a0);
extern "C" int jointGetLinMotionViaNv(u8* base, int a0);
extern "C" f32 jointGetProjectionDistanceViaNv(u8* base);
extern "C" void jointSetProjectionDistanceViaNv(u8* base, f32 a0);
extern "C" void jointGetSwingAxisViaNv(NxVec3* result, u8* base);
extern "C" void jointSetSwingAxisViaNv(u8* base, NxVec3& a0);
extern "C" void jointGetJointSpringViaNv(NvSpringDesc* result, u8* base);
extern "C" void jointGetSwingSpringViaNv(NvSpringDesc* result, u8* base);
extern "C" void jointGetTwistSpringViaNv(NvSpringDesc* result, u8* base);
extern "C" void jointSetJointSpringViaNv(u8* base, NvSpringDesc& a0);
extern "C" void jointSetSwingSpringViaNv(u8* base, NvSpringDesc& a0);
extern "C" void jointSetTwistSpringViaNv(u8* base, NvSpringDesc& a0);
extern "C" int jointGetFlagsViaNv(u8* base);
extern "C" void jointSetFlagsViaNv(u8* base, int a0);
extern "C" void jointGetSwingLimitViaNv(NvJointLimitDesc* result, u8* base);
extern "C" void jointSetSwingLimitViaNv(u8* base, NvJointLimitDesc& a0);
extern "C" void jointGetSphereTwistLimitViaNv(NvJointLimitPairDesc* result, u8* base);
extern "C" void jointSetSphereTwistLimitViaNv(u8* base, void* a0);
extern "C" f32 jointGetAngleExternalViaNv(u8* base);
extern "C" void jointGetProjectionViaNv(u8* base, f32& a0, f32& a1);
extern "C" void jointSetProjectionViaNv(u8* base, f32 a0, f32 a1);
extern "C" bool jointGetSpringViaNv(u8* base, NxSpringDesc& a0);
extern "C" void jointSetSpringViaNv(u8* base, NxSpringDesc& a0);
extern "C" bool jointGetMotorViaNv(u8* base, NxMotorDesc& a0);
extern "C" void jointSetMotorViaNv(u8* base, const NxMotorDesc& a0);
extern "C" bool jointGetLimitsViaNv(u8* base, NxJointLimitPairDesc& a0);
extern "C" void jointSetLimitsViaNv(u8* base, const NxJointLimitPairDesc& a0);
extern "C" f32 jointGetRatioViaNv(u8* base);
extern "C" f32 jointGetStiffnessViaNv(u8* base);
extern "C" f32 jointGetTargetDistanceViaNv(u8* base);
extern "C" void jointGetPulleyViaNv(NxVec3* result, u8* base, int a0);
extern "C" void jointSetRatioViaNv(u8* base, f32 a0);
extern "C" void jointSetStiffnessViaNv(u8* base, f32 a0);
extern "C" void jointSetTargetDistanceViaNv(u8* base, f32 a0);
extern "C" void jointSetPulleyViaNv(u8* base, int a0, NxVec3& a1);
extern "C" int jointGetDistanceFlagsViaNv(u8* base);
extern "C" f32 jointGetMinDistanceViaNv(u8* base);
extern "C" f32 jointGetMaxDistanceViaNv(u8* base);
extern "C" void jointSetDistanceFlagsViaNv(u8* base, int a0);
extern "C" void jointSetMinDistanceViaNv(u8* base, f32 a0);
extern "C" void jointSetMaxDistanceViaNv(u8* base, f32 a0);
extern "C" bool jointGetNextLimitPlaneViaNv(u8* base, NxVec3& a0, f32& a1);
extern "C" bool jointHasMoreLimitPlanesViaNv(u8* base);
extern "C" void jointResetLimitPlaneIteratorViaNv(u8* base);
extern "C" void jointPurgeLimitPlanesViaNv(u8* base);
extern "C" bool jointAddLimitPlaneViaNv(u8* base, NxVec3& a0, NxVec3& a1);
extern "C" bool jointGetLimitPointViaNv(u8* base, NxVec3& a0);
extern "C" void jointSetLimitPointViaNv(u8* base, NxVec3& a0, int a1);
extern "C" NvJoint* jointGetNextInSceneViaNv(u8* base);
extern "C" int jointGetProjectionModeViaNv(u8* base);
extern "C" void jointSetProjectionModeViaNv(u8* base, int a0);
extern "C" u32 jointGetPublicFlagsViaNv(u8* base);
extern "C" void jointSetPublicFlagsViaNv(u8* base, u32 a0);
extern "C" int jointGetTypeViaNv(u8* base);
extern "C" int jointGetStateViaNv(u8* base);
extern "C" void jointBreakViaNv(u8* base);
extern "C" void jointSetBreakForceViaNv(u8* base, f32 a0, f32 a1);
extern "C" void jointGetBreakForceViaNv(u8* base, f32& a0, f32& a1);
extern "C" void jointSetFrameViaNv(u8* base, unsigned int a0, const NxVec3& a1, const NxQuat& a2);
extern "C" void jointSetFrameQViaNv(u8* base, unsigned int a0, const NxQuat& a1);
extern "C" void jointSetFramePViaNv(u8* base, unsigned int a0, const NxVec3& a1);
extern "C" NxQuat jointGetFrameQViaNv(u8* base, unsigned int a0);
extern "C" NxVec3 jointGetFramePViaNv(u8* base, unsigned int a0);
extern "C" NpJoint* jointGetNpJointViaNv(u8* base);
extern "C" void jointSetNpJointViaNv(u8* base, NpJoint* a0);
extern "C" Scene* jointGetSceneViaNv(u8* base);

// the fixed joint core's constructor: Joint's (type 0x200), the three table pointers, then comShiftUpdate
extern "C" Joint* __ct__10FixedJointFRC11NvJointDescRC16NvJointFixedDesc(void* self, const NvJointDesc& desc,
                                                                        const void* kindDesc)
{
    __ct__5JointFUlRC11NvJointDesc(self, 0x200, desc);
    ((const void**)self)[2] = __vt__10FixedJoint;
    ((const void**)self)[0] = &__vt__10FixedJoint[2];
    ((const void**)self)[1] = &__vt__10FixedJoint[8];
    ((Joint*)self)->comShiftUpdate();
    return (Joint*)self;
}

// Joint's description, then the fixed joint's comShiftUpdate
extern "C" void loadFromDesc__10FixedJointFRC11NvJointDescRC16NvJointFixedDesc(Joint* self, const NvJointDesc& desc)
{
    self->Joint::loadFromDesc(desc);
    self->comShiftUpdate();
}

// the fixed joint's deleting destructor (Joint's, then the SDK allocator's free under the flag)
extern "C" Joint* __dt__10FixedJointFv(Joint* self, int flag)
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
extern "C" void fixedJointRelease(Joint* joint)
{
    delete joint;
}

// body 1's position and rotation in body 0's frame (a missing body at the origin)
extern "C" void comShiftUpdate__10FixedJointFv(sFixedJointCore* self)
{
    Body* body0 = self->mBody[0];
    NxVec3 d;
    if (!body0) {
        d = self->mBody[1]->mPose.translation;
    } else if (!self->mBody[1]) {
        f32 z = -body0->mPose.translation.z;
        f32 y = -body0->mPose.translation.y;
        f32 x = -body0->mPose.translation.x;
        d = NxVec3(x, y, z);
    } else {
        d = nxVecMinus(self->mBody[1]->mPose.translation, body0->mPose.translation);
    }
    if (body0) {
        body0->mPose.rotation.multiplyByTranspose(d, self->mRelativePosition);
    } else {
        self->mRelativePosition = d;
    }
    if (self->mBody[0]) {
        self->mRelativeRotation = *getPoseQuat__4BodyCFv(self->mBody[0]);
    } else {
        zero__6NxQuatFv(&self->mRelativeRotation);
    }
    nxQuatConjugate(self->mRelativeRotation);
    if (self->mBody[1]) {
        self->mRelativeRotation *= *getPoseQuat__4BodyCFv(self->mBody[1]);
    }
    nxQuatConjugate(self->mRelativeRotation);
}

// the rows: body 1's position in body 0's frame held by a row along each axis
// (type 1, the error over dt), the relative rotation's error (its vector part in world space, twice, over -dt) by an
// angular row per axis (type 3)
extern "C" void processToAxisConstraints__10FixedJointFR18AxisConstraintPoolf(sFixedJointCore* self, sAxisConstraintRowPool* rows, f32 dt)
{
    sJointSolverBody* solver0 = self->mBody[0] ? bodyGetSolverBody(self->mBody[0]) : 0;
    sJointSolverBody* solver1 = self->mBody[1] ? bodyGetSolverBody(self->mBody[1]) : 0;
    NxVec3 arm;
    if (self->mBody[0]) {
        bodyLocalToWorldVector(self->mBody[0], self->mRelativePosition, &arm);
    } else {
        arm = self->mRelativePosition;
    }
    NxVec3 error;
    constraintGetRotatedPointsDistance(self, &arm, &gNxVec3Zero, &error);
    f32 x = error.x / dt;
    f32 y = error.y / dt;
    f32 z = error.z / dt;
    axisConstraintInit(jointAddRow(self, rows), 1, solver0, solver1, &arm, &gNxVec3Zero, &gNxVec3AxisX, self, x,
                self->mMaxForce);
    axisConstraintInit(jointAddRow(self, rows), 1, solver0, solver1, &arm, &gNxVec3Zero, &gNxVec3AxisY, self, y,
                self->mMaxForce);
    axisConstraintInit(jointAddRow(self, rows), 1, solver0, solver1, &arm, &gNxVec3Zero, &gNxVec3AxisZ, self, z,
                self->mMaxForce);
    NxQuat q;
    if (self->mBody[0]) {
        __as__6NxQuatFRC6NxQuat((NxJointLimitSoftDesc*)&q, (const NxJointLimitSoftDesc*)getPoseQuat__4BodyCFv(self->mBody[0]));
    } else {
        zero__6NxQuatFv(&q);
    }
    q.conjugate();
    if (self->mBody[1]) {
        q *= *getPoseQuat__4BodyCFv(self->mBody[1]);
    }
    q *= self->mRelativeRotation;
    if (q.w < 0.0f) {
        q *= -1.0f;
    }
    NxVec3 v;
    if (self->mBody[0]) {
        bodyLocalToWorldVector(self->mBody[0], NxVec3(q.x, q.y, q.z), &v);
    } else {
        v = NxVec3(q.x, q.y, q.z);
    }
    f32 a = 2.0f * v.x / -dt;
    f32 b = 2.0f * v.y / -dt;
    f32 c = 2.0f * v.z / -dt;
    init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3ffR8Solvable(jointAddRow(self, rows), 3, solver0, solver1, &gNxVec3AxisX, self, a, self->mMaxTorque);
    init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3ffR8Solvable(jointAddRow(self, rows), 3, solver0, solver1, &gNxVec3AxisY, self, b, self->mMaxTorque);
    init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3ffR8Solvable(jointAddRow(self, rows), 3, solver0, solver1, &gNxVec3AxisZ, self, c, self->mMaxTorque);
}

extern "C" void visualize__10FixedJointFRQ212NxFoundation15DebugRenderable() {}

// the Np fixed joint's thunks (this - 4)
extern "C" void fixedJointReleaseViaNv(u8* base)
{
    fixedJointRelease((Joint*)(base - 4));
}

extern "C" void fixedJointLoadFromDescViaNv(u8* base, const NvJointDesc& desc)
{
    loadFromDesc__10FixedJointFRC11NvJointDescRC16NvJointFixedDesc((Joint*)(base - 4), desc);
}

// the fixed joint's tables
extern "C" const void* __vt__10FixedJoint[] = {
    0, 0, 0, 0, (void*)solve__8SolvableFf, (void*)zeroBias__8SolvableFv, (void*)notifyMaxForceExceeded__5JointFPvf, (void*)applyImpulse__5JointFR6NxVec3ff, 0,
    0, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC20NvJointPrismaticDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointCylindricalDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointPointOnLineDesc,
    (void*)loadFromDesc__7NvJointFRC11NvJointDescRC23NvJointPointOnPlaneDesc, (void*)fixedJointLoadFromDescViaNv, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC19NvJointRevoluteDesc,
    (void*)loadFromDesc__7NvJointFRC11NvJointDescRC21NvJointSphereicalDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC19NvJointDistanceDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC17NvJointPulleyDesc,
    (void*)loadFromDesc__7NvJointFRC11NvJointDescRC13NvJointD6Desc, (void*)fixedJointReleaseViaNv, (void*)jointGetSceneViaNv, (void*)jointSetNpJointViaNv,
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
    (void*)jointGetGearRatioViaNv, (void*)getBody__10ConstraintFUi, (void*)visualize__10FixedJointFRQ212NxFoundation15DebugRenderable, (void*)getFrameP__5JointFUi,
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
    (void*)notifyMaxForceExceeded__5JointFPvf, (void*)__dt__10FixedJointFv, (void*)processToAxisConstraints__10FixedJointFR18AxisConstraintPoolf, (void*)processLimitsToAxisConstraints__5JointFPvf,
    (void*)projectPose__5JointFPv, (void*)comShiftUpdate__10FixedJointFv, (void*)applyImpulse__5JointFR6NxVec3ff, (void*)breakJoint__5JointFv,
    (void*)setPublicFlags__5JointFUi, (void*)getPublicFlags__5JointCFv, (void*)getScene__5JointFv,
    (void*)setNpJoint__5JointFP7NpJoint, (void*)jointGetNpJoint, (void*)setProjectionMode__5JointF21NxJointProjectionMode,
    (void*)getProjectionMode__5JointFv, (void*)fixedJointRelease,
    (void*)loadFromDesc__10FixedJointFRC11NvJointDescRC16NvJointFixedDesc,
};
