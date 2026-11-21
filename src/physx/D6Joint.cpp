// D6Joint.cpp: the D6 joint, and RotationArc.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/JointRows.h"
#include "physx/NxMatInline.h"
#include "physx/NxVecInline.h"

inline void NxMat33::getColumn(int col, NxVec3& v) const
{
    v.x = m[0][col];
    v.y = m[1][col];
    v.z = m[2][col];
}
extern "C" inline NxVec3 __mi__6NxVec3CFv(const NxVec3* v);
extern "C" inline f32 absInline__6NxMathFf(f32 a);                                             // NxMath::abs

extern "C" void jointUpdateFrame(Joint* joint, u32 i);

// the frames of the bodies that moved since they were last recomputed (Joint.cpp's updateFrames),
// then the joint is told; returns whether nothing moved
extern "C" inline bool checkBodySpaceFrames__5JointCFv(Joint* joint)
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
        return false;
    }
    return true;
}

// tan(a / 2) of an angle given by its (unnormalised) sine and cosine; 0 for (0, 0)
extern "C" inline f32 PxTanHalfAngle(f32 s, f32 c)
{
    f32 lengthSq = s * s + c * c;
    if (lengthSq != 0.0f) {
        f32 inv = 1.0f / PxFastSqrt(lengthSq);
        return inv * s / (inv * c + 1.0f);
    }
    return 0.0f;
}

// tan(a + b) from tan(a) and tan(b); 0 where it is infinite
inline f32 addTan(f32 a, f32 b)
{
    f32 d = 1.0f - a * b;
    if (d == 0.0f) {
        return 0.0f;
    }
    return (a + b) / d;
}

// the sine and cosine of an angle from tan(angle / 2)
inline void getSinCosHalfAngle(f32 t, f32& s, f32& c)
{
    f32 inv = 1.0f / (t * t + 1.0f);
    s = 2.0f * t * inv;
    c = inv * (1.0f - t * t);
}

// The D6 solver's poses: a rotation and a position (the SDK's transform of a quaternion and a vector).
struct NxQP {
    NxQP() {}
    NxQP(const NxQuat& rotation, const NxVec3& position)
        : q(rotation)
        , p(position)
    {
    }

  NxQuat q;
  NxVec3 p;
};

// The D6 solver's helpers
extern "C" NxQuat jointFrameQuatInverse(const Joint* joint, s32 body);                                // a frame's rotation, conjugated
extern "C" void separateSwingTwist__FRC6NxQuatR6NxQuatR6NxQuat(const NxQuat* q, NxQuat* swing, NxQuat* twist);                  // a swing and a twist about x
extern "C" inline NxQuat __ml__6NxQuatCFRC6NxQuat(const NxQuat& left, const NxQuat& right);                      // left * right
extern "C" inline NxQP __ct__4NxQPFv();                                                     // the identity pose
extern "C" inline NxQP getBodyPosAndQuat__FP4Body(const Body* body);                            // a body's pose

extern "C" inline NxQP __ml__4NxQPCFRC4NxQP(const NxQP& a, const NxQP& b);
extern "C" inline NxQP __nt__4NxQPCFv(const NxQP& pose);                           // the inverse
extern "C" inline f32 magnitude__6NxVec3CFv(const NxVec3* v);                                                 // a vector's length
extern "C" inline f32* __vc__6NxVec3Fi(NxVec3* v, int i);
f32 addTan(f32 a, f32 b);
void getSinCosHalfAngle(f32 t, f32& s, f32& c);

// The D6 joint's members in the section the thunks below reach
extern "C" void setDriveAngularVelocity__7D6JointFRC6NxVec3(D6Joint* self, const NxVec3& v); // setDriveAngularVelocity
extern "C" void setDriveLinearVelocity__7D6JointFRC6NxVec3(D6Joint* self, const NxVec3& v); // setDriveLinearVelocity
extern "C" void setDriveQ__7D6JointFRC6NxQuat(D6Joint* self, const NxQuat& q); // setDriveOrientation
extern "C" void setDriveP__7D6JointFRC6NxVec3(D6Joint* self, const NxVec3& v); // setDrivePosition
extern "C" void d6JointRelease(Joint* self);

// The D6 joint's own description, as its loadFromDesc reads it (0x110 bytes; the public NxD6JointDesc's
// fields from xMotion on, with the swing drive before the twist drive and the flags last)
struct sD6JointCoreDesc {
  u32 motions[6];                // x, y, z, twist, swing1, swing2
  NxJointLimitSoftDesc linearLimit;
  NxJointLimitSoftDesc swing1Limit;
  NxJointLimitSoftDesc swing2Limit;
  NxJointLimitSoftPairDesc twistLimit;
  NxJointDriveDesc drives[3];
  NxJointDriveDesc twistDrive;
  NxJointDriveDesc swingDrive;
  NxJointDriveDesc slerpDrive;
  NxVec3 drivePosition;
  NxQuat driveOrientation;
  NxVec3 driveLinearVelocity;
  NxVec3 driveAngularVelocity;
    u32 projectionMode;            // into Joint::mProjectionMode
  f32 projectionDistance;
  f32 projectionAngle;
  f32 gearRatio;
  u32 flags;
};

// The D6 joint's thunks (its second base)
static inline D6Joint* d6Joint(u8* base)
{
    return (D6Joint*)(base - 4);
}

struct sAxisConstraintRowPool;   // Joint.cpp
extern "C" sAxisConstraintRow* jointAddRow(Joint* joint, sAxisConstraintRowPool* rows);

// Joint's destructor as a C symbol: a derived destructor calls it with flag 0 (an explicit call passes -1)
extern "C" void* __dt__5JointFv(Joint* self, int flag);

extern "C" double tan(double);

// tan in floats (the SDK's NxMath::tan, inline: ::tanf)
static inline f32 nxTan(f32 a)
{
    return tan(a);
}

extern "C" void getBreakForce__5JointCFRfRf(const Joint* self, f32& maxForce, f32& maxTorque); // (Joint)

enum AngularRowType { kRowAngularLimit = 2, kRowAngularLock = 3 };

// NxMat33 * v
inline NxVec3 NxMat33::operator*(const NxVec3& v) const
{
    f32 z, y, x;
    x = m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z;
    y = m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z;
    z = m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z;
    return NxVec3(x, y, z);
}

// NxMath::abs
extern "C" inline f32 absInline__6NxMathFf(f32 a)
{
    return fabsf(a);
}

// a vector's component
extern "C" inline f32* __vc__6NxVec3Fi(NxVec3* v, int i)
{
    return &(&v->x)[i];
}

extern "C" inline NxVec3 __mi__6NxVec3CFv(const NxVec3* v)
{
    return NxVec3(-v->x, -v->y, -v->z);
}
extern "C" Body* getBody__10ConstraintFUi(Joint* self, u32 i); // Articulation.cpp
extern "C" Body* constraintGetBodyFromNvJoint(u8* base, u32 i); // Articulation.cpp

// a vector's length (NxVec3::magnitude, out of line, unnamed)
extern "C" inline f32 magnitude__6NxVec3CFv(const NxVec3* v)
{
    return PxFastSqrt(v->x * v->x + v->y * v->y + v->z * v->z);
}

// a matrix element's address
extern "C" inline f32* __cl__7NxMat33Fii(NxMat33* mat, int row, int col)
{
    return &mat->m[row][col];
}

// the sign (NxMath::sign, out of line, unnamed)
extern "C" inline f32 sign__6NxMathFf(f32 f)
{
    return f >= 0.0f ? 1.0f : -1.0f;
}

inline NxVec3::NxVec3(f32 a)
    : x(a), y(a), z(a)
{
}

// the matrix's column (NxQuatOps.h)

inline NxVec3 NxMat33::getColumn(int col) const
{
    return NxVec3(m[0][col], m[1][col], m[2][col]);
}

inline f32 NxQuat::dot(const NxQuat& q) const
{
    return x * q.x + y * q.y + z * q.z + w * q.w;
}

inline void NxQuat::operator*=(f32 f)
{
    x *= f;
    y *= f;
    z *= f;
    w *= f;
}

// NxQuat::multiply (left * right into r)
static inline void quatMultiply(NxQuat& r, const NxQuat& left, const NxQuat& right)
{
    f32 a = left.w * right.w - left.x * right.x - left.y * right.y - left.z * right.z;
    f32 d = left.w * right.z + right.w * left.z + left.x * right.y - right.x * left.y;
    r.y = left.w * right.y + right.w * left.y + left.z * right.x - right.z * left.x;
    r.x = left.w * right.x + right.w * left.x + left.y * right.z - right.y * left.z;
    r.z = d;
    r.w = a;
}

// left * right by value
extern "C" inline NxQuat __ml__6NxQuatCFRC6NxQuat(const NxQuat& left, const NxQuat& right)
{
    NxQuat r;
    quatMultiply(r, left, right);
    return r;
}

// -q by value
extern "C" inline NxQuat __mi__6NxQuatCFv(const NxQuat& q)
{
    f32 w = -q.w;
    f32 z = -q.z;
    f32 y = -q.y;
    f32 x = -q.x;
    NxQuat r;
    r.x = x;
    r.y = y;
    r.z = z;
    r.w = w;
    return r;
}

// q.rotate(v): (v (w w - 1/2) + (qv x v) w + qv (qv . v)) 2
static inline NxVec3 d6Rotate(const NxQuat& q, const NxVec3& v)
{
    const NxVec3 qv(q.x, q.y, q.z);
    return nxVecScaled(nxVecPlus(nxVecPlus(nxVecScaled(v, q.w * q.w - 0.5f), nxVecScaled(nxCross(qv, v), q.w)), nxVecScaled(qv, nxDot(qv, v))), 2.0f);
}

// q.invRotate(v): (v (w w - 1/2) - (qv x v) w + qv (qv . v)) 2
static inline NxVec3 d6InvRotate(const NxQuat& q, const NxVec3& v)
{
    const NxVec3 qv(q.x, q.y, q.z);
    return nxVecScaled(nxVecPlus(nxVecMinus(nxVecScaled(v, q.w * q.w - 0.5f), nxVecScaled(nxCross(qv, v), q.w)), nxVecScaled(qv, nxDot(qv, v))), 2.0f);
}

// a quaternion from its four floats (the arguments are evaluated w first, the stores go x to w)
static inline NxQuat d6Quat(f32 x, f32 y, f32 z, f32 w)
{
    NxQuat r;
    r.x = x;
    r.y = y;
    r.z = z;
    r.w = w;
    return r;
}

// the conjugate by value
static inline NxQuat d6Conjugate(const NxQuat& q)
{
    return d6Quat(-q.x, -q.y, -q.z, q.w);
}

// the cross-product matrix of v (NxMat33::star)
static inline void d6Star(NxMat33& m, const NxVec3& v)
{
    m.m[0][0] = 0.0f;
    m.m[0][1] = -v.z;
    m.m[0][2] = v.y;
    m.m[1][0] = v.z;
    m.m[1][1] = 0.0f;
    m.m[1][2] = -v.x;
    m.m[2][0] = -v.y;
    m.m[2][1] = v.x;
    m.m[2][2] = 0.0f;
}

