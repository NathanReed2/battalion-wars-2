// CylindricalJoint.cpp: the cylindrical joint and Joint's default slots and thunks the other joints'
// tables share.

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

extern "C" const void* __vt__16CylindricalJoint[]; // the cylindrical core's three tables

extern "C" void PxNormalToTangents(const NxVec3* normal, NxVec3* tangent0, NxVec3* tangent1); // Observable

extern "C" void getBreakForce__5JointCFRfRf(const Joint* self, f32& maxForce, f32& maxTorque); // Joint.cpp

// the Np interface's thunks into them (this - 4)

// Joint's own address (its NvJoint part follows: the Np interface's thunks)
static inline Joint* jointOf(u8* base)
{
    return (Joint*)(base - 4);
}
extern "C" void solve__8SolvableFf(CompoundShapeCore*); // Articulation.cpp
extern "C" void zeroBias__8SolvableFv(CompoundShapeCore*); // Articulation.cpp
extern "C" Body* getBody__10ConstraintFUi(Joint* self, u32 i); // Articulation.cpp
extern "C" Body* constraintGetBodyFromNvJoint(u8* base, u32 i); // Articulation.cpp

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
extern "C" void loadFromDesc__7NvJointFRC11NvJointDescRC20NvJointPrismaticDesc();

// the cylindrical joint core's constructor: Joint's (type 0x100), the three table pointers
extern "C" Joint* __ct__16CylindricalJointFRC11NvJointDescRC22NvJointCylindricalDesc(void* self, const NvJointDesc& desc,
                                                                                    const void* kindDesc)
{
    __ct__5JointFUlRC11NvJointDesc(self, 0x100, desc);
    ((const void**)self)[2] = __vt__16CylindricalJoint;
    ((const void**)self)[0] = &__vt__16CylindricalJoint[2];
    ((const void**)self)[1] = &__vt__16CylindricalJoint[8];
    return (Joint*)self;
}

// the cylindrical and the D6 joint's destructors (Joint's, then the allocator's free under the flag)
extern "C" CylindricalJoint* __dt__16CylindricalJointFv(CylindricalJoint* self, int flag)
{
    if (self) {
        __dt__5JointFv(self, 0);
        if (flag > 0) {
            gPxAllocator->free(self);
        }
    }
    return self;
}

// Joint's loadFromDesc
extern "C" void cylindricalJointLoadFromDesc(CylindricalJoint* self, const NvJointDesc& desc)
{
    self->Joint::loadFromDesc(desc);
}

// empty members (the D6 joint's too)
extern "C" void cylindricalJointOperatorJoint(CylindricalJoint*) {}

extern "C" void cylindricalJointGetJoint(CylindricalJoint*) {}

extern "C" void cylindricalJointIsCylindricalJoint(CylindricalJoint*) {}

