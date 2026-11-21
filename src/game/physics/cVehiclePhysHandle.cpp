// The vehicle physics handle
#include "game/physics/cPhysHandle.h"
#include "game/collision_box_calls.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/physics/physHandleCalls.h"

f32 kVehicleRestSlowSpeed = 1.5f;
f32 kVehicleRestSlowSpin = 0.001f;
f32 kVehicleRestSlowChange = 0.1f;
f32 kVehicleRestSlowSpinY = 0.02f;
f32 kVehicleRestSlowSpinXZ = 0.015f;
f32 kVehicleRestFastSpeed = 5.0f;
f32 kVehicleRestSpinningSpin = 0.2f;
f32 kVehicleRestFastChange = 2.0f;
f32 kVehicleRestSpinningY = 0.3f;
f32 kVehicleRestSpinningXZ = 0.2f;
f32 kVehicleLaunchRiseLimit = 2.0f;
f32 kVehicleLaunchSideLimit = 1.0f;
f32 kVehicleLaunchSideKeep = 0.95f;
f32 kVehicleAngularDampScale = 0.75f;
f32 kVehicleRestSettleDamping[2] = {0.75f, 0.0f};

#include "game/physics/physVecHelpers.h"
#include "game/cCutsceneSkip.h"
#include "game/cDestroyableObject.h"
#include "game/cPlayerAim.h"

cVehiclePhysHandle::cVehiclePhysHandle()
    : mbGrounded(1), mbForceApplied(0), mWheelSpanZ(2.0f), mWheelSpanX(2.0f), mSteerScale(1.0f), mbSlowCommand(0), mbCanSteer(1), mbAmphibious(0), mbAtRest(0),
      mCount(0) {
    for (int i = 0; i < 12; i++) {
        mpItems[i] = 0;
    }
    mbAllWheelsInContact = 1;
    mAngularDampFrames = 0;
    mTipped = 0;
    mpSet = &mSet;
}

cVehiclePhysHandle::~cVehiclePhysHandle() {
    release();
}

// operator delete of the vehicle class
void cVehiclePhysHandle::operator delete(void* object) {
    physicsFree(object, 0);
}

void cVehiclePhysHandle::release() {
    for (u32 i = 0; i < 12; i++) {
        if (mpItems[i]) {
            mpItems[i]->release();
            delete mpItems[i];
            mpItems[i] = 0;
        }
    }
    mContactCount = 0;
    physHandleReleaseContainers(this);
}

extern "C" u32 physVehicleSetUp(cVehiclePhysHandle* self, void* owner, const sVehiclePhysDesc* desc, cEngineHit* world, int param, f32 x, f32 y, f32 z) {   // param: not read
    f32 px = x;
    f32 py = y;
    f32 pz = z;
    self->mpStepper = world;
    self->mpHeightTilePool = owner;
    if (!self->mbContainersRead) {
        return 0;
    }
    if (self->mValid) {
        return 1;
    }
    self->mValid = 1;
    self->mMass = (desc->mMass[0] + desc->mMass[1] + desc->mMass[2]) * physGetMassScale(self);
    psCopyVec4(&self->mPosition, &desc->mPosition);
    psCopyVec4(&self->mSizeX, &desc->mSize);
    self->mMaxAngularVelocity = desc->mFriction;
    self->mLinearDamping = desc->mLongSlip;
    self->mAngularDamping = desc->mLatSlip;
    self->mPushScale = desc->mPushScale;
    self->mPushResistance = desc->mRammingResistance;
    self->mLateralDamping = desc->mLateralDamping;
    if (!physBuildVehicleContainersFromDesc(self, px, py, pz, world, desc)) {
        self->release();
        self->mValid = 0;
        return 0;
    }
    self->mTeam = desc->mTeam;
    self->disable();
    bodyTrackerSetBody(&self->mTracker, self->mpSet->mA.mpBody);
    self->mRecs[0].mKind = 6;
    self->mRecs[1].mpOwner = self;
    self->mRecs[0].mpOwner = self;
    self->mpSet->mA.broadcast(self->mRecs);
    if (self->mpSet->mCountB) {
        self->mpSet->mB.broadcast(self->mRecs);
    }
    if (self->mpSet->mCountC) {
        self->mpSet->mC.broadcast(self->mRecs);
    }
    f32 one = 1.0f;
    for (int i = 0; i < self->mCount; i++) {
        const sVector4* offset = self->mpItems[i]->getOffset();
        f32 b = offset->y;
        f32 fb = __fabsf(b);
        f32 a = offset->x;
        f32 fa = __fabsf(a);
        if (fb > fa) {
            self->mRecs[1].mSlipRatio = __fabsf(a / b);
        }
        self->mpItems[i]->setOwner(self);
        self->mpItems[i]->attachRecord(one);
    }
    self->mCollisionGroup = desc->mRevision;
    return 1;
}

// the container's body
cEngineBody* sPhysShapeGroup::getBody() const {
    return mpBody;
}