// a matrix's row by value
static inline NxVec3 d6Row(const NxMat33& m, int i)
{
    return NxVec3(m.m[i][0], m.m[i][1], m.m[i][2]);
}

// the identity pose
static inline NxQP d6Identity()
{
    NxVec3 zero(0.0f, 0.0f, 0.0f);
    NxQP pose;
    pose.q.x = 0.0f;
    pose.q.y = 0.0f;
    pose.q.z = 0.0f;
    pose.q.w = 1.0f;
    pose.p = zero;
    return pose;
}

// the identity pose
extern "C" inline NxQP __ct__4NxQPFv()
{
    return d6Identity();
}

// a body's pose (its quaternion and its pose's translation), the identity for no body
extern "C" inline NxQP getBodyPosAndQuat__FP4Body(const Body* body)
{
    if (body) {
        return NxQP(body->mPoseQuat, body->mPose.translation);
    }
    return d6Identity();
}

// a * b (b's position rotated into a's and moved by a's, the rotations multiplied)
extern "C" inline NxQP __ml__4NxQPCFRC4NxQP(const NxQP& a, const NxQP& b)
{
    return NxQP(__ml__6NxQuatCFRC6NxQuat(a.q, b.q), nxVecPlus(d6Rotate(a.q, b.p), a.p));
}

// the inverse pose (the conjugate, the negated position rotated back)
extern "C" inline NxQP __nt__4NxQPCFv(const NxQP& pose)
{
    return NxQP(d6Conjugate(pose.q), d6InvRotate(pose.q, nxVecNeg(pose.p)));
}

// a drive's mode (the solver skips a drive of mode 0)
extern "C" inline s32 PxJointDriveGetType(const NxJointDriveDesc* drive)
{
    return drive->driveType;
}

// marks a row as exempt from breaking
extern "C" inline void setBreakExempt__14AxisConstraintFv(AxisConstraint* self)
{
    self->mUnbreakable = 1;
}

// a callback row (the solvers skip it and call its owner instead): the owner, the type's flags, the bodies (when
// given), the other flags clear, every axis and value zero
extern "C" inline void initCallbackRow__14AxisConstraintFP8SolvableP10SolverBodyP10SolverBody(AxisConstraint* self, void* owner, SolverBodyData* body0, SolverBodyData* body1)
{
    self->mpOwner = owner;
    self->mSolverType = 6;
    self->mDisabled = 1;
    self->mUnilateral = self->mSolverType == 0 || self->mSolverType == 2;
    u32 t = self->mSolverType;
    self->mAngularOnly = t == 2 || t == 3 || t == 5;
    if (body0) {
        self->mBody0 = body0;
    }
    if (body1) {
        self->mBody1 = body1;
    }
    self->mAngular0Response.x = self->mAngular0Response.y = self->mAngular0Response.z = 0.0f;
    self->mAngular1Response.x = self->mAngular1Response.y = self->mAngular1Response.z = 0.0f;
    self->mLinear.x = self->mLinear.y = self->mLinear.z = 0.0f;
    self->mAngular0.x = self->mAngular0.y = self->mAngular0.z = 0.0f;
    self->mAngular1.x = self->mAngular1.y = self->mAngular1.z = 0.0f;
    self->mSaturated = 0;
    self->mLimitSide = 0;
    self->mUnbreakable = 0;
    self->mContactForceDwordOffset = 0;
    self->mInvResponse = self->mErrorGain = self->mMaxForce = self->mAccumulatedForce = self->mTargetVelocity = self->mError = 0.0f;
}

// the D6 joint's linear and angular rows (an axis, the error, the force limit, a limit record or none)
extern "C" void setLinAC__7D6JointFR18AxisConstraintPoolQ27D6Joint6EqTypeRC6NxVec3RC6NxVec3RC6NxVec3ffP20NxJointLimitSoftDescf(Joint* joint, sAxisConstraintRowPool* rows, int limited, const NxVec3* arm0, const NxVec3* arm1,
                            const NxVec3* axis, NxJointLimitSoftDesc* limit, f32 error, f32 maxForce, f32 dt);
extern "C" void setAngAC__7D6JointFR18AxisConstraintPoolQ27D6Joint6EqTypeRC6NxVec3ffP20NxJointLimitSoftDescf(Joint* joint, sAxisConstraintRowPool* rows, int limited, const NxVec3* axis,
                            NxJointLimitSoftDesc* limit, f32 error, f32 maxTorque, f32 dt);

// this *= q (the SDK's operator*=)
inline void NxQuat::operator*=(const NxQuat& q)
{
    f32 xx[4]; // the working quaternion
    xx[0] = w * q.w - q.x * x - y * q.y - q.z * z;
    xx[1] = w * q.x + q.w * x + y * q.z - q.y * z;
    xx[2] = w * q.y + q.w * y + z * q.x - q.z * x;
    z = w * q.z + q.w * z + x * q.y - q.x * y;
    w = xx[0];
    x = xx[1];
    y = xx[2];
}
class Body;

// The unit's vtables and joint core tables, written out by hand: the classes are not declared with their virtual
// functions, so the compiler does not emit them.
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
extern "C" void processLimitsToAxisConstraints__5JointFPvf();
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

// the shortest rotation taking one unit vector to another (half a turn about x when they are opposite)
extern "C" NxQuat RotationArc__FRC6NxVec3RC6NxVec3(const NxVec3* from, const NxVec3* to)
{
    NxQuat q;
    NxVec3 c;
    nxCrossInto(c, *from, *to);
    f32 d = from->x * to->x + from->y * to->y + from->z * to->z;
    if (d <= -1.0f) {
        NxVec3 axis(1.0f, 0.0f, 0.0f);
        q.x = axis.x;
        q.y = axis.y;
        q.z = axis.z;
        q.w = 0.0f;
    } else {
        f32 s = PxFastSqrt((1.0f + d) * 2.0f);
        f32 inv = 1.0f / s;
        NxVec3 v = NxVec3(c.x * inv, c.y * inv, c.z * inv);
        q.x = v.x;
        q.y = v.y;
        q.z = v.z;
        q.w = s / 2.0f;
    }
    return q;
}

// the D6 joint core's constructor: Joint's (type 0x4000), the three table pointers, the members constructed (the
// limits zero, the drives' force limits FLT_MAX), then the description's own part, then the joint is told
D6Joint::D6Joint(const NvJointDesc& desc, const sD6JointCoreDesc& d6)
    : Joint(0x4000, desc)
{
    mXMotion = d6.motions[0];
    mYMotion = d6.motions[1];
    mZMotion = d6.motions[2];
    mTwistMotion = d6.motions[3];
    mSwing1Motion = d6.motions[4];
    mSwing2Motion = d6.motions[5];
    mLinearLimit = d6.linearLimit;
    mSwing1Limit = d6.swing1Limit;
    mSwing2Limit = d6.swing2Limit;
    mTwistLimit = d6.twistLimit;
    mLinearDrive[0] = d6.drives[0];
    mLinearDrive[1] = d6.drives[1];
    mLinearDrive[2] = d6.drives[2];
    mTwistDrive = d6.twistDrive;
    mSwingDrive = d6.swingDrive;
    mSlerpDrive = d6.slerpDrive;
    mD6Flags = d6.flags;
    mDrivePosition = d6.drivePosition;
    __as__6NxQuatFRC6NxQuat((NxJointLimitSoftDesc*)&mDriveOrientation, (const NxJointLimitSoftDesc*)&d6.driveOrientation);
    mDriveLinearVelocity = d6.driveLinearVelocity;
    mDriveAngularVelocity = d6.driveAngularVelocity;
    mProjectionMode = d6.projectionMode;
    mProjectionDistance = d6.projectionDistance;
    mProjectionAngle = d6.projectionAngle;
    mGearRatio = d6.gearRatio;
    comShiftUpdate();
}

// Joint's description, then the D6 joint's own, then the joint is told
extern "C" void loadFromDesc__7D6JointFRC11NvJointDescRC13NvJointD6Desc(D6Joint* self, const NvJointDesc& desc, const sD6JointCoreDesc& d6)
{
    self->Joint::loadFromDesc(desc);
    self->mXMotion = d6.motions[0];
    self->mYMotion = d6.motions[1];
    self->mZMotion = d6.motions[2];
    self->mTwistMotion = d6.motions[3];
    self->mSwing1Motion = d6.motions[4];
    self->mSwing2Motion = d6.motions[5];
    self->mLinearLimit = d6.linearLimit;
    self->mSwing1Limit = d6.swing1Limit;
    self->mSwing2Limit = d6.swing2Limit;
    self->mTwistLimit = d6.twistLimit;
    self->mLinearDrive[0] = d6.drives[0];
    self->mLinearDrive[1] = d6.drives[1];
    self->mLinearDrive[2] = d6.drives[2];
    self->mTwistDrive = d6.twistDrive;
    self->mSwingDrive = d6.swingDrive;
    self->mSlerpDrive = d6.slerpDrive;
    self->mD6Flags = d6.flags;
    self->mDrivePosition = d6.drivePosition;
    self->mDriveOrientation = d6.driveOrientation;
    self->mDriveLinearVelocity = d6.driveLinearVelocity;
    self->mDriveAngularVelocity = d6.driveAngularVelocity;
    self->mProjectionMode = d6.projectionMode;
    self->mProjectionDistance = d6.projectionDistance;
    self->mProjectionAngle = d6.projectionAngle;
    self->mGearRatio = d6.gearRatio;
    self->comShiftUpdate();
}

extern "C" D6Joint* __dt__7D6JointFv(D6Joint* self, int flag)
{
    if (self) {
        __dt__5JointFv(self, 0);
        if (flag > 0) {
            gPxAllocator->free(self);
        }
    }
    return self;
}

extern "C" void d6JointGetJoint(D6Joint*) {}

extern "C" void d6JointOperatorJoint(D6Joint*) {}

extern "C" void d6JointIsD6Joint(D6Joint*) {}

extern "C" void d6JointRelease(Joint* joint)
{
    delete joint;
}

// the drive targets
extern "C" void setDriveAngularVelocity__7D6JointFRC6NxVec3(D6Joint* self, const NxVec3& velocity)
{
    copy(self->mDriveAngularVelocity, velocity);
}

extern "C" void setDriveLinearVelocity__7D6JointFRC6NxVec3(D6Joint* self, const NxVec3& velocity)
{
    copy(self->mDriveLinearVelocity, velocity);
}

extern "C" void setDriveP__7D6JointFRC6NxVec3(D6Joint* self, const NxVec3& position)
{
    copy(self->mDrivePosition, position);
}

extern "C" void setDriveQ__7D6JointFRC6NxQuat(D6Joint* self, const NxQuat& orientation)
{
    copy(self->mDriveOrientation, orientation);
}