// the cylindrical joint's rows: the axis (world space; with both bodies the
// normalised sum of the two) and its tangents; two points on it, each end's anchor brought onto the other's line
// (with both bodies: the two anchors' projections about their midpoint, at least one apart), and for each point two
// rows (type 1) along the tangents holding the anchors' offset (over dt) at zero
extern "C" void cylindricalJointAddRows(CylindricalJoint* self, sAxisConstraintRowPool* rows, f32 dt)
{
    NxVec3 arm0;
    NxVec3 arm1;
    NxVec3 tangent0;
    NxVec3 tangent1;
    NxVec3 axis;
    NxVec3 axis0;
    NxVec3 axis1;
    NxVec3 anchor0;
    NxVec3 anchor1;
    NxVec3 point0;
    NxVec3 point1;
    sJointSolverBody* solver0 = self->mBody[0] ? bodyGetSolverBody(self->mBody[0]) : 0;
    sJointSolverBody* solver1 = self->mBody[1] ? bodyGetSolverBody(self->mBody[1]) : 0;
    if (!self->mBody[0]) {
        axis = *jointGetFrameAxis(self, 0);
        PxNormalToTangents(&axis, &tangent0, &tangent1);
        bodyLocalToWorldPoint(self->mBody[1], *jointGetFrameOrigin(self, 1), &arm1);
        bodyLocalToWorldVector(self->mBody[1], *jointGetFrameAxis(self, 1), &axis1);
        axis1 += arm1;
        PxClosestPointOnLine(jointGetFrameAxis(self, 0), jointGetFrameOrigin(self, 0), &arm1, &arm0);
        arm1 -= *bodyGetPosition(self->mBody[1]);
    } else if (!self->mBody[1]) {
        axis = *jointGetFrameAxis(self, 1);
        PxNormalToTangents(&axis, &tangent0, &tangent1);
        bodyLocalToWorldPoint(self->mBody[0], *jointGetFrameOrigin(self, 0), &arm0);
        bodyLocalToWorldVector(self->mBody[0], *jointGetFrameAxis(self, 0), &axis0);
        axis0 += arm0;
        PxClosestPointOnLine(jointGetFrameAxis(self, 1), jointGetFrameOrigin(self, 1), &arm0, &arm1);
        arm0 -= *bodyGetPosition(self->mBody[0]);
    } else {
        bodyLocalToWorldVector(self->mBody[0], *jointGetFrameAxis(self, 0), &axis0);
        bodyLocalToWorldVector(self->mBody[1], *jointGetFrameAxis(self, 1), &axis1);
        axis = axis0 + axis1;
        axis.normalize();
        PxNormalToTangents(&axis, &tangent0, &tangent1);
        bodyLocalToWorldPoint(self->mBody[0], *jointGetFrameOrigin(self, 0), &anchor0);
        bodyLocalToWorldPoint(self->mBody[1], *jointGetFrameOrigin(self, 1), &anchor1);
        NxVec3 mid = (anchor0 + anchor1) * 0.5f;
        f32 t0 = axis.dot(anchor0 - mid);
        f32 t1 = axis.dot(anchor1 - mid);
        if (-1.0f < t0 - t1 && t0 - t1 - 1.0f < 0.0f) {
            t1 = 1.0f + t0;
        }
        point0 = axis * t0 + mid;
        point1 = axis * t1 + mid;
        PxClosestPointOnLine(&axis0, &anchor0, &point0, &arm0);
        PxClosestPointOnLine(&axis1, &anchor1, &point0, &arm1);
        arm0 -= *bodyGetPosition(self->mBody[0]);
        arm1 -= *bodyGetPosition(self->mBody[1]);
    }
    NxVec3 error;
    constraintGetRotatedPointsDistance(self, &arm0, &arm1, &error);
    f32 invDt = 1.0f / dt;
    f32 error0 = invDt * error.dot(tangent0);
    f32 error1 = invDt * error.dot(tangent1);
    axisConstraintInit(jointAddRow(self, rows), 1, solver0, solver1, &arm0, &arm1, &tangent0, self, error0, self->mMaxForce);
    axisConstraintInit(jointAddRow(self, rows), 1, solver0, solver1, &arm0, &arm1, &tangent1, self, error1, self->mMaxForce);
    if (!self->mBody[0]) {
        PxClosestPointOnLine(jointGetFrameAxis(self, 0), jointGetFrameOrigin(self, 0), &axis1, &arm0);
        arm1 = axis1 - *bodyGetPosition(self->mBody[1]);
    } else if (!self->mBody[1]) {
        PxClosestPointOnLine(jointGetFrameAxis(self, 1), jointGetFrameOrigin(self, 1), &axis0, &arm1);
        arm0 = axis0 - *bodyGetPosition(self->mBody[0]);
    } else {
        PxClosestPointOnLine(&axis0, &anchor0, &point1, &arm0);
        PxClosestPointOnLine(&axis1, &anchor1, &point1, &arm1);
        arm0 -= *bodyGetPosition(self->mBody[0]);
        arm1 -= *bodyGetPosition(self->mBody[1]);
    }
    constraintGetRotatedPointsDistance(self, &arm0, &arm1, &error);
    error0 = invDt * error.dot(tangent0);
    error1 = invDt * error.dot(tangent1);
    axisConstraintInit(jointAddRow(self, rows), 1, solver0, solver1, &arm0, &arm1, &tangent0, self, error0, self->mMaxForce);
    axisConstraintInit(jointAddRow(self, rows), 1, solver0, solver1, &arm0, &arm1, &tangent1, self, error1, self->mMaxForce);
}