// clears the contact flag of every item
extern "C" void physVehicleClearWheelContacts(cVehiclePhysHandle* self) {
    for (u32 i = 0; i < self->mCount; i++) {
        self->mpItems[i]->setContact(0);
    }
}

// the vector library's operators
static inline sVector4 scaledByA(const sVector4& v, f32 s) {
    sVector4 result = vec4Scale(v, s);
    return result;
}

static inline sVector4 scaledByB(const sVector4& v, f32 s) {
    sVector4 result = vec4ScaleInto(v, s);
    return result;
}

static inline sVector4 sumOf(const sVector4& a, const sVector4& b) {
    sVector4 result = vec3Add(a, b);
    return result;
}

// takes the vehicle's body A one step: reads the items' state, limits the velocity (a jump
// of the vertical part, a speed over 15 in the air, the sideways part of the push), settles the body when it hardly moves and
// stores the new velocities and the pose in the handle
void cVehiclePhysHandle::updateBodyState() {
    cEngineBody* body = mpSet->mA.getBody();
    sVector4 negatedLinear = vectorNegate3(mLinearVelocity);
    sVector4 negatedAngular = vectorNegate3(mAngularVelocity);
    bool allReady = true;
    mbAllWheelsInContact = 1;
    u32 free = 0;
    for (u32 i = 0; i < mCount; i++) {
        if (physIsInWater(this)) {
            mpItems[i]->setContact(1);
            allReady = false;
        } else if (mpItems[i]->hasContact()) {
            allReady = false;
        } else {
            mbAllWheelsInContact = 0;
            free++;
        }
    }
    if (allReady) {
        mbGrounded = 0;
    } else {
        mbGrounded = 1;
    }
    sVector4 velocity;
    sVector4 scratch;
    vec4CopyByFloats(&velocity, &gOrigin);
    body->getLinearVelocityVec4(&velocity);
    if (velocity.y - mLinearVelocity.y > kVehicleLaunchRiseLimit) {
        if (floatAbs(velocity.x - mLinearVelocity.x) > kVehicleLaunchSideLimit || floatAbs(velocity.z - mLinearVelocity.z) > kVehicleLaunchSideLimit) {
            velocity.x = mLinearVelocity.x * kVehicleLaunchSideKeep;
            velocity.z = mLinearVelocity.z * kVehicleLaunchSideKeep;
            body->setLinearVelocityVec4(&velocity);
            mAngularDampFrames = 20;
        }
    }
    body->getLinearVelocityVec4(&velocity);
    if (allReady) {
        if (velocity.y > 5.0f) {
            velocity.y = 0.66f * (velocity.y - 5.0f) + 5.0f;
        }
    } else {
        if (velocity.y > 15.0f) {
            f32 length = vec3Length(&velocity);
            vec3ScaleToLength((sVector3*)&velocity, 0.66f * (length - 15.0f) + 15.0f);
        }
        if (mLateralDamping) {
            sMatrix pose;
            __ct__10cMatrix4x4Fv(&pose);
            body->getPose((sPose*)&pose);
            f32 along = vec3Dot(&velocity, &pose.mRow[0]);
            sVector4 part = vec4ScaleInto(scaledByA(pose.mRow[0], along), mLateralDamping);
            vec3SubInPlace(&velocity, &part);
        }
    }
    body->setLinearVelocityVec4(&velocity);
    if (mAngularDampFrames) {
        body->getAngularVelocityVec4(&velocity);
        vec4ScaleInPlace(&velocity, kVehicleAngularDampScale);
        body->setAngularVelocityVec4(&velocity);
        mAngularDampFrames = mAngularDampFrames - 1;
    }
    if (mVelocityBlend > 0.0f) {
        f32 rest = 1.0f - mVelocityBlend;
        body->getLinearVelocityVec4(&velocity);
        assignVector(&velocity, sumOf(scaledByB(velocity, rest), scaledByB(mLinearVelocity, mVelocityBlend)));
        body->setLinearVelocityVec4(&velocity);
        mVelocityBlend = mVelocityBlend - 0.1f;
    }
    body->getLinearVelocityVec4(&mLinearVelocity);
    body->getAngularVelocityVec4(&mAngularVelocity);
    f32 speed = vec3Length(&mLinearVelocity);
    f32 spin = vec3SquaredLength(&mAngularVelocity);
    vec3AddInPlace(&negatedLinear, &mLinearVelocity);
    vec3AddInPlace(&negatedAngular, &mAngularVelocity);
    f32 change = vec3SquaredLength(&negatedLinear);
    bool settling = mbSlowCommand && mbGrounded && !mbForceApplied && free < 2;
    bool fast = speed > kVehicleRestFastSpeed || change > kVehicleRestFastChange;
    bool spinning = spin > kVehicleRestSpinningSpin || floatAbs(negatedAngular.y) > kVehicleRestSpinningY ||
                    floatAbs(negatedAngular.x) > kVehicleRestSpinningXZ || floatAbs(negatedAngular.z) > kVehicleRestSpinningXZ;
    bool slowLinear = speed < kVehicleRestSlowSpeed && change < kVehicleRestSlowChange;
    bool slowAngular = spin < kVehicleRestSlowSpin && floatAbs(negatedAngular.y) < kVehicleRestSlowSpinY &&
                       floatAbs(negatedAngular.x) < kVehicleRestSlowSpinXZ && floatAbs(negatedAngular.z) < kVehicleRestSlowSpinXZ;
    if (mbAtRest) {
        if (!settling || fast || spinning) {
            mbAtRest = 0;
        } else {
            speed = 0.0f;
            body->setLinearVelocity(0.0f, 0.0f, 0.0f);
            body->setAngularVelocity(0.0f, 0.0f, 0.0f);
            body->setPositionVec4((const sVector3*)&mMatrix[12]);
            body->setOrientationMatrix((const cMatrix4x4*)mMatrix);
            vec4Copy(&mLinearVelocity, &gOrigin);
        }
    } else {
        body->getPositionVec4(&mBodyPosition);
        body->getPose((sPose*)mMatrix);
        body->getPositionVec4((sVector4*)&mMatrix[12]);
        mbForceApplied = 0;
        if (settling) {
            if (slowLinear && slowAngular) {
                mbAtRest = 1;
            } else {
                __ct__8sVector4Fv(&scratch);
                if (!fast) {
                    body->getLinearVelocityVec4(&scratch);
                    vec4ScaleInPlace(&scratch, kVehicleRestSettleDamping[0]);
                    body->setLinearVelocityVec4(&scratch);
                    vec4ScaleInPlace(&mLinearVelocity, kVehicleRestSettleDamping[0]);
                    speed = speed * kVehicleRestSettleDamping[0];
                }
                if (!spinning) {
                    body->getAngularVelocityVec4(&scratch);
                    vec4ScaleInPlace(&scratch, kVehicleRestSettleDamping[0]);
                    body->setAngularVelocityVec4(&scratch);
                    vec4ScaleInPlace(&mAngularVelocity, kVehicleRestSettleDamping[0]);
                }
            }
        }
    }
    if (speed > 40.0f) {
        f32 factor = 40.0f / speed;
        body->setLinearVelocity(mLinearVelocity.x * factor, mLinearVelocity.y * factor, mLinearVelocity.z * factor);
    }
    if (fabsf(mAngularVelocity.x) > 20.0f || fabsf(mAngularVelocity.z) > 20.0f || fabsf(mAngularVelocity.y) > 20.0f) {
        body->setAngularVelocity(0.0f, 0.0f, 0.0f);
    }
}