// a limited angular axis whose limits are all zero becomes locked; the tangents of the
// quarter (half for the swings) limit angles and of the projection angle; the flags of a limited angular and a limited
// linear axis; for a joint with every axis locked between two bodies, body 1's position in body 0's frame
extern "C" void comShiftUpdate__7D6JointFv(D6Joint* self)
{
    if (self->mTwistMotion == 1 && self->mTwistLimit.low.value == 0.0f && self->mTwistLimit.high.value == 0.0f &&
        self->mTwistLimit.low.spring == 0.0f && self->mTwistLimit.high.spring == 0.0f) {
        self->mTwistMotion = 0;
    }
    if (self->mSwing1Motion == 1 && self->mSwing1Limit.value == 0.0f && self->mSwing1Limit.spring == 0.0f) {
        self->mSwing1Motion = 0;
    }
    if (self->mSwing2Motion == 1 && self->mSwing2Limit.value == 0.0f && self->mSwing2Limit.spring == 0.0f) {
        self->mSwing2Motion = 0;
    }
    self->mProjectionAngleTanQuarter = nxTan(self->mProjectionAngle / 4.0f);
    if (self->mTwistMotion == 1) {
        self->mTwistLowTanQuarter = nxTan(self->mTwistLimit.low.value / 4.0f);
        self->mTwistHighTanQuarter = nxTan(self->mTwistLimit.high.value / 4.0f);
    }
    if (self->mSwing1Motion == 1) {
        self->mSwing1TanHalf = nxTan(self->mSwing1Limit.value / 2.0f);
        self->mSwing1TanQuarter = nxTan(self->mSwing1Limit.value / 4.0f);
    }
    if (self->mSwing2Motion == 1) {
        self->mSwing2TanHalf = nxTan(self->mSwing2Limit.value / 2.0f);
        self->mSwing2TanQuarter = nxTan(self->mSwing2Limit.value / 4.0f);
    }
    self->mHasLimitedAngular = self->mTwistMotion == 1 || self->mSwing1Motion == 1 || self->mSwing2Motion == 1;
    self->mHasLimitedLinear = self->mXMotion == 1 || self->mYMotion == 1 || self->mZMotion == 1;
    self->mAllLocked = 0;
    if (self->mTwistMotion == 0 && self->mSwing1Motion == 0 && self->mSwing2Motion == 0 && self->mXMotion == 0 && self->mYMotion == 0 &&
        self->mZMotion == 0 && self->mBody[0] && self->mBody[1]) {
        f32 dz = self->mBody[1]->mPose.translation.z - self->mBody[0]->mPose.translation.z;
        f32 dy = self->mBody[1]->mPose.translation.y - self->mBody[0]->mPose.translation.y;
        f32 dx = self->mBody[1]->mPose.translation.x - self->mBody[0]->mPose.translation.x;
        self->mLockedOffset = NxVec3(dx, dy, dz);
        self->mBody[0]->mPose.rotation.multiplyByTranspose(self->mLockedOffset, self->mLockedOffset);
        self->mAllLocked = 1;
    }
}

// the D6 joint's gear step: the two bodies' angular velocities about their axes brought to the gear ratio, half the
// error to each
extern "C" void solve__7D6JointFf(D6Joint* self)
{
    Body* body0;
    Body* body1;
    if (((self->mFlags >> 3) & 3) != 2 && (self->mD6Flags & 2) && (body0 = self->mBody[0]) != 0 &&
        (body1 = self->mBody[1]) != 0 && self->mGearRatio != 0.0f) {
        SolverBodyData* b1 = (SolverBodyData*)body1->mpSolverBody;
        SolverBodyData* b0 = (SolverBodyData*)body0->mpSolverBody;
        f32 w0 = b0->mAngularVelocity.dot(self->mGearAxis0);
        f32 w1 = b1->mAngularVelocity.dot(self->mGearAxis1);
        f32 d0 = 0.5f * (w1 / self->mGearRatio - w0);
        f32 d1 = 0.5f * (w0 * self->mGearRatio - w1);
        b0->mAngularVelocity += self->mGearAxis0 * d0;
        b1->mAngularVelocity += self->mGearAxis1 * d1;
    }
}

extern "C" void zeroBias__7D6JointFv(D6Joint*) {}

// a D6 joint's linear row (type 1 locked, 0 limited) along axis: soft when the limit has a spring, else hard;
// a limit with restitution bounces: the row's target velocity is the restitution times the approach speed when
// that is beyond the bounce threshold (parameter 4)
extern "C" void setLinAC__7D6JointFR18AxisConstraintPoolQ27D6Joint6EqTypeRC6NxVec3RC6NxVec3RC6NxVec3ffP20NxJointLimitSoftDescf(Joint* joint, sAxisConstraintRowPool* rows, int limited, const NxVec3* arm0, const NxVec3* arm1,
                            const NxVec3* axis, NxJointLimitSoftDesc* limit, f32 error, f32 maxForce, f32 dt)
{
    sAxisConstraintRow* row = jointAddRow(joint, rows);
    AxisConstraint* c;
    if (limit && limit->spring != 0.0f) {
        f32 a, b;
        implicitSpring__14AxisConstraintFfffRfRf(&a, &b, limit->spring, limit->damping, dt);
        c = init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3RC6NxVec3RC6NxVec3ffffR8Solvable(row, !limited, joint->mBody[0] ? (sJointSolverBody*)joint->mBody[0]->mpSolverBody : 0,
                        joint->mBody[1] ? (sJointSolverBody*)joint->mBody[1]->mpSolverBody : 0, arm0, arm1, axis, joint,
                        error, maxForce, a, b);
    } else {
        c = axisConstraintInit(row, !limited, joint->mBody[0] ? (sJointSolverBody*)joint->mBody[0]->mpSolverBody : 0,
                    joint->mBody[1] ? (sJointSolverBody*)joint->mBody[1]->mpSolverBody : 0, arm0, arm1, axis, joint, error,
                    maxForce);
    }
    if (limit && limit->restitution > 0.0f) {
        f32 v = c->computeRelativeVelocity();
        if (v < gPhysicsParameterValues[4]) {
            setTargetVelocity__14AxisConstraintFf((NxJointLimitSoftDesc*)c, limit->restitution * -v);
        }
    }
}

// a D6 joint's angular row (type 3 locked, 2 limited) about axis: soft when the limit has a spring, else hard;
// the limit's restitution bounces as for the linear rows
extern "C" void setAngAC__7D6JointFR18AxisConstraintPoolQ27D6Joint6EqTypeRC6NxVec3ffP20NxJointLimitSoftDescf(Joint* joint, sAxisConstraintRowPool* rows, int limited, const NxVec3* axis,
                            NxJointLimitSoftDesc* limit, f32 error, f32 maxTorque, f32 dt)
{
    sAxisConstraintRow* row = jointAddRow(joint, rows);
    AxisConstraint* c;
    if (limit && limit->spring != 0.0f) {
        f32 a, b;
        implicitSpring__14AxisConstraintFfffRfRf(&a, &b, limit->spring, limit->damping, dt);
        c = init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3fffR8Solvable(row, !limited ? kRowAngularLock : kRowAngularLimit,
                           joint->mBody[0] ? (sJointSolverBody*)joint->mBody[0]->mpSolverBody : 0,
                           joint->mBody[1] ? (sJointSolverBody*)joint->mBody[1]->mpSolverBody : 0, axis, joint, error,
                           a, b);
    } else {
        c = init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3ffR8Solvable(row, !limited ? kRowAngularLock : kRowAngularLimit,
                       joint->mBody[0] ? (sJointSolverBody*)joint->mBody[0]->mpSolverBody : 0,
                       joint->mBody[1] ? (sJointSolverBody*)joint->mBody[1]->mpSolverBody : 0, axis, joint, error,
                       maxTorque);
    }
    if (limit && limit->restitution > 0.0f) {
        f32 v = c->computeRelativeVelocity();
        if (v < gPhysicsParameterValues[4]) {
            setTargetVelocity__14AxisConstraintFf((NxJointLimitSoftDesc*)c, limit->restitution * -v);
        }
    }
}

// for the quaternions a and b: the rows v_a b_i + v_b a_i - [v_b]x_i a.w - [v_a]x_i b.w with
// a.w b.w - v_a . v_b added on the diagonal, and the vector v_a b.w - v_b a.w + v_b x v_a, into out[0..2] and out[3]
extern "C" void computeJwQ__FP6NxVec3RC6NxQuatRC6NxQuat(NxVec3* out, const NxQuat& a, const NxQuat& b)
{
    f32 aw = a.w;
    f32 bw = b.w;
    NxVec3 va(a.x, a.y, a.z);
    NxVec3 vb(b.x, b.y, b.z);
    NxMat33 sa;
    NxMat33 sb;
    d6Star(sb, vb);
    d6Star(sa, va);
    f32 d = aw * bw - va.dot(vb);
    for (int i = 0; i < 3; i++) {
        NxVec3 row = nxVecMinus(nxVecMinus(nxVecPlus(nxVecScaled(va, (&vb.x)[i]), nxVecScaled(vb, (&va.x)[i])),
                                               nxVecScaled(d6Row(sb, i), aw)),
                                  nxVecScaled(d6Row(sa, i), bw));
        out[i].x = row.x;
        out[i].y = row.y;
        out[i].z = row.z;
        (&out[i].x)[i] += d;
    }
    out[3] = nxVecPlus(nxVecMinus(nxVecScaled(va, bw), nxVecScaled(vb, aw)), nxCross(vb, va));
}

// a x b by value (NxVec3::cross, out of line, unnamed)
extern "C" NxVec3 __er__6NxVec3CFRC6NxVec3(const NxVec3& a, const NxVec3& b)
{
    NxVec3 r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    return r;
}

// a rotation split into a swing (no x part) and a twist about x: the twist from x and w normalised; for no
// rotation about x, the rotation itself and no twist
extern "C" void separateSwingTwist__FRC6NxQuatR6NxQuatR6NxQuat(const NxQuat* q, NxQuat* swing, NxQuat* twist)
{
    f32 m = PxFastSqrt(q->x * q->x + q->w * q->w);
    if (m != 0.0f) {
        f32 inv = 1.0f / m;
        f32 tx;
        f32 tw;
        swing->w = m;
        swing->x = 0.0f;
        swing->z = inv * (q->w * q->z + q->y * q->x);
        swing->y = inv * (q->w * q->y - q->z * q->x);
        tx = q->x * inv;
        tw = q->w * inv;
        twist->x = tx;
        twist->y = 0.0f;
        twist->z = 0.0f;
        twist->w = tw;
    } else {
        *swing = *q;
        twist->x = 0.0f;
        twist->y = 0.0f;
        twist->z = 0.0f;
        twist->w = 1.0f;
    }
}

void NxQuat::setWXYZ(f32 w, f32 x, f32 y, f32 z)
{
    this->x = x;
    this->y = y;
    this->z = z;
    this->w = w;
}