extern "C" void cylindricalJointVisualize(CylindricalJoint*) {}

// released through the virtual destructor (the D6 joint's too)
extern "C" void cylindricalJointRelease(Joint* joint)
{
    delete joint;
}

// Joint's Np-joint, public flags, projection mode and scene list
extern "C" void setNpJoint__5JointFP7NpJoint(Joint* self, NpJoint* npJoint)
{
    self->mNpJoint = npJoint;
}

extern "C" NpJoint* jointGetNpJoint(Joint* self)
{
    return self->mNpJoint;
}

extern "C" void setPublicFlags__5JointFUi(Joint* self, u32 flags)
{
    if (flags & 1) {
        self->mFlags |= 0x100;
    } else {
        self->mFlags &= ~0x100;
    }
    if (flags & 2) {
        self->mFlags |= 0x200;
    } else {
        self->mFlags &= ~0x200;
    }
}

extern "C" u32 getPublicFlags__5JointCFv(const Joint* self)
{
    u32 flags = 0;
    if (self->mFlags & 0x100) {
        flags |= 1;
    } else {
        flags &= ~1;
    }
    if (self->mFlags & 0x200) {
        flags |= 2;
    } else {
        flags &= ~2;
    }
    return flags;
}

extern "C" void setProjectionMode__5JointF21NxJointProjectionMode(Joint* self, int mode)
{
    self->mProjectionMode = mode;
}

extern "C" NvJoint* getNextInScene__5JointFv(Joint* self)
{
    return (Joint*)self->mpNextInScene;
}

// Joint's default members: empty versions of the Np interface's joint-kind members, which each joint
// kind's table overrides
extern "C" void jointSetMaxDistance(Joint* self, f32) {}

extern "C" void jointSetMinDistance(Joint* self, f32) {}

extern "C" void jointSetDistanceFlags(Joint* self, int) {}

extern "C" f32 jointGetMaxDistance(Joint* self)
{
    return 0.0f;
}

extern "C" f32 jointGetMinDistance(Joint* self)
{
    return 0.0f;
}

extern "C" int jointGetDistanceFlags(Joint* self)
{
    return 0;
}

extern "C" void jointSetPulley(Joint* self, int, NxVec3&) {}

extern "C" void jointSetTargetDistance(Joint* self, f32) {}

extern "C" void jointSetStiffness(Joint* self, f32) {}

extern "C" void jointSetRatio(Joint* self, f32) {}

extern "C" void jointGetPulley(NxVec3* result, Joint* self, int) {}

extern "C" f32 jointGetTargetDistance(Joint* self)
{
    return 0.0f;
}

extern "C" f32 jointGetStiffness(Joint* self)
{
    return 0.0f;
}

extern "C" f32 jointGetRatio(Joint* self)
{
    return 0.0f;
}

extern "C" void jointSetLimits(Joint* self, const NxJointLimitPairDesc&) {}

extern "C" bool jointGetLimits(Joint* self, NxJointLimitPairDesc&)
{
    return false;
}

extern "C" void jointSetMotor(Joint* self, const NxMotorDesc&) {}

extern "C" bool jointGetMotor(Joint* self, NxMotorDesc&)
{
    return false;
}

extern "C" void jointSetSpring(Joint* self, NxSpringDesc&) {}

extern "C" bool jointGetSpring(Joint* self, NxSpringDesc&)
{
    return false;
}

extern "C" void jointSetProjection(Joint* self, f32, f32) {}

extern "C" void jointGetProjection(Joint* self, f32&, f32&) {}

extern "C" f32 jointGetAngleExternal(Joint* self)
{
    return 0.0f;
}

extern "C" void jointSetSphereTwistLimit(Joint* self, void*) {}

extern "C" void jointGetSphereTwistLimit(NvJointLimitPairDesc* result, Joint* self)
{
    result->lowValue = 0.0f;
    result->lowRestitution = 0.0f;
    result->lowHardness = 1.0f;
    result->highValue = 0.0f;
    result->highRestitution = 0.0f;
    result->highHardness = 1.0f;
}