extern "C" int physIsInWater(cPhysHandle* self) {
    return self->mInWater;
}

// 1 / sqrt(x) by one Newton step, x itself where the step turns negative
static inline f32 inverseRootOrSelf(f32 x) {
    f32 estimate = psInverseRootNewtonTFirst(x);
    return estimate >= 0.0f ? estimate : x;
}

// scales v to the length, a vector of no length becomes zero (an out-of-line setLength)
extern "C" void vec3ScaleToLength(sVector3* v, f32 length) {
    f32 lengthSq = psLengthSq3(v);
    if (lengthSq > 1e-7f) {
        f32 scale = length * inverseRootOrSelf(lengthSq);
        const f32& z = v->z;
        v->x *= scale;
        v->y *= scale;
        v->z = z * scale;
    } else {
        v->x = v->y = v->z = 0.0f;
    }
}

// the vehicle behind the handle other units pass
inline cVehiclePhysHandle* vehicleOf(cPhysHandle* handle) { return (cVehiclePhysHandle*)handle; }

extern "C" void physVehicleAverageSideSums(cPhysHandle* handle, f32* out) {
    out[0] = 0.0f;
    out[1] = 0.0f;
    for (u32 i = 0; i < vehicleOf(handle)->mCount; i++) {
        vehicleOf(handle)->mpItems[i]->addToSideSum(i & 1, out, out + 1);
    }
    out[1] = out[1] / (f32)(vehicleOf(handle)->mCount / 2);
    out[0] = out[0] / (f32)(vehicleOf(handle)->mCount / 2);
}

// the first two items steer when the unit has steering
static inline int steersItem(const sTrackCommand* command, u32 i) {
    int steering = 0;
    if (command->mHasSteering == 1 && i <= 1) {
        steering = 1;
    }
    return steering;
}

// one item's share of the track command
static inline void commandItem(cVehiclePhysHandle* self, u32 i, const sTrackCommand* command, u8 inWater) {
    int steering = steersItem(command, i);
    int side = i & 1;
    if (inWater) {
        self->mpItems[i]->setContact(1);
    }
    self->mpItems[i]->steerAndDrive(command, side, steering, self->mCount, self->mWheelSpanZ, self->mWheelSpanX / 2.0f);
}