// a joint frame's rotation in body `body`'s space, conjugated: the matrix with the rows axis 2, axis 0 and
// their cross product, made a quaternion as NxMat33::toQuat does (the largest of the trace and the diagonal first)
extern "C" NxQuat jointFrameQuatInverse(const Joint* joint, s32 body)
{
    NxVec3 a = joint->mFrameAxis2[body];
    NxVec3 b = joint->mFrameAxis0[body];
    NxQuat q;
    NxVec3 c = nxCross(a, b);
    NxMat33 m;
    m.m[0][0] = a.x;
    m.m[0][1] = a.y;
    m.m[0][2] = a.z;
    m.m[1][0] = b.x;
    m.m[1][1] = b.y;
    m.m[1][2] = b.z;
    m.m[2][0] = c.x;
    m.m[2][1] = c.y;
    m.m[2][2] = c.z;

    f32 tr = m.m[0][0] + m.m[1][1] + m.m[2][2];
    if (tr >= 0.0f) {
        f32 s = PxFastSqrt(tr + 1.0f);
        q.w = 0.5f * s;
        s = 0.5f / s;
        q.x = (m.m[2][1] - m.m[1][2]) * s;
        q.y = (m.m[0][2] - m.m[2][0]) * s;
        q.z = (m.m[1][0] - m.m[0][1]) * s;
    } else {
        s32 i = 0;
        if (m.m[1][1] > m.m[0][0]) {
            i = 1;
        }
        if (m.m[2][2] > m.m[i][i]) {
            i = 2;
        }
        switch (i) {
        case 0: {
            f32 s = PxFastSqrt((m.m[0][0] - (m.m[1][1] + m.m[2][2])) + 1.0f);
            q.x = 0.5f * s;
            s = 0.5f / s;
            q.y = (m.m[0][1] + m.m[1][0]) * s;
            q.z = (m.m[2][0] + m.m[0][2]) * s;
            q.w = (m.m[2][1] - m.m[1][2]) * s;
            break;
        }
        case 1: {
            f32 s = PxFastSqrt((m.m[1][1] - (m.m[2][2] + m.m[0][0])) + 1.0f);
            q.y = 0.5f * s;
            s = 0.5f / s;
            q.z = (m.m[1][2] + m.m[2][1]) * s;
            q.x = (m.m[0][1] + m.m[1][0]) * s;
            q.w = (m.m[0][2] - m.m[2][0]) * s;
            break;
        }
        case 2: {
            f32 s = PxFastSqrt((m.m[2][2] - (m.m[0][0] + m.m[1][1])) + 1.0f);
            q.z = 0.5f * s;
            s = 0.5f / s;
            q.x = (m.m[2][0] + m.m[0][2]) * s;
            q.y = (m.m[1][2] + m.m[2][1]) * s;
            q.w = (m.m[1][0] - m.m[0][1]) * s;
            break;
        }
        }
    }
    f32 w = q.w;
    f32 z = -q.z;
    f32 y = -q.y;
    f32 x = -q.x;
    NxQuat r;
    r.x = x;
    r.y = y;
    r.z = z;
    r.w = w;
    return r;
}

// the conjugate by value
extern "C" NxQuat __nt__6NxQuatCFv(const NxQuat& q)
{
    f32 z = -q.z;
    f32 y = -q.y;
    f32 x = -q.x;
    f32 w = q.w;
    NxQuat r;
    r.x = x;
    r.y = y;
    r.z = z;
    r.w = w;
    return r;
}