extern "C" void jointSetSwingLimit(Joint* self, NvJointLimitDesc&) {}

extern "C" void jointGetSwingLimit(NvJointLimitDesc* result, Joint* self)
{
    result->value = 0.0f;
    result->restitution = 0.0f;
    result->hardness = 1.0f;
}

extern "C" void jointSetFlags(Joint* self, int) {}

extern "C" int jointGetFlags(Joint* self)
{
    return 0;
}

extern "C" void jointSetTwistSpring(Joint* self, NvSpringDesc&) {}

extern "C" void jointSetSwingSpring(Joint* self, NvSpringDesc&) {}

extern "C" void jointSetJointSpring(Joint* self, NvSpringDesc&) {}

extern "C" void jointGetTwistSpring(NvSpringDesc* result, Joint* self)
{
    result->spring = 0.0f;
    result->damper = 0.0f;
    result->targetValue = 0.0f;
}

extern "C" void jointGetSwingSpring(NvSpringDesc* result, Joint* self)
{
    result->spring = 0.0f;
    result->damper = 0.0f;
    result->targetValue = 0.0f;
}

extern "C" void jointGetJointSpring(NvSpringDesc* result, Joint* self)
{
    result->spring = 0.0f;
    result->damper = 0.0f;
    result->targetValue = 0.0f;
}

extern "C" void jointSetSwingAxis(Joint* self, NxVec3&) {}

extern "C" void jointGetSwingAxis(NxVec3* result, Joint* self) {}

extern "C" void jointSetProjectionDistance(Joint* self, f32) {}

extern "C" f32 jointGetProjectionDistance(Joint* self)
{
    return 0.0f;
}

extern "C" int jointGetLinMotion(Joint* self, int)
{
    return 0;
}

extern "C" int jointGetAngMotion(Joint* self, int)
{
    return 0;
}

extern "C" NxJointLimitSoftDesc jointGetLinearLimit(Joint* self)
{
    return NxJointLimitSoftDesc();
}

extern "C" NxJointLimitSoftDesc jointGetSwing1Limit(Joint* self)
{
    return NxJointLimitSoftDesc();
}

extern "C" NxJointLimitSoftDesc jointGetSwing2Limit(Joint* self)
{
    return NxJointLimitSoftDesc();
}

extern "C" NxJointLimitSoftPairDesc jointGetTwistLimit(Joint* self)
{
    return NxJointLimitSoftPairDesc();
}

extern "C" NxJointDriveDesc jointGetLinDrive(Joint* self, int)
{
    return NxJointDriveDesc();
}

extern "C" NxJointDriveDesc jointGetSwingDrive(Joint* self)
{
    return NxJointDriveDesc();
}

extern "C" NxJointDriveDesc jointGetTwistDrive(Joint* self)
{
    return NxJointDriveDesc();
}

extern "C" NxJointDriveDesc jointGetSlerpDrive(Joint* self)
{
    return NxJointDriveDesc();
}

extern "C" void jointGetDrivePQ(Joint* self, NxVec3&, NxQuat&) {}

extern "C" void jointGetDriveVel(Joint* self, NxVec3&, NxVec3&) {}

extern "C" void jointGetProjectionParams(Joint* self, f32&, f32&) {}

extern "C" void jointSetDriveP(Joint* self, NxVec3&) {}

extern "C" void jointSetDriveQ(Joint* self, NxQuat&) {}

extern "C" void jointSetDriveLinearVelocity(Joint* self, NxVec3&) {}

extern "C" void jointSetDriveAngularVelocity(Joint* self, NxVec3&) {}

extern "C" f32 jointGetGearRatio(Joint* self)
{
    return 0.0f;
}

extern "C" void jointComShiftUpdate(Joint* self) {}

extern "C" void jointSetGearRatio(Joint* self, f32) {}

extern "C" void jointSetProjectionParams(Joint* self, f32, f32) {}

extern "C" void jointSetDriveVel(Joint* self, NxVec3&, NxVec3&) {}