// gives every item the track command; the first two take it as steering wheels when the unit has steering. Slow
// commands (below 3 for both targets, below 2 for the track speed) set the slow command flag
extern "C" void physVehicleApplyCommand(cVehiclePhysHandle* self, const sTrackCommand* command, u8 inWater) {
    if (absf(command->mTargetSpeedA) >= 3.0f || absf(command->mTargetSpeedB) >= 3.0f || absf(command->mTrackSpeedA) >= 2.0f || absf(command->mTrackSpeedA) >= 2.0f) {
        self->mbSlowCommand = 0;
    } else {
        self->mbSlowCommand = 1;
    }
    for (u32 i = 0; i < self->mCount; i++) {
        commandItem(self, i, command, inWater);
    }
}

// the base's impulse, and marks a force applied
void cVehiclePhysHandle::applyFireImpulse(f32 value) {
    cPhysHandle::applyFireImpulse(value);
    mbForceApplied = 1;
}

// the base's local torque, and marks a force applied
void cVehiclePhysHandle::applyLocalTorque(sVector4* v) {
    cPhysHandle::applyLocalTorque(v);
    mbForceApplied = 1;
}

// the base's torque, and marks a force applied
void cVehiclePhysHandle::applyTorque(sVector4* v) {
    cPhysHandle::applyTorque(v);
    mbForceApplied = 1;
}

void cVehiclePhysHandle::doNothing(int) {
}

// an item's steering flag (physBuildVehicleContainersFromDesc)
enum eItemSteering { kItemFixed, kItemSteers };