// the D6 joint's rows for a step of dt: the frames in world space and the arms to them; the
// relative rotation (its tiny components zeroed) split into a swing and a twist; a row per locked linear axis, one for
// the linear limit; the locked angular axes (two or three: the rotation's parts; one: the free axis's two partners);
// the swing limits (one axis or the elliptic cone) and the twist limits; the linear drives (position: a spring row,
// velocity: a motor); the slerp drive or the twist and swing drives; the projection's row when both bodies are set
extern "C" void d6JointAddRows(D6Joint* self, sAxisConstraintRowPool* rows, f32 dt)
{
    int sign;
    NxVec3* axis;
    f32 a;
    f32 b;
    NxQP pose0 = getBodyPosAndQuat__FP4Body(self->mBody[0]);
    NxQP pose1 = getBodyPosAndQuat__FP4Body(self->mBody[1]);
    NxQP frame0 = __ct__4NxQPFv();
    NxQP frame1 = __ct__4NxQPFv();
    if (self->mAllLocked) {
        frame0 = __ml__4NxQPCFRC4NxQP(pose0, NxQP(jointFrameQuatInverse(self, 0), self->mLockedOffset));
        frame1 = __ml__4NxQPCFRC4NxQP(pose1, NxQP(jointFrameQuatInverse(self, 1), NxVec3(0.0f)));
    } else {
        frame0 = __ml__4NxQPCFRC4NxQP(pose0, NxQP(jointFrameQuatInverse(self, 0), *jointGetFrameOrigin(self, 0)));
        frame1 = __ml__4NxQPCFRC4NxQP(pose1, NxQP(jointFrameQuatInverse(self, 1), *jointGetFrameOrigin(self, 1)));
    }
    NxVec3 arm0 = frame0.p - pose0.p;
    NxVec3 arm1 = frame1.p - pose1.p;
    NxMat33 rot0(frame0.q);
    NxMat33 rot1(frame1.q);
    NxVec3 jacobian[4];
    NxQP relative = __ml__4NxQPCFRC4NxQP(__nt__4NxQPCFv(frame0), frame1);
    if (fabsf(relative.q.x) < 1e-5f) {
        relative.q.x = 0.0f;
    }
    if (fabsf(relative.q.y) < 1e-5f) {
        relative.q.y = 0.0f;
    }
    if (fabsf(relative.q.z) < 1e-5f) {
        relative.q.z = 0.0f;
    }
    if (fabsf(relative.q.w) < 1e-5f) {
        relative.q.w = 0.0f;
    }
    relative.q.normalize();
    if (relative.q.w < 0.0f) {
        relative.q.negate();
        computeJwQ__FP6NxVec3RC6NxQuatRC6NxQuat(jacobian, frame0.q, __mi__6NxQuatCFv(frame1.q));
    } else {
        computeJwQ__FP6NxVec3RC6NxQuatRC6NxQuat(jacobian, frame0.q, frame1.q);
    }
    NxQuat swing;
    NxQuat twist;
    separateSwingTwist__FRC6NxQuatR6NxQuatR6NxQuat(&relative.q, &swing, &twist);
    NxMat33 relativeRot(relative.q);
    f32 invDt = 1.0f / dt;
    sJointSolverBody* body0 = self->mBody[0] ? bodyGetSolverBody(self->mBody[0]) : 0;
    sJointSolverBody* body1 = self->mBody[1] ? bodyGetSolverBody(self->mBody[1]) : 0;
    bool projected = false;

    // the locked linear axes, then the linear limit of the limited ones
    for (int i = 0; i < 3; i++) {
        if ((&self->mXMotion)[i] == 0) {
            f32 error = invDt * -*__vc__6NxVec3Fi(&relative.p, i);
            setLinAC__7D6JointFR18AxisConstraintPoolQ27D6Joint6EqTypeRC6NxVec3RC6NxVec3RC6NxVec3ffP20NxJointLimitSoftDescf(self, rows, 0, &arm0, &arm1, &rot0.getColumn(i), 0, error, self->mMaxForce, 0.01f);
        }
    }
    if (self->mHasLimitedLinear) {
        NxVec3 offset(0.0f, 0.0f, 0.0f);
        for (int i = 0; i < 3; i++) {
            if ((&self->mXMotion)[i] == 1) {
                offset += rot0.getColumn(i) * *__vc__6NxVec3Fi(&relative.p, i);
            }
        }
        f32 length = magnitude__6NxVec3CFv(&offset);
        f32 excess = length - self->mLinearLimit.value;
        f32 divisor = length == 0.0f ? 1e-5f : length;
        if (excess > 0.0f) {
            setLinAC__7D6JointFR18AxisConstraintPoolQ27D6Joint6EqTypeRC6NxVec3RC6NxVec3RC6NxVec3ffP20NxJointLimitSoftDescf(self, rows, 1, &arm0, &arm1, &(offset / divisor), &self->mLinearLimit, -excess * invDt,
                        self->mMaxForce, dt);
        }
    }

    // the locked angular axes
    int locked = 0;
    if (self->mTwistMotion == 0) {
        locked = 1;
    }
    if (self->mSwing1Motion == 0) {
        locked++;
    }
    if (self->mSwing2Motion == 0) {
        locked++;
    }
    if (locked >= 2) {
        if (self->mTwistMotion == 0) {
            setAngAC__7D6JointFR18AxisConstraintPoolQ27D6Joint6EqTypeRC6NxVec3ffP20NxJointLimitSoftDescf(self, rows, 0, &jacobian[0], 0, -2.0f * relative.q.x * invDt, self->mMaxTorque, 0.01f);
        }
        if (self->mSwing1Motion == 0) {
            setAngAC__7D6JointFR18AxisConstraintPoolQ27D6Joint6EqTypeRC6NxVec3ffP20NxJointLimitSoftDescf(self, rows, 0, &jacobian[1], 0, -2.0f * relative.q.y * invDt, self->mMaxTorque, 0.01f);
        }
        if (self->mSwing2Motion == 0) {
            setAngAC__7D6JointFR18AxisConstraintPoolQ27D6Joint6EqTypeRC6NxVec3ffP20NxJointLimitSoftDescf(self, rows, 0, &jacobian[2], 0, -2.0f * relative.q.z * invDt, self->mMaxTorque, 0.01f);
        }
    } else if (locked == 1) {
        if (self->mTwistMotion == 0) {
            NxQuat error = frame0.q.dot(frame1.q) < 0.0f ? __ml__6NxQuatCFRC6NxQuat(__nt__6NxQuatCFv(frame0.q), __mi__6NxQuatCFv(frame1.q))
                                                         : __ml__6NxQuatCFRC6NxQuat(__nt__6NxQuatCFv(frame0.q), frame1.q);
            setAngAC__7D6JointFR18AxisConstraintPoolQ27D6Joint6EqTypeRC6NxVec3ffP20NxJointLimitSoftDescf(self, rows, 0, &rot1.getColumn(0), 0, -2.0f * error.x * invDt, self->mMaxTorque, 0.01f);
        }
        if (self->mSwing1Motion == 0) {
            f32 error = invDt * -*__cl__7NxMat33Fii(&relativeRot, 2, 0);
            setAngAC__7D6JointFR18AxisConstraintPoolQ27D6Joint6EqTypeRC6NxVec3ffP20NxJointLimitSoftDescf(self, rows, 0, &__er__6NxVec3CFRC6NxVec3(rot1.getColumn(0), rot0.getColumn(2)), 0, error,
                        self->mMaxTorque, 0.01f);
        }
        if (self->mSwing2Motion == 0) {
            f32 error = invDt * -*__cl__7NxMat33Fii(&relativeRot, 1, 0);
            setAngAC__7D6JointFR18AxisConstraintPoolQ27D6Joint6EqTypeRC6NxVec3ffP20NxJointLimitSoftDescf(self, rows, 0, &__er__6NxVec3CFRC6NxVec3(rot1.getColumn(0), rot0.getColumn(1)), 0, error,
                        self->mMaxTorque, 0.01f);
        }
    }

    // the swing limits: about one axis (the other locked or free), or the elliptic cone
    if (self->mSwing1Motion == 1) {
        if (self->mSwing2Motion == 0) {
            f32 angle = swing.y / (1.0f + swing.w);
            if (angle < -self->mSwing1TanQuarter) {
                setAngAC__7D6JointFR18AxisConstraintPoolQ27D6Joint6EqTypeRC6NxVec3ffP20NxJointLimitSoftDescf(self, rows, 1, &__mi__6NxVec3CFv(&rot0.getColumn(1)), &self->mSwing1Limit,
                            invDt * -(-self->mSwing1TanQuarter - angle), self->mMaxTorque, dt);
            }
            if (angle > self->mSwing1TanQuarter) {
                setAngAC__7D6JointFR18AxisConstraintPoolQ27D6Joint6EqTypeRC6NxVec3ffP20NxJointLimitSoftDescf(self, rows, 1, &rot0.getColumn(1), &self->mSwing1Limit, invDt * (self->mSwing1TanQuarter - angle),
                            self->mMaxTorque, dt);
            }
        }
        if (self->mSwing2Motion == 2) {
            f32 sine = -*__cl__7NxMat33Fii(&relativeRot, 2, 0);
            f32 angle = sine /
                        (1.0f + NxMath::sqrt(*__cl__7NxMat33Fii(&relativeRot, 0, 0) * *__cl__7NxMat33Fii(&relativeRot, 0, 0) +
                                             *__cl__7NxMat33Fii(&relativeRot, 1, 0) * *__cl__7NxMat33Fii(&relativeRot, 1, 0)));
            if (angle < -self->mSwing1TanHalf) {
                setAngAC__7D6JointFR18AxisConstraintPoolQ27D6Joint6EqTypeRC6NxVec3ffP20NxJointLimitSoftDescf(self, rows, 1,
                            &__er__6NxVec3CFRC6NxVec3(__mi__6NxVec3CFv(&rot0.getColumn(2)), rot1.getColumn(0)), &self->mSwing1Limit,
                            invDt * -(-self->mSwing1TanHalf - angle), self->mMaxTorque, dt);
            }
            if (angle > self->mSwing1TanHalf) {
                setAngAC__7D6JointFR18AxisConstraintPoolQ27D6Joint6EqTypeRC6NxVec3ffP20NxJointLimitSoftDescf(self, rows, 1, &__er__6NxVec3CFRC6NxVec3(rot0.getColumn(2), rot1.getColumn(0)), &self->mSwing1Limit,
                            invDt * (self->mSwing1TanHalf - angle), self->mMaxTorque, dt);
            }
        }
    }
    if (self->mSwing2Motion == 1) {
        if (self->mSwing1Motion == 0) {
            f32 angle = swing.z / (1.0f + swing.w);
            if (angle < -self->mSwing2TanQuarter) {
                setAngAC__7D6JointFR18AxisConstraintPoolQ27D6Joint6EqTypeRC6NxVec3ffP20NxJointLimitSoftDescf(self, rows, 1, &__mi__6NxVec3CFv(&rot0.getColumn(2)), &self->mSwing2Limit,
                            invDt * -(-self->mSwing2TanQuarter - angle), self->mMaxTorque, dt);
            }
            if (angle > self->mSwing2TanQuarter) {
                setAngAC__7D6JointFR18AxisConstraintPoolQ27D6Joint6EqTypeRC6NxVec3ffP20NxJointLimitSoftDescf(self, rows, 1, &rot0.getColumn(2), &self->mSwing2Limit, invDt * (self->mSwing2TanQuarter - angle),
                            self->mMaxTorque, dt);
            }
        }
        if (self->mSwing1Motion == 2) {
            f32 sine = *__cl__7NxMat33Fii(&relativeRot, 1, 0);
            f32 angle = sine /
                        (1.0f + NxMath::sqrt(*__cl__7NxMat33Fii(&relativeRot, 0, 0) * *__cl__7NxMat33Fii(&relativeRot, 0, 0) +
                                             *__cl__7NxMat33Fii(&relativeRot, 2, 0) * *__cl__7NxMat33Fii(&relativeRot, 2, 0)));
            if (angle < -self->mSwing2TanHalf) {
                setAngAC__7D6JointFR18AxisConstraintPoolQ27D6Joint6EqTypeRC6NxVec3ffP20NxJointLimitSoftDescf(self, rows, 1, &__er__6NxVec3CFRC6NxVec3(rot0.getColumn(1), rot1.getColumn(0)), &self->mSwing2Limit,
                            invDt * -(-self->mSwing2TanHalf - angle), self->mMaxTorque, dt);
            }
            if (angle > self->mSwing2TanHalf) {
                setAngAC__7D6JointFR18AxisConstraintPoolQ27D6Joint6EqTypeRC6NxVec3ffP20NxJointLimitSoftDescf(self, rows, 1,
                            &__er__6NxVec3CFRC6NxVec3(__mi__6NxVec3CFv(&rot0.getColumn(1)), rot1.getColumn(0)), &self->mSwing2Limit,
                            invDt * (self->mSwing2TanHalf - angle), self->mMaxTorque, dt);
            }
        }
    }
    if (self->mSwing1Motion == 1 && self->mSwing2Motion == 1) {
        f32 y2 = swing.y * swing.y;
        f32 z2 = swing.z * swing.z;
        f32 m2 = y2 + z2;
        if (0.0f != m2) {
            y2 /= m2;
            z2 /= m2;
            f32 limit = self->mSwing1TanQuarter * self->mSwing2TanQuarter / (self->mSwing1TanQuarter * z2 + self->mSwing2TanQuarter * y2);
            f32 angle = NxMath::sqrt(m2) / (1.0f + swing.w);
            if (angle > limit) {
                NxJointLimitSoftDesc cone;
                cone.restitution = self->mSwing1Limit.restitution * z2 + self->mSwing2Limit.restitution * y2;
                if (0.0f != cone.restitution) {
                    cone.restitution = self->mSwing1Limit.restitution * self->mSwing2Limit.restitution / cone.restitution;
                }
                cone.spring = self->mSwing1Limit.spring * z2 + self->mSwing2Limit.spring * y2;
                if (0.0f != cone.spring) {
                    cone.spring = self->mSwing1Limit.spring * self->mSwing2Limit.spring / cone.spring;
                }
                cone.damping = self->mSwing1Limit.damping * z2 + self->mSwing2Limit.damping * y2;
                if (0.0f != cone.damping) {
                    cone.damping = self->mSwing1Limit.damping * self->mSwing2Limit.damping / cone.damping;
                }
                NxVec3 axis;
                axis = rot0.getColumn(1) * swing.y + rot0.getColumn(2) * swing.z;
                axis.normalize();
                setAngAC__7D6JointFR18AxisConstraintPoolQ27D6Joint6EqTypeRC6NxVec3ffP20NxJointLimitSoftDescf(self, rows, 1, &axis, &cone, invDt * (limit - angle), self->mMaxTorque, dt);
            }
        }
    }

    // the twist limits
    if (self->mTwistMotion == 1) {
        f32 angle = twist.x / (1.0f + twist.w);
        if (angle < self->mTwistLowTanQuarter) {
            setAngAC__7D6JointFR18AxisConstraintPoolQ27D6Joint6EqTypeRC6NxVec3ffP20NxJointLimitSoftDescf(self, rows, 1, &__mi__6NxVec3CFv(&rot1.getColumn(0)), &self->mTwistLimit.low,
                        invDt * -(self->mTwistLowTanQuarter - angle), self->mMaxTorque, dt);
        }
        if (angle > self->mTwistHighTanQuarter) {
            setAngAC__7D6JointFR18AxisConstraintPoolQ27D6Joint6EqTypeRC6NxVec3ffP20NxJointLimitSoftDescf(self, rows, 1, &rot1.getColumn(0), &self->mTwistLimit.high, invDt * (self->mTwistHighTanQuarter - angle),
                        self->mMaxTorque, dt);
        }
    }

    // the linear drives: a spring towards the target position, a motor at the target velocity
    NxJointDriveDesc* drive = self->mLinearDrive;
    for (int i = 0; i < 3; i++, drive++) {
        if ((&self->mXMotion)[i] != 0 && PxJointDriveGetType(drive) &&
            ((&self->mXMotion)[i] != 1 ||
             (!(*__vc__6NxVec3Fi(&self->mDriveLinearVelocity, i) < 0.0f && *__vc__6NxVec3Fi(&relative.p, i) < -self->mLinearLimit.value) &&
              !(*__vc__6NxVec3Fi(&self->mDriveLinearVelocity, i) > 0.0f && *__vc__6NxVec3Fi(&relative.p, i) > self->mLinearLimit.value)))) {
            AxisConstraint* row = (AxisConstraint*)jointAddRow(self, rows);
            f32 speed = absInline__6NxMathFf(*__vc__6NxVec3Fi(&self->mDriveLinearVelocity, i));
            f32 sign = -sign__6NxMathFf(*__vc__6NxVec3Fi(&self->mDriveLinearVelocity, i));
            if (PxJointDriveGetType(drive) & 1) {
                implicitSpring__14AxisConstraintFfffRfRf(&a, &b, drive->spring, drive->damping, dt);
                f32 error = invDt * (sign * (*__vc__6NxVec3Fi(&self->mDrivePosition, i) - *__vc__6NxVec3Fi(&relative.p, i)));
                init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3RC6NxVec3RC6NxVec3ffffR8Solvable((sAxisConstraintRow*)row, 1, body0, body1, &arm0, &arm1, &(rot0.getColumn(i) * sign),
                            self, error, self->mMaxForce, a, b);
            } else {
                axisConstraintInit((sAxisConstraintRow*)row, 1, body0, body1, &arm0, &arm1, &(rot0.getColumn(i) * sign),
                            self, 0.0f, drive->forceLimit);
            }
            if (PxJointDriveGetType(drive) & 2) {
                setTargetVelocity__14AxisConstraintFf((NxJointLimitSoftDesc*)row, speed);
                setBreakExempt__14AxisConstraintFv(row);
            }
        }
    }

    // the angular drives: the target orientation (the shorter way round) and the error from it
    NxQuat target = self->mDriveOrientation;
    if (target.w < 0.0f) {
        target *= -1.0f;
    }
    NxQuat goal = __ml__6NxQuatCFRC6NxQuat(frame0.q, target);
    if (goal.dot(frame1.q) < 0.0f) {
        goal.negate();
    }
    NxQuat error = __ml__6NxQuatCFRC6NxQuat(__nt__6NxQuatCFv(goal), frame1.q);
    NxVec3 driveJacobian[4];
    computeJwQ__FP6NxVec3RC6NxQuatRC6NxQuat(driveJacobian, goal, frame1.q);
    if ((self->mD6Flags & 1) & (self->mTwistMotion != 0) & (self->mSwing1Motion != 0) & (self->mSwing2Motion != 0)) {
        // the slerp drive
        if (PxJointDriveGetType(&self->mSlerpDrive) & 1) {
            NxVec3 position(error.x, error.y, error.z);
            NxQuat velocity;
            velocity.setWXYZ(0.0f, self->mDriveAngularVelocity.x, self->mDriveAngularVelocity.y, self->mDriveAngularVelocity.z);
            __as__6NxQuatFRC6NxQuat((NxJointLimitSoftDesc*)&velocity, (const NxJointLimitSoftDesc*)&__ml__6NxQuatCFRC6NxQuat(velocity, relative.q));
            __as__6NxQuatFRC6NxQuat((NxJointLimitSoftDesc*)&velocity,
                        (const NxJointLimitSoftDesc*)&__ml__6NxQuatCFRC6NxQuat(__nt__6NxQuatCFv(target), velocity));
            NxVec3 speed(velocity.x, velocity.y, velocity.z);
            implicitSpring__14AxisConstraintFfffRfRf(&a, &b, self->mSlerpDrive.spring, self->mSlerpDrive.damping, dt);
            axis = driveJacobian;
            for (int i = 0; i < 3; i++, axis++) {
                AxisConstraint* row = (AxisConstraint*)jointAddRow(self, rows);
                init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3fffR8Solvable((sAxisConstraintRow*)row, 3, body0, body1, axis, self,
                            invDt * (-2.0f * *__vc__6NxVec3Fi(&position, i)), a, b);
                if (PxJointDriveGetType(&self->mSlerpDrive) & 2) {
                    setTargetVelocity__14AxisConstraintFf((NxJointLimitSoftDesc*)row, *__vc__6NxVec3Fi(&speed, i));
                    setBreakExempt__14AxisConstraintFv(row);
                }
            }
        } else if (PxJointDriveGetType(&self->mSlerpDrive) & 2) {
            for (int i = 0; i < 3; i++) {
                AxisConstraint* row = (AxisConstraint*)jointAddRow(self, rows);
                f32 sign = sign__6NxMathFf(*__vc__6NxVec3Fi(&self->mDriveAngularVelocity, i));
                init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3ffR8Solvable((sAxisConstraintRow*)row, 2, body0, body1, &(rot0.getColumn(i) * sign), self, 0.0f,
                            self->mSlerpDrive.forceLimit);
                setTargetVelocity__14AxisConstraintFf((NxJointLimitSoftDesc*)row, sign * *__vc__6NxVec3Fi(&self->mDriveAngularVelocity, i));
                setBreakExempt__14AxisConstraintFv(row);
            }
        }
    } else {
        // the twist drive
        if (self->mTwistMotion != 0) {
            if (PxJointDriveGetType(&self->mTwistDrive) & 1) {
                NxVec3 goalAxis = NxMat33(goal).getColumn(0);
                NxQuat swingTo = RotationArc__FRC6NxVec3RC6NxVec3(&goalAxis, &rot1.getColumn(0));
                NxQuat alignedGoal = __ml__6NxQuatCFRC6NxQuat(swingTo, goal);
                NxQuat twistError = __ml__6NxQuatCFRC6NxQuat(__nt__6NxQuatCFv(frame1.q), alignedGoal);
                if (twistError.w < 0.0f) {
                    __as__6NxQuatFRC6NxQuat((NxJointLimitSoftDesc*)&twistError, (const NxJointLimitSoftDesc*)&__mi__6NxQuatCFv(twistError));
                }
                f32 angle = 2.0f * twistError.x;
                implicitSpring__14AxisConstraintFfffRfRf(&a, &b, self->mTwistDrive.spring, self->mTwistDrive.damping, dt);
                init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3fffR8Solvable(jointAddRow(self, rows), 3, body0, body1, &rot1.getColumn(0), self, angle * invDt, a, b);
            }
            if (PxJointDriveGetType(&self->mTwistDrive) & 2) {
                AxisConstraint* row = (AxisConstraint*)jointAddRow(self, rows);
                f32 sign = sign__6NxMathFf(self->mDriveAngularVelocity.x);
                init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3ffR8Solvable((sAxisConstraintRow*)row, 3, body0, body1, &(rot1.getColumn(0) * sign), self, 0.0f,
                            self->mTwistDrive.forceLimit);
                setTargetVelocity__14AxisConstraintFf((NxJointLimitSoftDesc*)row, sign * self->mDriveAngularVelocity.x);
                setBreakExempt__14AxisConstraintFv(row);
            }
        }
        // the swing drives
        for (int i = 1; i <= 2; i++) {
            if ((&self->mXMotion)[3 + i] != 0) {
                if (PxJointDriveGetType(&self->mSwingDrive) & 1) {
                    implicitSpring__14AxisConstraintFfffRfRf(&a, &b, self->mSwingDrive.spring, self->mSwingDrive.damping, dt);
                    NxVec3 goalAxis = NxMat33(__ml__6NxQuatCFRC6NxQuat(frame0.q, target)).getColumn(0);
                    f32 d = goalAxis.dot(rot1.getColumn(i == 1 ? 2 : 1));
                    sign = i == 1 ? -1 : 1;
                    init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3fffR8Solvable(jointAddRow(self, rows), 3, body0, body1, &rot1.getColumn(i), self, invDt * (d * sign), a, b);
                }
                if (PxJointDriveGetType(&self->mSwingDrive) & 2) {
                    AxisConstraint* row = (AxisConstraint*)jointAddRow(self, rows);
                    f32 sign = sign__6NxMathFf(*__vc__6NxVec3Fi(&self->mDriveAngularVelocity, i));
                    init__14AxisConstraintFQ214AxisConstraint19eAxisConstraintTypeP10SolverBodyP10SolverBodyRC6NxVec3ffR8Solvable((sAxisConstraintRow*)row, 3, body0, body1, &(rot0.getColumn(i) * sign), self, 0.0f,
                                self->mSwingDrive.forceLimit);
                    setTargetVelocity__14AxisConstraintFf((NxJointLimitSoftDesc*)row, sign * *__vc__6NxVec3Fi(&self->mDriveAngularVelocity, i));
                    setBreakExempt__14AxisConstraintFv(row);
                }
            }
        }
    }

    // the projection's row: the frames' axes 2 in world space
    if ((self->mD6Flags & 2) && self->mBody[0] && self->mBody[1]) {
        bodyLocalToWorldVector(self->mBody[0], *jointGetFrameAxis(self, 0), &self->mGearAxis0);
        bodyLocalToWorldVector(self->mBody[1], *jointGetFrameAxis(self, 1), &self->mGearAxis1);
        projected = true;
    }
    if (projected) {
        initCallbackRow__14AxisConstraintFP8SolvableP10SolverBodyP10SolverBody((AxisConstraint*)jointAddRow(self, rows), self, (SolverBodyData*)body0, (SolverBodyData*)body1);
    }
}