extern "C" void jointSetDrivePQ(Joint* self, NxVec3&, NxQuat&) {}

extern "C" void jointSetSlerpDrive(Joint* self, NxJointDriveDesc&) {}

extern "C" void jointSetTwistDrive(Joint* self, NxJointDriveDesc&) {}

extern "C" void jointSetSwingDrive(Joint* self, NxJointDriveDesc&) {}

extern "C" void jointSetLinDrive(Joint* self, int, NxJointDriveDesc&) {}

extern "C" void jointSetTwistLimit(Joint* self, void*) {}

extern "C" void jointSetSwing2Limit(Joint* self, void*) {}

extern "C" void jointSetSwing1Limit(Joint* self, void*) {}

extern "C" void jointSetLinearLimit(Joint* self, void*) {}

extern "C" void jointSetAngMotion(Joint* self, int, void*) {}

extern "C" void jointSetLinMotion(Joint* self, int, void*) {}

extern "C" f32 jointGetGearRatioViaNv(u8* base)
{
    return jointGetGearRatio(jointOf(base));
}

extern "C" void jointSetDriveAngularVelocityViaNv(u8* base, NxVec3& a0)
{
    jointSetDriveAngularVelocity(jointOf(base), a0);
}

extern "C" void jointSetDriveLinearVelocityViaNv(u8* base, NxVec3& a0)
{
    jointSetDriveLinearVelocity(jointOf(base), a0);
}

extern "C" void jointSetDriveQViaNv(u8* base, NxQuat& a0)
{
    jointSetDriveQ(jointOf(base), a0);
}

extern "C" void jointSetDrivePViaNv(u8* base, NxVec3& a0)
{
    jointSetDriveP(jointOf(base), a0);
}

extern "C" void jointGetProjectionParamsViaNv(u8* base, f32& a0, f32& a1)
{
    jointGetProjectionParams(jointOf(base), a0, a1);
}

extern "C" void jointGetDriveVelViaNv(u8* base, NxVec3& a0, NxVec3& a1)
{
    jointGetDriveVel(jointOf(base), a0, a1);
}

extern "C" void jointGetDrivePQViaNv(u8* base, NxVec3& a0, NxQuat& a1)
{
    jointGetDrivePQ(jointOf(base), a0, a1);
}

extern "C" NxJointDriveDesc jointGetSlerpDriveViaNv(u8* base)
{
    return jointGetSlerpDrive(jointOf(base));
}

extern "C" NxJointDriveDesc jointGetTwistDriveViaNv(u8* base)
{
    return jointGetTwistDrive(jointOf(base));
}

extern "C" NxJointDriveDesc jointGetSwingDriveViaNv(u8* base)
{
    return jointGetSwingDrive(jointOf(base));
}

extern "C" NxJointDriveDesc jointGetLinDriveViaNv(u8* base, int a0)
{
    return jointGetLinDrive(jointOf(base), a0);
}

extern "C" NxJointLimitSoftPairDesc jointGetTwistLimitViaNv(u8* base)
{
    return jointGetTwistLimit(jointOf(base));
}

extern "C" NxJointLimitSoftDesc jointGetSwing2LimitViaNv(u8* base)
{
    return jointGetSwing2Limit(jointOf(base));
}

extern "C" NxJointLimitSoftDesc jointGetSwing1LimitViaNv(u8* base)
{
    return jointGetSwing1Limit(jointOf(base));
}

extern "C" NxJointLimitSoftDesc jointGetLinearLimitViaNv(u8* base)
{
    return jointGetLinearLimit(jointOf(base));
}

extern "C" int jointGetAngMotionViaNv(u8* base, int a0)
{
    return jointGetAngMotion(jointOf(base), a0);
}

extern "C" int jointGetLinMotionViaNv(u8* base, int a0)
{
    return jointGetLinMotion(jointOf(base), a0);
}

extern "C" f32 jointGetProjectionDistanceViaNv(u8* base)
{
    return jointGetProjectionDistance(jointOf(base));
}

extern "C" void jointSetProjectionDistanceViaNv(u8* base, f32 a0)
{
    jointSetProjectionDistance(jointOf(base), a0);
}