// the bodies of container A, B joined to A and C joined to B or A, placed at the given position, then the items
// (the first two steer when the description says so)
extern "C" int physBuildVehicleContainersFromDesc(cVehiclePhysHandle* self, f32 x, f32 y, f32 z, cEngineHit* world, const sVehiclePhysDesc* desc) {
    if (!self->mValid) {
        return 1;
    }
    f32 matrix[16];
    sVector3 size;
    psSetIdentity44OneZero(matrix);
    self->mpSet->mA.setCount(self->mpSet->mCountA);

    // centre of container A, weighted by the volumes of its boxes
    sVector3 inertia = {0, 0, 0};
    sVector3 delta = {0, 0, 0};
    sVector3 centre = {0, 0, 0};
    f32 totalVolume = 0.0f;
    for (int i = 0; i < self->mpSet->mCountA; i++) {
        f32 volume = self->mParts[0].mSize[i].z * (self->mParts[0].mSize[i].x * self->mParts[0].mSize[i].y);
        totalVolume += volume;
        addTo(centre, scaled(self->mParts[0].mPosition[i], volume));
    }
    f32 scale = physGetMassScale(self);
    f32 density = desc->mMass[0] * scale / totalVolume;
    f32 inverse = 1.0f / totalVolume;
    centre.x = centre.x * inverse;
    centre.y = centre.y * inverse;
    centre.z = centre.z * inverse;
    // inertia of the boxes about the centre (box formula and parallel axis)
    for (int i = 0; i < self->mpSet->mCountA; i++) {
        f32 mass = density * (self->mParts[0].mSize[i].z * (self->mParts[0].mSize[i].x * self->mParts[0].mSize[i].y));
        assign3(delta, sub3(self->mParts[0].mPosition[i], centre));
        inertia.x += mass * (self->mParts[0].mSize[i].y * self->mParts[0].mSize[i].y + self->mParts[0].mSize[i].z * self->mParts[0].mSize[i].z) / 12.0f;
        inertia.y += mass * (self->mParts[0].mSize[i].z * self->mParts[0].mSize[i].z + self->mParts[0].mSize[i].x * self->mParts[0].mSize[i].x) / 12.0f;
        inertia.z += mass * (self->mParts[0].mSize[i].x * self->mParts[0].mSize[i].x + self->mParts[0].mSize[i].y * self->mParts[0].mSize[i].y) / 12.0f;
        inertia.x += mass * (delta.y * delta.y + delta.z * delta.z);
        inertia.y += mass * (delta.z * delta.z + delta.x * delta.x);
        inertia.z += mass * (delta.x * delta.x + delta.y * delta.y);
    }
    scaleBy(inertia, 12.0f / (desc->mMass[0] * physGetMassScale(self)));
    self->mExtents.x = psSqrtNewton(halved(inertia.y + inertia.z - inertia.x));
    self->mExtents.y = psSqrtNewton(halved(inertia.z + inertia.x - inertia.y));
    self->mExtents.z = psSqrtNewton(halved(inertia.x + inertia.y - inertia.z));

    // container A
    for (int i = 0; i < self->mpSet->mCountA; i++) {
        f32 value;
        if (i == 0) {
            value = desc->mMass[0] * physGetMassScale(self);
        } else {
            value = 1e-5f;
        }
        setTranslation(matrix, sVector4(self->mParts[0].mPosition[i].x, self->mParts[0].mPosition[i].y, self->mParts[0].mPosition[i].z, 1.0f));
        self->mpSet->mA.setEntry(i, 0, &self->mParts[0].mSize[i], matrix, value);
    }
    if (desc->mUseExtents) {
        size = self->mExtents;
    } else {
        size.x = desc->mSize.x;
        size.y = desc->mSize.y;
        size.z = desc->mSize.z;
    }
    self->mForceScale = 0.25f * (size.y * (size.x + size.z));
    sVector3 descPosition = {desc->mPosition.x, desc->mPosition.y, desc->mPosition.z};
    if (!physContainerBuildEngineObjects(&self->mpSet->mA, world, &size, &descPosition, 1)) {
        return 0;
    }
    cEngineBody* bodyA = self->mpSet->mA.mpBody;
    bodyA->setUserData((int)self);
    bodyA->setPosition(x + desc->mPosition.x, y + desc->mPosition.y, z + desc->mPosition.z);
    bodyA->setSolverIterationCount(desc->mSolverIterationCount);
    self->mBodyPosition.x = x + desc->mPosition.x;
    self->mBodyPosition.y = y + desc->mPosition.y;
    self->mBodyPosition.z = z + desc->mPosition.z;
    self->mBodyPosition.w = 1.0f;
    psSetIdentity44OneZero(self->mMatrix);

    // container B, joined to A
    self->mpSet->mB.setCount(self->mpSet->mCountB);
    if (self->mpSet->mCountB) {
        for (int i = 0; i < self->mpSet->mCountB; i++) {
            sVector3 relative = sub3(self->mParts[1].mPosition[i], self->mParts[1].mPosition[0]);
            f32 value;
            if (i == 0) {
                value = desc->mMass[1] * physGetMassScale(self);
            } else {
                value = 1e-5f;
            }
            setTranslation(matrix, sVector4(relative.x, relative.y, relative.z, 1.0f));
            self->mpSet->mB.setEntry(i, 0, &self->mParts[1].mSize[i], matrix, value);
        }
        if (!physContainerBuildEngineObjects(&self->mpSet->mB, world, 0, 0, 1)) {
            return 0;
        }
        self->mpSet->mB.mpBody->setPosition(x + self->mParts[1].mPosition[0].x, y + self->mParts[1].mPosition[0].y, z + self->mParts[1].mPosition[0].z);
        self->mpSet->mB.forwardToBody(desc->mSolverIterationCount);
        self->mpSet->mpMotorB = world->createRevoluteJoint();
        if (!self->mpSet->mpMotorB) {
            return 0;
        }
        self->mpSet->mpMotorB->createJoint(bodyA, self->mpSet->mB.mpBody);
        sVector3 anchor;
        sVector3 axis;
        set3(axis, 0.0f, 1.0f, 0.0f);
        self->mpSet->mB.mpBody->getPositionVec3(&anchor);
        self->mpSet->mpMotorB->setAnchor(&anchor);
        self->mpSet->mpMotorB->setAxis(&axis);
        self->mpSet->mB.mpBody->setUserData((int)self);
    }

    // container C, joined to B (or to A without B)
    self->mpSet->mC.setCount(self->mpSet->mCountC);
    if (self->mpSet->mCountC) {
        for (int i = 0; i < self->mpSet->mCountC; i++) {
            sVector3 relative = sub3(self->mParts[2].mPosition[i], self->mParts[2].mPosition[0]);
            f32 value;
            if (i == 0) {
                value = desc->mMass[2] * physGetMassScale(self);
            } else {
                value = 1e-5f;
            }
            setTranslation(matrix, sVector4(relative.x, relative.y, relative.z, 1.0f));
            self->mpSet->mC.setEntry(i, 0, &self->mParts[2].mSize[i], matrix, value);
        }
        if (!physContainerBuildEngineObjects(&self->mpSet->mC, world, 0, 0, 1)) {
            return 0;
        }
        self->mpSet->mC.mpBody->setPosition(x + self->mParts[2].mPosition[0].x, y + self->mParts[2].mPosition[0].y, z + self->mParts[2].mPosition[0].z);
        self->mpSet->mC.forwardToBody(desc->mSolverIterationCount);
        self->mpSet->mpMotorC = world->createRevoluteJoint();
        if (!self->mpSet->mpMotorC) {
            return 0;
        }
        if (self->mpSet->mCountB) {
            self->mpSet->mpMotorC->createJoint(self->mpSet->mB.mpBody, self->mpSet->mC.mpBody);
            self->mpSet->mpMotorC->setAnchor(&self->mParts[2].mPosition[0]);
        } else {
            self->mpSet->mpMotorC->createJoint(bodyA, self->mpSet->mC.mpBody);
            self->mpSet->mpMotorC->setAnchor(&self->mParts[2].mPosition[0]);
        }
        sVector3 axis;
        set3(axis, 1.0f, 0.0f, 0.0f);
        self->mpSet->mpMotorC->setAxis(&axis);
        self->mpSet->mC.mpBody->setUserData((int)self);
    }

    // the items; the first two are steering wheels when the description says so
    for (int i = 0; i < self->mCount; i++) {
        eItemSteering steering = kItemFixed;
        if (desc->mHasSteering == 1 && i <= 1) {
            steering = kItemSteers;
        }
        if (!self->mpItems[i]->build(world, bodyA, desc, x, y, z, self->mCount, i & 1, steering)) {
            return 0;
        }
        self->mpItems[i]->setOwner(self);
        self->mpItems[i]->forwardToBodies(desc->mSolverIterationCount);
    }
    return 1;
}