// the D6 joint's projection of `body`: the frames brought up to date; for a joint with projection:
// body 1's pose relative to body 0's (through the joint frames) with its locked axes' translation kept, the
// limited axes' translation clamped to the linear limit, the part beyond the projection distance moved back,
// the twist clamped to its limits and the swing to its cone; the result made body `body`'s pose. An NxMat33 of
// the relative rotation is made and destroyed unused.
extern "C" void d6JointProjectBody(D6Joint* self, Body* body)
{
    f32 m2;
    f32 limit;
    f32 inv;
    checkBodySpaceFrames__5JointCFv(self);
    if (self->mProjectionMode) {
        NxQP frame0 = __ct__4NxQPFv();
        NxQP frame1 = __ct__4NxQPFv();
        if (self->mAllLocked) {
            frame0 = NxQP(jointFrameQuatInverse(self, 0), self->mLockedOffset);
            frame1 = NxQP(jointFrameQuatInverse(self, 1), NxVec3(0.0f));
        } else {
            frame0 = NxQP(jointFrameQuatInverse(self, 0), *jointGetFrameOrigin(self, 0));
            frame1 = NxQP(jointFrameQuatInverse(self, 1), *jointGetFrameOrigin(self, 1));
        }
        NxQP global0 = __ml__4NxQPCFRC4NxQP(getBodyPosAndQuat__FP4Body(self->mBody[0]), frame0);
        NxQP global1 = __ml__4NxQPCFRC4NxQP(getBodyPosAndQuat__FP4Body(self->mBody[1]), frame1);
        NxQP relative = __ml__4NxQPCFRC4NxQP(__nt__4NxQPCFv(global0), global1);
        if (relative.q.w < 0.0f) {
            relative.q *= -1.0f;
        }
        NxQP projected = relative;
        NxMat33 rotation(relative.q);

        NxVec3 offset(0.0f, 0.0f, 0.0f);
        for (int i = 0; i < 3; i++) {
            if ((&self->mXMotion)[i] == 1) {
                *__vc__6NxVec3Fi(&offset, i) = *__vc__6NxVec3Fi(&relative.p, i);
            }
        }
        if (0.0f == self->mLinearLimit.spring &&
            ((const IceMaths::Point&)offset).SquareMagnitude() > self->mLinearLimit.value * self->mLinearLimit.value) {
            offset *= self->mLinearLimit.value / magnitude__6NxVec3CFv(&offset);
        }
        for (int i = 0; i < 3; i++) {
            if ((&self->mXMotion)[i] == 2) {
                *__vc__6NxVec3Fi(&offset, i) = *__vc__6NxVec3Fi(&relative.p, i);
            }
        }
        NxVec3 error = offset - relative.p;
        if (((const IceMaths::Point&)error).SquareMagnitude() > self->mProjectionDistance * self->mProjectionDistance) {
            f32 length = magnitude__6NxVec3CFv(&error);
            error *= (length - self->mProjectionDistance) / length;
            projected.p += error;
        }

        NxQuat swing;
        NxQuat twist;
        separateSwingTwist__FRC6NxQuatR6NxQuatR6NxQuat(&relative.q, &swing, &twist);
        f32 s;
        f32 c;
        if (self->mTwistMotion != 2) {
            f32 angle = PxTanHalfAngle(twist.x, twist.w);
            f32 low;
            f32 high;
            if (self->mTwistMotion == 0) {
                high = self->mProjectionAngleTanQuarter;
                low = -high;
            } else {
                if (0.0f != self->mTwistLimit.low.spring) {
                    low = -1.0f;
                } else {
                    low = addTan(self->mTwistLowTanQuarter, -self->mProjectionAngleTanQuarter);
                }
                if (0.0f != self->mTwistLimit.high.spring) {
                    high = 1.0f;
                } else {
                    high = addTan(self->mTwistHighTanQuarter, self->mProjectionAngleTanQuarter);
                }
            }
            if (angle < low) {
                getSinCosHalfAngle(low, s, c);
                twist.setWXYZ(c, s, 0.0f, 0.0f);
            }
            if (angle > high) {
                getSinCosHalfAngle(high, s, c);
                twist.setWXYZ(c, s, 0.0f, 0.0f);
            }
        }
        if (self->mSwing1Motion == 0 && self->mSwing2Motion == 0) {
            f32 m = NxMath::sqrt(swing.y * swing.y + swing.z * swing.z);
            if (m / (1.0f + swing.w) > self->mProjectionAngleTanQuarter) {
                getSinCosHalfAngle(self->mProjectionAngleTanQuarter, s, c);
                swing.setWXYZ(c, 0.0f, swing.y * (s / m), swing.z * (s / m));
            }
        } else if (self->mSwing1Motion == 0) {
            f32 m = NxMath::sqrt(swing.z * swing.z + swing.w * swing.w);
            if (0.0f != m) {
                f32 inv = 1.0f / m;
                s = swing.z * inv;
                c = swing.w * inv;
                swing.setWXYZ(c, 0.0f, 0.0f, s);
                if (self->mSwing2Motion == 1 && 0.0f == self->mSwing2Limit.spring) {
                    f32 t = s / (1.0f + c);
                    f32 limit = addTan(self->mSwing2TanQuarter, self->mProjectionAngleTanQuarter);
                    if (t < -limit) {
                        getSinCosHalfAngle(-limit, s, c);
                        swing.setWXYZ(c, 0.0f, 0.0f, s);
                    }
                    if (t > limit) {
                        getSinCosHalfAngle(limit, s, c);
                        swing.setWXYZ(c, 0.0f, 0.0f, s);
                    }
                }
            }
        } else if (self->mSwing2Motion == 0) {
            f32 m = NxMath::sqrt(swing.y * swing.y + swing.w * swing.w);
            if (0.0f != m) {
                f32 inv = 1.0f / m;
                s = swing.y * inv;
                c = swing.w * inv;
                swing.setWXYZ(c, 0.0f, s, 0.0f);
                if (self->mSwing1Motion == 1 && 0.0f == self->mSwing1Limit.spring) {
                    f32 t = s / (1.0f + c);
                    f32 limit = addTan(self->mSwing1TanQuarter, self->mProjectionAngleTanQuarter);
                    if (t < -limit) {
                        getSinCosHalfAngle(-limit, s, c);
                        swing.setWXYZ(c, 0.0f, s, 0.0f);
                    }
                    if (t > limit) {
                        getSinCosHalfAngle(limit, s, c);
                        swing.setWXYZ(c, 0.0f, s, 0.0f);
                    }
                }
            }
        } else if (self->mSwing1Motion == 1 && self->mSwing2Motion == 1 && 0.0f == self->mSwing1Limit.spring &&
                   0.0f == self->mSwing2Limit.spring) {
            f32 y2 = swing.y * swing.y;
            f32 z2 = swing.z * swing.z;
            m2 = y2 + z2;
            if (0.0f != m2) {
                inv = 1.0f / m2;
                limit = addTan(self->mSwing1TanQuarter * self->mSwing2TanQuarter /
                                       (inv * (self->mSwing1TanQuarter * z2) + inv * (self->mSwing2TanQuarter * y2)),
                                   self->mProjectionAngleTanQuarter);
                f32 m = NxMath::sqrt(m2);
                if (m / (1.0f + swing.w) > limit) {
                    getSinCosHalfAngle(limit, s, c);
                    swing.setWXYZ(c, 0.0f, swing.y * (s / m), swing.z * (s / m));
                }
            }
        }
        __as__6NxQuatFRC6NxQuat((NxJointLimitSoftDesc*)&projected.q, (const NxJointLimitSoftDesc*)&__ml__6NxQuatCFRC6NxQuat(swing, twist));

        NxQP result = body == self->mBody[1]
                                    ? __ml__4NxQPCFRC4NxQP(__ml__4NxQPCFRC4NxQP(global0, projected), __nt__4NxQPCFv(frame1))
                                    : __ml__4NxQPCFRC4NxQP(__ml__4NxQPCFRC4NxQP(global1, __nt__4NxQPCFv(projected)), __nt__4NxQPCFv(frame0));
        result.q.normalize();
        jointProjMoveTo__4BodyFRC6NxVec3RC6NxQuat(body, &result.p, &result.q);
    }
}