extern "C" void jointGetSwingAxisViaNv(NxVec3* result, u8* base)
{
    jointGetSwingAxis(result, jointOf(base));
}

extern "C" void jointSetSwingAxisViaNv(u8* base, NxVec3& a0)
{
    jointSetSwingAxis(jointOf(base), a0);
}

extern "C" void jointGetJointSpringViaNv(NvSpringDesc* result, u8* base)
{
    jointGetJointSpring(result, jointOf(base));
}

extern "C" void jointGetSwingSpringViaNv(NvSpringDesc* result, u8* base)
{
    jointGetSwingSpring(result, jointOf(base));
}

extern "C" void jointGetTwistSpringViaNv(NvSpringDesc* result, u8* base)
{
    jointGetTwistSpring(result, jointOf(base));
}

extern "C" void jointSetJointSpringViaNv(u8* base, NvSpringDesc& a0)
{
    jointSetJointSpring(jointOf(base), a0);
}

extern "C" void jointSetSwingSpringViaNv(u8* base, NvSpringDesc& a0)
{
    jointSetSwingSpring(jointOf(base), a0);
}

extern "C" void jointSetTwistSpringViaNv(u8* base, NvSpringDesc& a0)
{
    jointSetTwistSpring(jointOf(base), a0);
}

extern "C" int jointGetFlagsViaNv(u8* base)
{
    return jointGetFlags(jointOf(base));
}

extern "C" void jointSetFlagsViaNv(u8* base, int a0)
{
    jointSetFlags(jointOf(base), a0);
}

extern "C" void jointGetSwingLimitViaNv(NvJointLimitDesc* result, u8* base)
{
    jointGetSwingLimit(result, jointOf(base));
}

extern "C" void jointSetSwingLimitViaNv(u8* base, NvJointLimitDesc& a0)
{
    jointSetSwingLimit(jointOf(base), a0);
}

extern "C" void jointGetSphereTwistLimitViaNv(NvJointLimitPairDesc* result, u8* base)
{
    jointGetSphereTwistLimit(result, jointOf(base));
}

extern "C" void jointSetSphereTwistLimitViaNv(u8* base, void* a0)
{
    jointSetSphereTwistLimit(jointOf(base), a0);
}

extern "C" f32 jointGetAngleExternalViaNv(u8* base)
{
    return jointGetAngleExternal(jointOf(base));
}

extern "C" void jointGetProjectionViaNv(u8* base, f32& a0, f32& a1)
{
    jointGetProjection(jointOf(base), a0, a1);
}

extern "C" void jointSetProjectionViaNv(u8* base, f32 a0, f32 a1)
{
    jointSetProjection(jointOf(base), a0, a1);
}

extern "C" bool jointGetSpringViaNv(u8* base, NxSpringDesc& a0)
{
    return jointGetSpring(jointOf(base), a0);
}

extern "C" void jointSetSpringViaNv(u8* base, NxSpringDesc& a0)
{
    jointSetSpring(jointOf(base), a0);
}

extern "C" bool jointGetMotorViaNv(u8* base, NxMotorDesc& a0)
{
    return jointGetMotor(jointOf(base), a0);
}

extern "C" void jointSetMotorViaNv(u8* base, const NxMotorDesc& a0)
{
    jointSetMotor(jointOf(base), a0);
}

extern "C" bool jointGetLimitsViaNv(u8* base, NxJointLimitPairDesc& a0)
{
    return jointGetLimits(jointOf(base), a0);
}

extern "C" void jointSetLimitsViaNv(u8* base, const NxJointLimitPairDesc& a0)
{
    jointSetLimits(jointOf(base), a0);
}

extern "C" f32 jointGetRatioViaNv(u8* base)
{
    return jointGetRatio(jointOf(base));
}

extern "C" f32 jointGetStiffnessViaNv(u8* base)
{
    return jointGetStiffness(jointOf(base));
}

extern "C" f32 jointGetTargetDistanceViaNv(u8* base)
{
    return jointGetTargetDistance(jointOf(base));
}