// sets the poses of the slot containers from a matrix like cPlainPhysHandle::setPoseFromMatrix, but B takes the
// matrix turned about y by angleB and C the one turned about x by angleC on top of
// it; every item gets the matrix and, once the position is stored, gets it again
void cVehiclePhysHandle::setPoseFromMatrix(const cMatrix4x4* matrix, f32 angleB, f32 angleC) {
    cMatrix4x4 local = *matrix;
    if (mValid) {
        psCopyMtx44(mMatrix, matrix);
        mpSet->mA.mpBody->setOrientationMatrix(matrix);
        if (mpSet->mCountB) {
            f32 sine = sin(angleB);
            f32 cosine = cos(angleB);
            psRotateYRow2First(local, sine, cosine);
            mpSet->mB.mpBody->setOrientationMatrix(&local);
        }
        if (mpSet->mCountC) {
            f32 sine = sin(angleC);
            f32 cosine = cos(angleC);
            psRotateXPairs(local.m[0], sine, cosine);
            mpSet->mC.mpBody->setOrientationMatrix(&local);
        }
        for (int i = 0; i < mCount; i++) {
            mpItems[i]->setMatrix(matrix);
        }

        sVector4 offset;
        sVector4 moved;
        offset.x = mPosition.x;
        offset.y = mPosition.y;
        offset.z = mPosition.z;
        psXformDirWAfterHigh(&moved, &offset, matrix);
        mpSet->mA.mpBody->setPosition(matrix->m[3][0] + moved.x, matrix->m[3][1] + moved.y, matrix->m[3][2] + moved.z);
        mBodyPosition.x = matrix->m[3][0] + moved.x;
        mBodyPosition.y = matrix->m[3][1] + moved.y;
        mBodyPosition.z = matrix->m[3][2] + moved.z;
        mBodyPosition.w = 1.0f;
        for (int i = 0; i < mCount; i++) {
            mpItems[i]->setPositionFromMatrix(matrix);
        }

        if (mpSet->mCountB) {
            offset.x = mParts[1].mPosition[0].x;
            offset.y = mParts[1].mPosition[0].y;
            offset.z = mParts[1].mPosition[0].z;
            psXformDirWAfterHigh(&moved, &offset, matrix);
            mpSet->mB.mpBody->setPosition(matrix->m[3][0] + moved.x, matrix->m[3][1] + moved.y, matrix->m[3][2] + moved.z);
        }
        if (mpSet->mCountC) {
            offset.x = mParts[2].mPosition[0].x;
            offset.y = mParts[2].mPosition[0].y;
            offset.z = mParts[2].mPosition[0].z;
            psXformDirWAfterHigh(&moved, &offset, matrix);
            mpSet->mC.mpBody->setPosition(matrix->m[3][0] + moved.x, matrix->m[3][1] + moved.y, matrix->m[3][2] + moved.z);
        }
    }
}

void cVehiclePhysHandle::applyForceAtPoint(const sVector4* position, const sVector4* direction, f32 strength) {
    f32 scaled = strength * (0.25f * (mSizeY * (mSizeX + mSizeZ)));
    mpSet->mA.mpBody->addForceAtPos(direction->x * scaled, direction->y * scaled, direction->z * scaled, position->x, position->y + mSizeY, position->z);
    mbForceApplied = 1;
}

// the base's force, and marks a force applied
void cVehiclePhysHandle::applyForce(const sVector4* v, f32 value) {
    cPhysHandle::applyForce(v, value);
    mbForceApplied = 1;
}

extern "C" void* physVehicleWriteWheelMatrixForId(cVehiclePhysHandle* self, void* a, const sMatrix* parent, u32 id, sMatrix* out) {
    int result = 0;
    for (u32 i = 0; i < self->mCount && !result; i++) {
        result = self->mpItems[i]->writeMatrixForId(a, parent, id, out, 1);
    }
    return out;
}

void cVehiclePhysHandle::setVelocity(const sVector4* v) {
    cPhysHandle::setVelocity(v);
    for (int i = 0; i < mCount; i++) {
        mpItems[i]->setVelocity(v);
    }
}

void cVehiclePhysHandle::disable() {
    if (mValid) {
        mEnabled = 0;
        mbAtRest = 0;
        mpSet->mA.disable();
        if (mpSet->mCountB) {
            mpSet->mB.disable();
        }
        if (mpSet->mCountC) {
            mpSet->mC.disable();
        }
        for (int i = 0; i < mCount; i++) {
            mpItems[i]->disable();
        }
    }
}