extern "C" void visualize__7D6JointFRQ212NxFoundation15DebugRenderable(D6Joint*) {}

extern "C" void setFlags__7D6JointFUi(D6Joint* self, u32 flags)
{
    self->mD6Flags = flags;
}

extern "C" u32 getFlags__7D6JointCFv(D6Joint* self)
{
    return self->mD6Flags;
}

extern "C" u32 getLinMotion__7D6JointCFUi(D6Joint* self, u32 axis)
{
    return (&self->mXMotion)[axis];
}

extern "C" u32 getAngMotion__7D6JointCFUi(D6Joint* self, u32 axis)
{
    return (&self->mTwistMotion)[axis];
}

// the soft limits (linear, swing 1, swing 2, the twist pair)
extern "C" NxJointLimitSoftDesc getLinearLimit__7D6JointCFv(D6Joint* self)
{
    return self->mLinearLimit;
}

extern "C" NxJointLimitSoftDesc getSwing1Limit__7D6JointCFv(D6Joint* self)
{
    return self->mSwing1Limit;
}

extern "C" NxJointLimitSoftDesc getSwing2Limit__7D6JointCFv(D6Joint* self)
{
    return self->mSwing2Limit;
}

extern "C" NxJointLimitSoftPairDesc getTwistLimit__7D6JointCFv(D6Joint* self)
{
    return self->mTwistLimit;
}

// the drives (linear per axis, swing, twist, slerp)
extern "C" NxJointDriveDesc getLinDrive__7D6JointCFUi(D6Joint* self, u32 axis)
{
    return self->mLinearDrive[axis];
}

extern "C" NxJointDriveDesc getSwingDrive__7D6JointCFv(D6Joint* self)
{
    return self->mSwingDrive;
}

extern "C" NxJointDriveDesc getTwistDrive__7D6JointCFv(D6Joint* self)
{
    return self->mTwistDrive;
}

extern "C" NxJointDriveDesc getSlerpDrive__7D6JointCFv(D6Joint* self)
{
    return self->mSlerpDrive;
}

// the drive target pose
extern "C" void getDrivePQ__7D6JointCFR6NxVec3R6NxQuat(D6Joint* self, NxVec3& position, NxQuat& orientation)
{
    position = self->mDrivePosition;
    orientation = self->mDriveOrientation;
}

// the drive target velocities
extern "C" void getDriveVel__7D6JointCFR6NxVec3R6NxVec3(D6Joint* self, NxVec3& linear, NxVec3& angular)
{
    linear = self->mDriveLinearVelocity;
    angular = self->mDriveAngularVelocity;
}

extern "C" void getProjectionParams__7D6JointCFRfRf(D6Joint* self, f32& distance, f32& angle)
{
    distance = self->mProjectionDistance;
    angle = self->mProjectionAngle;
}

// the gear ratio
extern "C" f32 d6JointGetGearRatio(D6Joint* self)
{
    return self->mGearRatio;
}

extern "C" void setGearRatio__7D6JointFf(D6Joint* self, f32 ratio)
{
    self->mGearRatio = ratio;
}

extern "C" void setProjectionParams__7D6JointFff(D6Joint* self, f32 distance, f32 angle)
{
    self->mProjectionDistance = distance;
    self->mProjectionAngle = angle;
}

// the drive target velocities
extern "C" void setDriveVel__7D6JointFRC6NxVec3RC6NxVec3(D6Joint* self, const NxVec3& linear, const NxVec3& angular)
{
    self->mDriveLinearVelocity = linear;
    self->mDriveAngularVelocity = angular;
}

// the drive target pose
extern "C" void setDrivePQ__7D6JointFRC6NxVec3RC6NxQuat(D6Joint* self, const NxVec3& position, const NxQuat& orientation)
{
    self->mDrivePosition = position;
    self->mDriveOrientation = orientation;
}

// the drives
extern "C" void setSlerpDrive__7D6JointFRC16NxJointDriveDesc(D6Joint* self, const NxJointDriveDesc& drive)
{
    self->mSlerpDrive = drive;
}

extern "C" void setTwistDrive__7D6JointFRC16NxJointDriveDesc(D6Joint* self, const NxJointDriveDesc& drive)
{
    self->mTwistDrive = drive;
}

extern "C" void setSwingDrive__7D6JointFRC16NxJointDriveDesc(D6Joint* self, const NxJointDriveDesc& drive)
{
    self->mSwingDrive = drive;
}

extern "C" void setLinDrive__7D6JointFUiRC16NxJointDriveDesc(D6Joint* self, u32 axis, const NxJointDriveDesc& drive)
{
    self->mLinearDrive[axis] = drive;
}

// the soft limits
extern "C" void setTwistLimit__7D6JointFRC24NxJointLimitSoftPairDesc(D6Joint* self, const NxJointLimitSoftPairDesc& limit)
{
    self->mTwistLimit = limit;
}

extern "C" void setSwing2Limit__7D6JointFRC20NxJointLimitSoftDesc(D6Joint* self, const NxJointLimitSoftDesc& limit)
{
    self->mSwing2Limit = limit;
}

extern "C" void setSwing1Limit__7D6JointFRC20NxJointLimitSoftDesc(D6Joint* self, const NxJointLimitSoftDesc& limit)
{
    self->mSwing1Limit = limit;
}

extern "C" void setLinearLimit__7D6JointFRC20NxJointLimitSoftDesc(D6Joint* self, const NxJointLimitSoftDesc& limit)
{
    self->mLinearLimit = limit;
}

extern "C" void setAngMotion__7D6JointFUiRC15NxD6JointMotion(D6Joint* self, u32 axis, const u32& motion)
{
    (&self->mTwistMotion)[axis] = motion;
}

extern "C" void setLinMotion__7D6JointFUiRC15NxD6JointMotion(D6Joint* self, u32 axis, const u32& motion)
{
    (&self->mXMotion)[axis] = motion;
}

extern "C" f32 d6JointGetGearRatioViaNv(u8* base)
{
    return d6JointGetGearRatio(d6Joint(base));
}

extern "C" void d6JointSetDriveAngularVelocityViaNv(u8* base, const NxVec3& v)
{
    setDriveAngularVelocity__7D6JointFRC6NxVec3(d6Joint(base), v);
}

extern "C" void d6JointSetDriveLinearVelocityViaNv(u8* base, const NxVec3& v)
{
    setDriveLinearVelocity__7D6JointFRC6NxVec3(d6Joint(base), v);
}

extern "C" void d6JointSetDriveQViaNv(u8* base, const NxQuat& q)
{
    setDriveQ__7D6JointFRC6NxQuat(d6Joint(base), q);
}

extern "C" void d6JointSetDrivePViaNv(u8* base, const NxVec3& v)
{
    setDriveP__7D6JointFRC6NxVec3(d6Joint(base), v);
}

extern "C" void d6JointGetProjectionParamsViaNv(u8* base, f32& distance, f32& angle)
{
    getProjectionParams__7D6JointCFRfRf(d6Joint(base), distance, angle);
}

extern "C" void d6JointGetDriveVelViaNv(u8* base, NxVec3& linear, NxVec3& angular)
{
    getDriveVel__7D6JointCFR6NxVec3R6NxVec3(d6Joint(base), linear, angular);
}

extern "C" void d6JointGetDrivePQViaNv(u8* base, NxVec3& position, NxQuat& orientation)
{
    getDrivePQ__7D6JointCFR6NxVec3R6NxQuat(d6Joint(base), position, orientation);
}