extern "C" void jointGetPulleyViaNv(NxVec3* result, u8* base, int a0)
{
    jointGetPulley(result, jointOf(base), a0);
}

extern "C" void jointSetRatioViaNv(u8* base, f32 a0)
{
    jointSetRatio(jointOf(base), a0);
}

extern "C" void jointSetStiffnessViaNv(u8* base, f32 a0)
{
    jointSetStiffness(jointOf(base), a0);
}

extern "C" void jointSetTargetDistanceViaNv(u8* base, f32 a0)
{
    jointSetTargetDistance(jointOf(base), a0);
}

extern "C" void jointSetPulleyViaNv(u8* base, int a0, NxVec3& a1)
{
    jointSetPulley(jointOf(base), a0, a1);
}

extern "C" int jointGetDistanceFlagsViaNv(u8* base)
{
    return jointGetDistanceFlags(jointOf(base));
}

extern "C" f32 jointGetMinDistanceViaNv(u8* base)
{
    return jointGetMinDistance(jointOf(base));
}

extern "C" f32 jointGetMaxDistanceViaNv(u8* base)
{
    return jointGetMaxDistance(jointOf(base));
}

extern "C" void jointSetDistanceFlagsViaNv(u8* base, int a0)
{
    jointSetDistanceFlags(jointOf(base), a0);
}

extern "C" void jointSetMinDistanceViaNv(u8* base, f32 a0)
{
    jointSetMinDistance(jointOf(base), a0);
}

extern "C" void jointSetMaxDistanceViaNv(u8* base, f32 a0)
{
    jointSetMaxDistance(jointOf(base), a0);
}

extern "C" bool jointGetNextLimitPlaneViaNv(u8* base, NxVec3& a0, f32& a1)
{
    return jointOf(base)->Joint::getNextLimitPlane(a0, a1);
}

extern "C" bool jointHasMoreLimitPlanesViaNv(u8* base)
{
    return jointOf(base)->Joint::hasMoreLimitPlanes();
}

extern "C" void jointResetLimitPlaneIteratorViaNv(u8* base)
{
    jointOf(base)->Joint::resetLimitPlaneIterator();
}

extern "C" void jointPurgeLimitPlanesViaNv(u8* base)
{
    jointOf(base)->Joint::purgeLimitPlanes();
}

extern "C" bool jointAddLimitPlaneViaNv(u8* base, NxVec3& a0, NxVec3& a1)
{
    return jointOf(base)->Joint::addLimitPlane(a0, a1);
}

extern "C" bool jointGetLimitPointViaNv(u8* base, NxVec3& a0)
{
    return jointOf(base)->Joint::getLimitPoint(a0);
}

extern "C" void jointSetLimitPointViaNv(u8* base, NxVec3& a0, int a1)
{
    jointOf(base)->Joint::setLimitPoint(a0, a1);
}

extern "C" NvJoint* jointGetNextInSceneViaNv(u8* base)
{
    return getNextInScene__5JointFv(jointOf(base));
}

extern "C" int jointGetProjectionModeViaNv(u8* base)
{
    return jointOf(base)->Joint::getProjectionMode();
}

extern "C" void jointSetProjectionModeViaNv(u8* base, int a0)
{
    setProjectionMode__5JointF21NxJointProjectionMode(jointOf(base), a0);
}

extern "C" u32 jointGetPublicFlagsViaNv(u8* base)
{
    return getPublicFlags__5JointCFv(jointOf(base));
}

extern "C" void jointSetPublicFlagsViaNv(u8* base, u32 a0)
{
    setPublicFlags__5JointFUi(jointOf(base), a0);
}

extern "C" int jointGetTypeViaNv(u8* base)
{
    return jointOf(base)->Joint::getType();
}

extern "C" int jointGetStateViaNv(u8* base)
{
    return jointOf(base)->Joint::getState();
}

extern "C" void jointBreakViaNv(u8* base)
{
    jointOf(base)->Joint::breakJoint();
}

extern "C" void jointSetBreakForceViaNv(u8* base, f32 a0, f32 a1)
{
    jointOf(base)->Joint::setBreakForce(a0, a1);
}