u8 cVehiclePhysHandle::enable() {
    if (!mValid) {
        return 0;
    }
    mEnabled = 1;
    mpSet->mA.enable();
    if (mpSet->mCountB) {
        mpSet->mB.enable();
    }
    if (mpSet->mCountC) {
        mpSet->mC.enable();
    }
    for (int i = 0; i < mCount; i++) {
        mpItems[i]->enable();
    }
    return mEnabled;
}

u8 gJointHasItem[14];                     // which of the 14 joints have an item
cModelNode* sVehicleHandleTaggedNodes[10];            // the kind 0x98 nodes of readContainersFromModel
const s32 sWheelJointKinds[14] = {97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110}; // the joint kinds 0x61-0x6E

// reads the boxes of the three slot containers from the model like cPlainPhysHandle::readContainersFromModel,
// then makes the items of the joints 0x61-0x6E and takes the extents of their values
u32 cVehiclePhysHandle::readContainersFromModel(cAnimatedModel* __restrict model) {
    mpSet->mCountA = 0;
    for (cJoint* node = jointFindChildByKind(reinterpret_cast<cJoint*>(model->mpNode), 0x1F); node; node = jointFindChildByKind(node, 0x1F)) {
        sContactInfo* box = node->mpInfo;
        mParts[0].mSize[mpSet->mCountA].x = box->mBox.mMax.x - box->mBox.mMin.x;
        mParts[0].mSize[mpSet->mCountA].y = box->mBox.mMax.y - box->mBox.mMin.y;
        mParts[0].mSize[mpSet->mCountA].z = box->mBox.mMax.z - box->mBox.mMin.z;
        mParts[0].mPosition[mpSet->mCountA].x = node->mLocalPosition.x;
        mParts[0].mPosition[mpSet->mCountA].y = node->mLocalPosition.y;
        mParts[0].mPosition[mpSet->mCountA].z = node->mLocalPosition.z;
        if (mpSet->mCountA >= 1) {
            mParts[0].mPosition[mpSet->mCountA].x = mParts[0].mPosition[mpSet->mCountA].x + mParts[0].mPosition[mpSet->mCountA - 1].x;
            mParts[0].mPosition[mpSet->mCountA].y = mParts[0].mPosition[mpSet->mCountA].y + mParts[0].mPosition[mpSet->mCountA - 1].y;
            mParts[0].mPosition[mpSet->mCountA].z = mParts[0].mPosition[mpSet->mCountA].z + mParts[0].mPosition[mpSet->mCountA - 1].z;
        }
        mpSet->mCountA++;
    }
    if (mpSet->mCountA == 0) {
        return 0;
    }
    mpSet->mCountB = 0;
    mpSet->mCountC = 0;

    cJoint* joint = jointFindByKind(reinterpret_cast<cJoint*>(model->mpNode), 10, 0);
    if (joint) {
        cJoint* second = jointFindChildByKind(joint, 0x14);
        cJoint* node = 0;
        if (second) {
            node = jointFindChildByKind(second, 0x1F);
        }
        for (; node; node = jointFindChildByKind(node, 0x1F)) {
            sContactInfo* box = node->mpInfo;
            mParts[1].mSize[mpSet->mCountB].x = box->mBox.mMax.x - box->mBox.mMin.x;
            mParts[1].mSize[mpSet->mCountB].y = box->mBox.mMax.y - box->mBox.mMin.y;
            mParts[1].mSize[mpSet->mCountB].z = box->mBox.mMax.z - box->mBox.mMin.z;
            mParts[1].mPosition[mpSet->mCountB].x = node->mLocalPosition.x;
            mParts[1].mPosition[mpSet->mCountB].y = node->mLocalPosition.y;
            mParts[1].mPosition[mpSet->mCountB].z = node->mLocalPosition.z;
            if (mpSet->mCountB >= 1) {
                mParts[1].mPosition[mpSet->mCountB].x = mParts[1].mPosition[mpSet->mCountB].x + mParts[1].mPosition[mpSet->mCountB - 1].x;
                mParts[1].mPosition[mpSet->mCountB].y = mParts[1].mPosition[mpSet->mCountB].y + mParts[1].mPosition[mpSet->mCountB - 1].y;
                mParts[1].mPosition[mpSet->mCountB].z = mParts[1].mPosition[mpSet->mCountB].z + mParts[1].mPosition[mpSet->mCountB - 1].z;
            } else {
                mParts[1].mPosition[mpSet->mCountB].x = mParts[1].mPosition[mpSet->mCountB].x + (second->mLocalPosition.x + joint->mLocalPosition.x);
                mParts[1].mPosition[mpSet->mCountB].y = mParts[1].mPosition[mpSet->mCountB].y + (second->mLocalPosition.y + joint->mLocalPosition.y);
                mParts[1].mPosition[mpSet->mCountB].z = mParts[1].mPosition[mpSet->mCountB].z + (second->mLocalPosition.z + joint->mLocalPosition.z);
            }
            mpSet->mCountB++;
        }

        cJoint* third;
        if (second) {
            third = jointFindChildByKind(second, 0x15);
        } else {
            third = jointFindChildByKind(joint, 0x15);
        }
        if (third) {
            for (node = jointFindChildByKind(third, 0x1F); node; node = jointFindChildByKind(node, 0x1F)) {
                sContactInfo* box = node->mpInfo;
                mParts[2].mSize[mpSet->mCountC].x = box->mBox.mMax.x - box->mBox.mMin.x;
                mParts[2].mSize[mpSet->mCountC].y = box->mBox.mMax.y - box->mBox.mMin.y;
                mParts[2].mSize[mpSet->mCountC].z = box->mBox.mMax.z - box->mBox.mMin.z;
                mParts[2].mPosition[mpSet->mCountC].x = node->mLocalPosition.x;
                mParts[2].mPosition[mpSet->mCountC].y = node->mLocalPosition.y;
                mParts[2].mPosition[mpSet->mCountC].z = node->mLocalPosition.z;
                if (mpSet->mCountC == 0) {
                    if (second == 0) {
                        mParts[2].mPosition[mpSet->mCountC].x = mParts[2].mPosition[mpSet->mCountC].x + (third->mLocalPosition.x + joint->mLocalPosition.x);
                        mParts[2].mPosition[mpSet->mCountC].y = mParts[2].mPosition[mpSet->mCountC].y + (third->mLocalPosition.y + joint->mLocalPosition.y);
                        mParts[2].mPosition[mpSet->mCountC].z = mParts[2].mPosition[mpSet->mCountC].z + (third->mLocalPosition.z + joint->mLocalPosition.z);
                    } else {
                        mParts[2].mPosition[mpSet->mCountC].x = mParts[2].mPosition[mpSet->mCountC].x + (joint->mLocalPosition.x + (third->mLocalPosition.x + second->mLocalPosition.x));
                        mParts[2].mPosition[mpSet->mCountC].y = mParts[2].mPosition[mpSet->mCountC].y + (joint->mLocalPosition.y + (third->mLocalPosition.y + second->mLocalPosition.y));
                        mParts[2].mPosition[mpSet->mCountC].z = mParts[2].mPosition[mpSet->mCountC].z + (joint->mLocalPosition.z + (third->mLocalPosition.z + second->mLocalPosition.z));
                    }
                } else {
                    mParts[2].mPosition[mpSet->mCountC].x = mParts[2].mPosition[mpSet->mCountC].x + mParts[2].mPosition[mpSet->mCountC - 1].x;
                    mParts[2].mPosition[mpSet->mCountC].y = mParts[2].mPosition[mpSet->mCountC].y + mParts[2].mPosition[mpSet->mCountC - 1].y;
                    mParts[2].mPosition[mpSet->mCountC].z = mParts[2].mPosition[mpSet->mCountC].z + mParts[2].mPosition[mpSet->mCountC - 1].z;
                }
                mpSet->mCountC++;
            }
        }
    }

    sNodeTagQuery query;
    query.mType = 0x98;
    query.mMaximum = 10;
    query.mCount = 0;
    query.mpNodes = sVehicleHandleTaggedNodes;
    query.mpParents = 0;
    modelNodeTreeWalk(model->mpNode, modelNodeCollectByType, 0, &query);
    int evenSlot = 0;
    int oddSlot = 1;
    for (int i = 0; i < 14;) {
        gJointHasItem[i++] = 0;
    }
    for (u32 i = 0; i < 14; i++) {
        cJoint* joint = jointFindByKind(reinterpret_cast<cJoint*>(model->mpNode), (u16)sWheelJointKinds[i], 0);
        if (joint && !gJointHasItem[i]) {
            int slot = 0;
            if (sWheelJointKinds[i] >= 0x61 && sWheelJointKinds[i] <= 0x67) {
                slot = evenSlot;
                evenSlot += 2;
            } else if (sWheelJointKinds[i] >= 0x68 && sWheelJointKinds[i] <= 0x6E) {
                slot = oddSlot;
                oddSlot += 2;
            }
            if (!mpItems[slot]) {
                mpItems[slot] = new cPhysWheel;
            }
            mpItems[slot]->initFromBounds(sWheelJointKinds[i], (sWheelJointBounds*)joint);
            gJointHasItem[i] = 1;
        }
    }
    mCount = oddSlot - 1;
    f32 highest = 0.0f;
    f32 lowest = highest;
    f32 front = -1.0f;
    f32 back = 1.0f;
    for (int i = 0; i < mCount; i++) {
        const sVector4* offset = mpItems[i]->getOffset();
        if (offset->z > highest) {
            highest = offset->z;
        }
        if (offset->z < lowest) {
            lowest = offset->z;
        }
        if (mpItems[i]->hasId(0x61) || mpItems[i]->hasId(0x62)) {
            front = offset->x;
        } else if (mpItems[i]->hasId(0x68) || mpItems[i]->hasId(0x69)) {
            back = offset->x;
        }
    }
    mbContainersRead = 1;
    mWheelSpanZ = highest - lowest;
    mWheelSpanX = back - front;
    return 1;
}

int cVehiclePhysHandle::isPlain() {
    return 0;
}