extern "C" NxJointDriveDesc d6JointGetSlerpDriveViaNv(u8* base)
{
    return getSlerpDrive__7D6JointCFv(d6Joint(base));
}

extern "C" NxJointDriveDesc d6JointGetTwistDriveViaNv(u8* base)
{
    return getTwistDrive__7D6JointCFv(d6Joint(base));
}

extern "C" NxJointDriveDesc d6JointGetSwingDriveViaNv(u8* base)
{
    return getSwingDrive__7D6JointCFv(d6Joint(base));
}

extern "C" NxJointDriveDesc d6JointGetLinDriveViaNv(u8* base, u32 axis)
{
    return getLinDrive__7D6JointCFUi(d6Joint(base), axis);
}

extern "C" NxJointLimitSoftPairDesc d6JointGetTwistLimitViaNv(u8* base)
{
    return getTwistLimit__7D6JointCFv(d6Joint(base));
}

extern "C" NxJointLimitSoftDesc d6JointGetSwing2LimitViaNv(u8* base)
{
    return getSwing2Limit__7D6JointCFv(d6Joint(base));
}

extern "C" NxJointLimitSoftDesc d6JointGetSwing1LimitViaNv(u8* base)
{
    return getSwing1Limit__7D6JointCFv(d6Joint(base));
}

extern "C" NxJointLimitSoftDesc d6JointGetLinearLimitViaNv(u8* base)
{
    return getLinearLimit__7D6JointCFv(d6Joint(base));
}

extern "C" u32 d6JointGetAngMotionViaNv(u8* base, u32 axis)
{
    return getAngMotion__7D6JointCFUi(d6Joint(base), axis);
}

extern "C" u32 d6JointGetLinMotionViaNv(u8* base, u32 axis)
{
    return getLinMotion__7D6JointCFUi(d6Joint(base), axis);
}

extern "C" u32 d6JointGetFlagsViaNv(u8* base)
{
    return getFlags__7D6JointCFv(d6Joint(base));
}

extern "C" void d6JointSetFlagsViaNv(u8* base, u32 flags)
{
    setFlags__7D6JointFUi(d6Joint(base), flags);
}

extern "C" void d6JointReleaseViaNv(u8* base)
{
    d6JointRelease(d6Joint(base));
}

extern "C" void d6JointLoadFromDescViaNv(u8* base, void* a, void* b)
{
    loadFromDesc__7D6JointFRC11NvJointDescRC13NvJointD6Desc(d6Joint(base), *(const NvJointDesc*)a, *(const sD6JointCoreDesc*)b);
}

extern "C" const void* __vt__7D6Joint[] = {
    0, 0, 0, 0, (void*)solve__7D6JointFf, (void*)zeroBias__7D6JointFv, (void*)notifyMaxForceExceeded__5JointFPvf, (void*)applyImpulse__5JointFR6NxVec3ff, 0,
    0, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC20NvJointPrismaticDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointCylindricalDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC22NvJointPointOnLineDesc,
    (void*)loadFromDesc__7NvJointFRC11NvJointDescRC23NvJointPointOnPlaneDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC16NvJointFixedDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC19NvJointRevoluteDesc,
    (void*)loadFromDesc__7NvJointFRC11NvJointDescRC21NvJointSphereicalDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC19NvJointDistanceDesc, (void*)loadFromDesc__7NvJointFRC11NvJointDescRC17NvJointPulleyDesc,
    (void*)d6JointLoadFromDescViaNv, (void*)d6JointReleaseViaNv, (void*)jointGetSceneViaNv, (void*)jointSetNpJointViaNv, (void*)jointGetNpJointViaNv,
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
    (void*)d6JointSetFlagsViaNv, (void*)d6JointGetFlagsViaNv, (void*)jointSetTwistSpringViaNv, (void*)jointSetSwingSpringViaNv, (void*)jointSetJointSpringViaNv,
    (void*)jointGetTwistSpringViaNv, (void*)jointGetSwingSpringViaNv, (void*)jointGetJointSpringViaNv, (void*)jointSetSwingAxisViaNv, (void*)jointGetSwingAxisViaNv,
    (void*)jointSetProjectionDistanceViaNv, (void*)jointGetProjectionDistanceViaNv, (void*)d6JointGetLinMotionViaNv, (void*)d6JointGetAngMotionViaNv, (void*)d6JointGetLinearLimitViaNv,
    (void*)d6JointGetSwing1LimitViaNv, (void*)d6JointGetSwing2LimitViaNv, (void*)d6JointGetTwistLimitViaNv, (void*)d6JointGetLinDriveViaNv, (void*)d6JointGetSwingDriveViaNv,
    (void*)d6JointGetTwistDriveViaNv, (void*)d6JointGetSlerpDriveViaNv, (void*)d6JointGetDrivePQViaNv, (void*)d6JointGetDriveVelViaNv, (void*)d6JointGetProjectionParamsViaNv,
    (void*)d6JointSetDrivePViaNv, (void*)d6JointSetDriveQViaNv, (void*)d6JointSetDriveLinearVelocityViaNv, (void*)d6JointSetDriveAngularVelocityViaNv, (void*)d6JointGetGearRatioViaNv,
    (void*)getBody__10ConstraintFUi, (void*)visualize__7D6JointFRQ212NxFoundation15DebugRenderable, (void*)getFrameP__5JointFUi, (void*)getFrameQ__5JointFUi,
    (void*)setFrameP__5JointFUiRC6NxVec3, (void*)setFrameQ__5JointFUiRC6NxQuat,
    (void*)setFrame__5JointFUiRC6NxVec3RC6NxQuat, (void*)loadFromDesc__5JointFRC11NvJointDesc, (void*)jointSetMaxDistance,
    (void*)jointSetMinDistance, (void*)jointSetDistanceFlags, (void*)jointGetMaxDistance, (void*)jointGetMinDistance, (void*)jointGetDistanceFlags,
    (void*)getBreakForce__5JointCFRfRf, (void*)setBreakForce__5JointFff, (void*)jointSetPulley, (void*)jointSetTargetDistance,
    (void*)jointSetStiffness, (void*)jointSetRatio, (void*)jointGetPulley, (void*)jointGetTargetDistance, (void*)jointGetStiffness,
    (void*)jointGetRatio, (void*)jointSetLimits, (void*)jointGetLimits, (void*)jointSetMotor, (void*)jointGetMotor,
    (void*)jointSetSpring, (void*)jointGetSpring, (void*)jointSetProjection, (void*)jointGetProjection, (void*)jointGetAngleExternal,
    (void*)jointSetSphereTwistLimit, (void*)jointGetSphereTwistLimit, (void*)jointSetSwingLimit, (void*)jointGetSwingLimit, (void*)jointSetTwistSpring,
    (void*)jointSetSwingSpring, (void*)jointSetJointSpring, (void*)jointGetTwistSpring, (void*)jointGetSwingSpring, (void*)jointGetJointSpring,
    (void*)jointSetSwingAxis, (void*)jointGetSwingAxis, (void*)jointSetProjectionDistance, (void*)jointGetProjectionDistance,
    (void*)setLinMotion__7D6JointFUiRC15NxD6JointMotion, (void*)getLinMotion__7D6JointCFUi,
    (void*)setAngMotion__7D6JointFUiRC15NxD6JointMotion, (void*)getAngMotion__7D6JointCFUi, (void*)setLinearLimit__7D6JointFRC20NxJointLimitSoftDesc,
    (void*)setSwing1Limit__7D6JointFRC20NxJointLimitSoftDesc, (void*)setSwing2Limit__7D6JointFRC20NxJointLimitSoftDesc, (void*)setTwistLimit__7D6JointFRC24NxJointLimitSoftPairDesc, (void*)getLinearLimit__7D6JointCFv, (void*)getSwing1Limit__7D6JointCFv,
    (void*)getSwing2Limit__7D6JointCFv, (void*)getTwistLimit__7D6JointCFv, (void*)setLinDrive__7D6JointFUiRC16NxJointDriveDesc, (void*)getLinDrive__7D6JointCFUi, (void*)setSwingDrive__7D6JointFRC16NxJointDriveDesc,
    (void*)getSwingDrive__7D6JointCFv, (void*)setTwistDrive__7D6JointFRC16NxJointDriveDesc, (void*)getTwistDrive__7D6JointCFv, (void*)setSlerpDrive__7D6JointFRC16NxJointDriveDesc, (void*)getSlerpDrive__7D6JointCFv,
    (void*)setFlags__7D6JointFUi, (void*)getFlags__7D6JointCFv, (void*)setDrivePQ__7D6JointFRC6NxVec3RC6NxQuat, (void*)getDrivePQ__7D6JointCFR6NxVec3R6NxQuat,
    (void*)setDriveVel__7D6JointFRC6NxVec3RC6NxVec3, (void*)getDriveVel__7D6JointCFR6NxVec3R6NxVec3, (void*)setProjectionParams__7D6JointFff,
    (void*)getProjectionParams__7D6JointCFRfRf, (void*)setDriveP__7D6JointFRC6NxVec3, (void*)setDriveQ__7D6JointFRC6NxQuat, (void*)setDriveLinearVelocity__7D6JointFRC6NxVec3,
    (void*)setDriveAngularVelocity__7D6JointFRC6NxVec3, (void*)setGearRatio__7D6JointFf, (void*)d6JointGetGearRatio, (void*)getState__5JointFv,
    (void*)setLimitPoint__5JointFR6NxVec3i, (void*)getLimitPoint__5JointFR6NxVec3,
    (void*)addLimitPlane__5JointFRC6NxVec3R6NxVec3, (void*)purgeLimitPlanes__5JointFv,
    (void*)resetLimitPlaneIterator__5JointFv, (void*)hasMoreLimitPlanes__5JointFv,
    (void*)getNextLimitPlane__5JointFR6NxVec3Rf, (void*)getType__5JointFv, (void*)getNextInScene__5JointFv,
    (void*)notifyMaxForceExceeded__5JointFPvf, (void*)__dt__7D6JointFv, (void*)d6JointAddRows, (void*)processLimitsToAxisConstraints__5JointFPvf,
    (void*)d6JointProjectBody, (void*)comShiftUpdate__7D6JointFv, (void*)applyImpulse__5JointFR6NxVec3ff, (void*)breakJoint__5JointFv,
    (void*)setPublicFlags__5JointFUi, (void*)getPublicFlags__5JointCFv, (void*)getScene__5JointFv,
    (void*)setNpJoint__5JointFP7NpJoint, (void*)jointGetNpJoint, (void*)setProjectionMode__5JointF21NxJointProjectionMode,
    (void*)getProjectionMode__5JointFv, (void*)d6JointRelease, (void*)loadFromDesc__7D6JointFRC11NvJointDescRC13NvJointD6Desc, (void*)d6JointOperatorJoint,
    (void*)d6JointGetJoint, (void*)d6JointIsD6Joint, (void*)solve__7D6JointFf, (void*)zeroBias__7D6JointFv, 0,
};