extern "C" void jointGetBreakForceViaNv(u8* base, f32& a0, f32& a1)
{
    getBreakForce__5JointCFRfRf(jointOf(base), a0, a1);
}

extern "C" void jointSetFrameViaNv(u8* base, unsigned int a0, const NxVec3& a1, const NxQuat& a2)
{
    jointOf(base)->Joint::setFrame(a0, a1, a2);
}

extern "C" void jointSetFrameQViaNv(u8* base, unsigned int a0, const NxQuat& a1)
{
    jointOf(base)->Joint::setFrameQ(a0, a1);
}

extern "C" void jointSetFramePViaNv(u8* base, unsigned int a0, const NxVec3& a1)
{
    jointOf(base)->Joint::setFrameP(a0, a1);
}

extern "C" NxQuat jointGetFrameQViaNv(u8* base, unsigned int a0)
{
    return jointOf(base)->Joint::getFrameQ(a0);
}

extern "C" NxVec3 jointGetFramePViaNv(u8* base, unsigned int a0)
{
    return jointOf(base)->Joint::getFrameP(a0);
}

extern "C" NpJoint* jointGetNpJointViaNv(u8* base)
{
    return jointGetNpJoint(jointOf(base));
}

extern "C" void jointSetNpJointViaNv(u8* base, NpJoint* a0)
{
    setNpJoint__5JointFP7NpJoint(jointOf(base), a0);
}

extern "C" Scene* jointGetSceneViaNv(u8* base)
{
    return jointOf(base)->Joint::getScene();
}

extern "C" void cylindricalJointReleaseViaNv(u8* base)
{
    cylindricalJointRelease(jointOf(base));
}

extern "C" void cylindricalJointLoadFromDescViaNv(u8* base, const NvJointDesc& desc)
{
    cylindricalJointLoadFromDesc((CylindricalJoint*)jointOf(base), desc);
}

// the cylindrical joint's tables
extern "C" const void* __vt__16CylindricalJoint[] = {
    0, 0, 0, 0, (void*)solve__8SolvableFf, (void*)zeroBias__8SolvableFv, (void*)notifyMaxForceExceeded__5JointFPvf, (void*)applyImpulse__5JointFR6NxVec3ff, 0,
    0, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC20NvJointPrismaticDesc, (void*)cylindricalJointLoadFromDescViaNv, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointPointOnLineDesc,
    (void*)loadFromDesc__7NvJointFRC11NvJointDescRC23NvJointPointOnPlaneDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC16NvJointFixedDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC19NvJointRevoluteDesc,
    (void*)loadFromDesc__7NvJointFRC11NvJointDescRC21NvJointSphereicalDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC19NvJointDistanceDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC17NvJointPulleyDesc,
    (void*)loadFromDesc__7NvJointFRC11NvJointDescRC13NvJointD6Desc, (void*)cylindricalJointReleaseViaNv, (void*)jointGetSceneViaNv, (void*)jointSetNpJointViaNv,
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
    (void*)jointGetGearRatioViaNv, (void*)getBody__10ConstraintFUi, (void*)cylindricalJointVisualize, (void*)getFrameP__5JointFUi,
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
    (void*)notifyMaxForceExceeded__5JointFPvf, (void*)__dt__16CylindricalJointFv, (void*)cylindricalJointAddRows, (void*)processLimitsToAxisConstraints__5JointFPvf,
    (void*)projectPose__5JointFPv, (void*)jointComShiftUpdate, (void*)applyImpulse__5JointFR6NxVec3ff, (void*)breakJoint__5JointFv,
    (void*)setPublicFlags__5JointFUi, (void*)getPublicFlags__5JointCFv, (void*)getScene__5JointFv,
    (void*)setNpJoint__5JointFP7NpJoint, (void*)jointGetNpJoint, (void*)setProjectionMode__5JointF21NxJointProjectionMode,
    (void*)getProjectionMode__5JointFv, (void*)cylindricalJointLoadFromDesc, (void*)cylindricalJointRelease, (void*)cylindricalJointOperatorJoint,
    (void*)cylindricalJointGetJoint, (void*)cylindricalJointIsCylindricalJoint, 0,
};
