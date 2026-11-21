// The air vehicle's movement controller (cAirVehicleController, a base of cAirVehicle).
#include "game/cAirVehicle.h"
#include "game/cAirVehiclePhysicsBase.h"
#include "game/cFlightData.h"
#include "game/cArmyAllegiance.h"
#include "game/cGroundProbe.h"
#include "game/cMatrix4x4.h"
#include "game/cMemTag.h"
#include "game/cMovingUnit.h"
#include "game/cWeaponTable.h"
#include "game/cFollowLink.h"
#include "game/cWorld.h"
#include "game/fastSqrt.h"
#include "game/sAirVehicleBase.h"
#include "game/sVectorXZ.h"
#include "game/net/cPlayerController.h"
#include "game/cRunOverWarningMessage.h"
#include "game/cAnimatedModel.h"
#include "game/cNodeHierarchy.h"
#include "game/cTroop.h"
#include "game/vec_ops.h"
#include "game/cVehicle.h"
#include "game/cSurfaceVehicle.h"
#include "game/cCharacter.h"
#include "game/sCapsule.h"
#include "game/kuju_ps.h"
#include "game/msl_math_calls.h"
#include "game/net/cActionStack.h"
#include "game/net/sProbe.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cAirVehicleControls.h"
#include "game/cUnitBrainCommand.h"
#include "game/cAmphibVehicleController.h"
#include "game/cAmphibVehicleNetState.h"
#include "game/cEnumDescriptor.h"
#include "game/cEnumPropertyDef.h"
#include "game/cLevelSettings.h"
#include "game/sWaterHit.h"
#include "game/ground_height_calls.h"
#include "game/net/cGame.h"
#include "game/net/cNetObject.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/event_calls.h"
#include "game/cAirVehiclePhysics.h"
#include "game/cCubicCurve.h"
#include "game/sBounds.h"

extern "C" {
int seatIsOccupied(sWeaponSlotMount* mount);
f32 objectQueryGroundHeight(cWorldObject* object);      // (cWorldObject)
void unitClearTargetTables(cOrderUnit* unit);
void* unitGetActions(cUnit* unit);
void unitSetVelocity(cPhysicsObject* unit, const sVector4* velocity);  // (as physics_calls.h)
}

extern sVector4 gZeroVector4;                           // the inputs' start values
extern f32 gFrameTime;                                // the frame time (cGameLoop)
extern const f32 kNearlyOne;
extern sVector4 gAxisZ;
extern u8 gSkipDamageRules;                                 // set while a landing collision deals the damage (cUnit reads it)

extern cMemTag gLevelTag;                            // the level's memory tag
extern const sVector3 kVec3Zero;

// The controller's ground probe: the base's members are one cGroundProbe (cMovementController.h lists them
// as single members; mSpriteV1 is the probe's mScale, the probe length)
static inline cGroundProbe* groundProbeOf(cMovementController* controller) {
    return &controller->mProbe;
}

// The unit the controller drives is the air vehicle the controller is a base of
static inline cAirVehicle* airVehicleOf(cMovingUnit* unit) {
    return static_cast<cAirVehicle*>(static_cast<cUnit*>(unit));
}

// The flight parameters of the vehicle's type
static inline cFlightData* flightDataOf(cAirVehicleController* controller) {
    return controller->mpFlightPhysics->mpPhysics->mFlightMode;
}

// x and z of a direction on the ground
struct sGroundXZ {
    sGroundXZ() {}
    sGroundXZ(f32 px, f32 pz) : x(px), z(pz) {}
  f32 x;
  f32 z;
};

// The lift of a look-ahead point fromMiddle steps away from the middle one: k |fromMiddle|^3, over the look-ahead time,
// at the vehicle's speed; avoidGround passes it straight to the up scale
static inline f32 liftAt(f32 speed, f32 k, f32 fromMiddle, const cFlightData* flight) {
    f32 rise = k * absf(fromMiddle) * absf(fromMiddle) * absf(fromMiddle);
    return speed * (rise * flight->mLookAhead);
}

// v scaled to length 1 (left as it is when its length is 0)
static inline void normaliseXZ(sGroundXZ& v) {
    f32 length = fastSqrt(v.x * v.x + v.z * v.z);
    if (length) {
        f32 scale = 1.0f / length;
        v.x *= scale;
        v.z *= scale;
    }
}

static inline f32 dotXZ(const sGroundXZ& a, const sGroundXZ& b) {
    return a.x * b.x + a.z * b.z;
}

// x clamped to [lo, hi] in place, both limits as selects on x itself
static inline f32 clampInPlace(f32 x, f32 lo, f32 hi) { f32 d = 0.0f; d = hi - x; if (d < 0.0f) { x = hi; } d = x - lo; if (d < 0.0f) { x = lo; } return x; }

// x clamped to [lo, hi] through two differences into a result of its own
static inline f32 clampByDifference(f32 x, f32 lo, f32 hi) {
    f32 d = x - hi;
    f32 r = x;
    if (d >= 0.0f) {
        r = hi;
    }
    d = r - lo;
    if (d < 0.0f) {
        r = lo;
    }
    return r;
}

// the dot product of a and b, xyz
static inline f32 dot(const sVector4& a, const sVector4& b) {
    return psDot3(&a, &b);
}

// v's length on the ground plane: its y cleared in place (state7's offset to the goal)
static inline f32 lengthOnGround(sVector4& v) {
    v.y = 0.0f;
    return fastSqrt(psLengthSq3(&v));
}

// the turn input clamped to -1 .. 1 in place
static inline void clampTurn(f32& turn) { turn = clampInPlace(turn, -1.0f, 1.0f); }
// clampInPlace on the caller's variable itself, returning it
static inline f32 clampInPlaceRef(f32& x, f32 lo, f32 hi) {
    f32 d = hi - x;
    if (d < 0.0f) {
        x = hi;
    }
    d = x - lo;
    if (d < 0.0f) {
        x = lo;
    }
    return x;
}

// the turn input toward the heading mHeadingDegrees (degrees): the dot product of the turned forward axis (gAxisZ) with the
// body's right row (states 7 and 5); heading: the caller's copy of the forward axis, turned in place
static inline void turnToHeading(cAirVehicleController* self, sVector4& heading) {
    f32 sine, cosine, angle;
    angle = 0.017453292f * (f32)self->mHeadingDegrees;
    sine = (f32)sin(angle);
    cosine = (f32)cos(angle);
    f32 x = heading.x;
    f32 z = heading.z;
    heading.z = cosine * z - sine * x;
    heading.x = sine * z + cosine * x;
    airVehicleOf(self->mpUnit)->cAirVehicleControls::mInputs[1] = dot(heading, self->mpUnit->mRight);
    clampTurn(airVehicleOf(self->mpUnit)->cAirVehicleControls::mInputs[1]);
    self->mbTurnSet = 1;
}

cAirVehicleController::cAirVehicleController(cMovingUnit* unit)
    : cVehicleController(unit), mbCrashed(0), mWobblePhases(kVec3Zero), mWobbleOffset(gOrigin), mbLandAtGoal(0), mHeadingDegrees(-1), mFlightState(3),
      mHoldPoint(gOrigin), mApproachSpeed(5.0f), mApproachTime(0.0f), mbGroundAbove(0), mMinClimbInput(-1.0f) {
    mHoldTime = 0.0f;
}

// What worldQuerySphere hands queryAround's callback: the shape's object (as sFlameQueryHit, cProjectile)
struct sAirQueryHit {
  sVector4 mCentre;                        // the sphere the shape was found with (centre, radius)
  u8 pad_10[0x10];
  cUnit* mpObject;
};

// The user record of avoidGround's sphere query
struct sAvoidQuery {
  cMovingUnit* mpUnit;
  int mCount;                               // the units met
  f32 mHighest;                             // the climb limits avoidGround keeps
  f32 mLowest;
  u8 pad_10[0x10];                         // never touched
};

extern "C" bool airQueryCallback(sAirQueryHit* hit, cAirVehicleController* self);
extern "C" bool avoidQueryCallback(sAirQueryHit* hit, sAvoidQuery* query);

// the flight state object for the type's physics data
void cAirVehicleController::createFlight(cAirVehiclePhysicsBase* physics) {
    mpFlightPhysics = reinterpret_cast<sFlightPhysicsView*>(new (gLevelTag, 0) cAirVehiclePhysics(physics));
    reinterpret_cast<cAirVehiclePhysics*>(mpFlightPhysics)->setUnit(reinterpret_cast<cAirVehicle*>(mpUnit));
}

// state 3 with someone in seat 0, else 8; the unit on the ground (not below the water), raised to the cruise
// height when flying
void cAirVehicleController::placeOnGround() {
    cMovingUnit* unit = mpUnit;
    if (seatIsOccupied(unit->getSeat(0))) {
        mFlightState = 3;
    } else {
        mFlightState = 8;
    }
    unit->mPosition.y = traceGround();
    f32 water = gWorld->mWaterLevel;
    if (unit->mPosition.y < water) {
        unit->mPosition.y = water;
    }
    if (mFlightState == 3) {
        unit->mPosition.y += flightDataOf(this)->mCruiseHAG;
        airVehicleOf(unit)->mCruiseHeight = flightDataOf(this)->mCruiseHAG;
        airVehicleOf(unit)->cAirVehicleRig::mBladeSpeed = flightDataOf(this)->mMaxBladeSpeed;
    }
    mDriftTurnRate = randomFloatBelow(4.0f) - 2.0f;
    mSinkRate = 2.0f + randomFloatBelow(1.0f);
}

void cAirVehicleController::resetState() {
    cMovingUnit* unit = mpUnit;
    if (seatIsOccupied(unit->getSeat(0))) {
        mFlightState = 3;
        airVehicleOf(unit)->mCruiseHeight = flightDataOf(this)->mCruiseHAG;
        airVehicleOf(unit)->cAirVehicleRig::mBladeSpeed = flightDataOf(this)->mMaxBladeSpeed;
    } else {
        mFlightState = 8;
    }
    mDriftTurnRate = randomFloatBelow(4.0f) - 2.0f;
    mSinkRate = 2.0f + randomFloatBelow(1.0f);
    mbLandAtGoal = 0;
    mHeadingDegrees = -1;
}

cAirVehicleController::~cAirVehicleController() {
}

// the ground below the unit, a probe 5 long
f32 cAirVehicleController::traceGround() {
    mProbe.mScale = 5.0f;
    return mpUnit->traceGround(groundProbeOf(this));
}

// the probe from the body's position; the unit's height above the ground is the probe's unless the ground height
// is above it and the unit is alive and not in state 4 or 10 (then that height); mbGroundAbove says the ground was above
void cAirVehicleController::traceGroundHeight(f32 length, f32* ground) {
    cGroundProbe* probe = groundProbeOf(this);
    mProbe.mScale = length;
    psCopyVec4(&probe->mStart, mpUnit->getBody()->mTransform[3]);
    f32 height = mpUnit->traceGround(probe);
    *ground = objectQueryGroundHeight(mpUnit);
    if (*ground > height) {
        if (objectIsLive(mpUnit) && mFlightState != 4 && mFlightState != 10) {
            height = *ground;
        }
        mbGroundAbove = 1;
    } else {
        mbGroundAbove = 0;
    }
    mpUnit->mGroundHeight = height;
}

// m turned about y by angle: sin / cos here, the turn one level down
static inline void turnAboutY(f32 (*m)[4], f32 angle) {
    f32 sine = sin(angle);
    f32 cosine = cos(angle);
    psMatrixRotateYRow0FirstSinCos(m, sine, cosine);
}

// (cAirVehicle::teleport): the unit placed at the position's x and z, turned to heading, at its maximum height
// above the ground; then the order's action, as in cSurfaceVehicle's placeAt
void cAirVehicleController::placeAt(cUnit*, sVector3* position, f32 heading, int order) {
    sProbeBody* body = mpUnit->getBody();
    psCopyMtx44(body->mTransform, &gIdentityMatrix);
    turnAboutY(body->mTransform, heading);
    body->mTransform[3][0] = position->x;
    body->mTransform[3][2] = position->z;
    f32 length = 5.0f;
    f32 ground = -1.0f;
    traceGroundHeight(length, &ground);
    sVector3 angles = {0.0f, 0.0f, 0.0f};
    angles.y = heading;
    airVehicleOf(mpUnit)->mCruiseHeight = flightDataOf(this)->mCruiseHAG;
    body->mTransform[3][1] = mpUnit->mGroundHeight + flightDataOf(this)->mMaxHAG;
    airVehicleOf(mpUnit)->cAirVehicleRig::mBladeSpeed = flightDataOf(this)->mMaxBladeSpeed;
    mpUnit->mFlightAngles = angles;
    for (int row = 0; row < 4; row++) {
        psCopyVec4(mpUnit->spawnMatrix.m[row], body->mTransform[row]);
    }
    cUnit* unit = mpUnit;
    if (!(unit->mFlags2E8 & 1) && !unit->mpPlayer) {
        if (unit->getActionState() != 9) {
            if (mpUnit->mOrderLink.getLinkKind()) {
                mpUnit->mOrderLink.disband();
            }
            cOrder* action = mpUnit->createDefaultOrder(order);
            actionStackReplaceWith(static_cast<cActionStack*>(unitGetActions(mpUnit)), action);
        }
        unitClearTargetTables(reinterpret_cast<cOrderUnit*>(mpUnit));
    }
}

// a value read again through an inline
template <class T> static inline T valueOf(const T& value) { return value; }

// the cruise height kept inside lo .. hi
static inline void limitCruiseHeight(cAirVehicle* air, f32 lo, f32 hi) {
    air->mCruiseHeight = clampInPlace(air->mCruiseHeight, lo, hi);
}

// the flight inputs (cAirVehicleControls's mInputs: turn, side, forward, climb) toward target at the given speed;
// inside radius the inputs are cleared (only the side and the forward braking set, mbLandAtGoal clear) and 1 is returned
int cAirVehicleController::flyTowards(const sGroundXZ& target, f32 radius, f32 speed) {
    f32* input = airVehicleOf(mpUnit)->cAirVehicleControls::mInputs;
    sProbeBody* body = mpUnit->getBody();
    sGroundXZ to;
    to.z = target.z - body->mTransform[3][2];
    to.x = target.x - body->mTransform[3][0];
    f32 lengthSq = to.x * to.x + to.z * to.z;
    f32 distance = psSqrtNewton(lengthSq);
    int arrived;
    if (distance > radius) {
        if (distance) {
            f32 scale = 1.0f / distance;
            to.x *= scale;
            to.z *= scale;
        }
        sGroundXZ forward(body->mTransform[2][0], body->mTransform[2][2]);
        f32 forwardSq = forward.x * forward.x + forward.z * forward.z;
        f32 forwardLength = squareRoot(forwardSq);
        if (forwardLength) {
            f32 scale = 1.0f / forwardLength;
            forward.x *= scale;
            forward.z *= scale;
        }
        sGroundXZ right(body->mTransform[0][0], body->mTransform[0][2]);
        f32 rightSq = right.x * right.x + right.z * right.z;
        f32 rightLength = squareRoot(rightSq);
        if (rightLength) {
            f32 scale = 1.0f / rightLength;
            right.x *= scale;
            right.z *= scale;
        }
        f32 fraction = speed / flightDataOf(this)->mForwardMaxSpeed;
        fraction = clampByOd(fraction, 0.0f, 1.0f);
        if (mbLandAtGoal) {
            input[0] = clampByOd(dotXZ(to, right), -1.0f, 1.0f);
            input[0] *= fraction * airVehicleOf(mpUnit)->mBase->strafeFactor;
        } else {
            input[0] = 0.0f;
        }
        mbStrafeSet = 1;
        input[1] = dotXZ(to, right);
        input[1] = clampByOd(input[1], -1.0f, 1.0f);
        mbTurnSet = 1;
        input[2] = clampByOd(dotXZ(to, forward), -1.0f, 1.0f);
        mbForwardSet = 1;
        if (input[2] < 0.0f) {
            input[1] = input[1] >= 0.0f ? 1.0f : -1.0f;
        }
        input[1] *= fraction;
        input[2] *= fraction;
        reinterpret_cast<cAirVehiclePhysics*>(mpFlightPhysics)->keepAboveGround();
        limitCruiseHeight(airVehicleOf(mpUnit), flightDataOf(this)->mMinHAG, flightDataOf(this)->mMaxHAG);
        f32 ground = mpUnit->mGroundHeight;
        f32 height = body->mTransform[3][1] - ground;
        if (height < flightDataOf(this)->mMinHAG) {
            input[2] = 0.0f;
            mbForwardSet = 1;
        }
        if (__fabsf(height - airVehicleOf(mpUnit)->mCruiseHeight) > 1.0f) {
            input[3] = clampByOd((airVehicleOf(mpUnit)->mCruiseHeight - height) / 25.0f, -1.0f, 1.0f);
            mbClimbSet = 1;
        }
        arrived = 0;
    } else {
        psCopyVec4(input, &gOrigin);
        input[3] = 0.0f;
        arrived = 1;
        if (!mbLandAtGoal && distance > 1.0f) {
            f32 scale = 1.0f / distance;
            to.x *= scale;
            to.z *= scale;
            sGroundXZ right(body->mTransform[0][0], body->mTransform[0][2]);
            normaliseXZ(right);
            input[1] = clampByOd(dotXZ(to, right), -1.0f, 1.0f);
            mbTurnSet = 1;
            sGroundXZ forward(body->mTransform[2][0], body->mTransform[2][2]);
            normaliseXZ(forward);
            input[2] = clampByOd(dotXZ(to, forward), -1.0f, 0.0f);
        }
    }
    return arrived;
}

// fly to the position's x and z; the goal kept as mGoal.mCurrentTarget / mGoal.mStopRadius
int cAirVehicleController::goToPosition(const sVector4* position, int, int, int, int, f32 radius, f32 speed, f32, f32) {
    flyTowards(sGroundXZ(position->x, position->z), radius, speed);
    psCopyVec4(&mGoal.mCurrentTarget, position);
    mGoal.mStopRadius = radius;
    return 1;
}

// the state machine (mFlightState); a unit the local player commands sets mbCommandedByLocalPlayer and clears mbLandAtGoal
void cAirVehicleController::update() {
    if (unitIsCommandedByLocalPlayer(gPlayerControllers, reinterpret_cast<cOrderUnit*>(mpUnit))) {
        mbCommandedByLocalPlayer = 1;
        mbLandAtGoal = 0;
    } else {
        mbCommandedByLocalPlayer = 0;
    }
    switch (mFlightState) {
    case 1:
        stateSpinUp();
        break;
    case 2:
        stateTakeOff();
        break;
    case 3:
        state3();
        break;
    case 7:
        state7();
        break;
    case 5:
        state5();
        break;
    case 6:
        stateSpinDown();
        break;
    case 8:
        state8();
        break;
    case 4:
        state4();
        break;
    case 9:
        state9();
        break;
    case 10:
        state10();
        break;
    }
}

// (state 1): on the ground, the blades speed up by mWindupAccln; state 2 at mMinBladeSpeed
void cAirVehicleController::stateSpinUp() {
    queryAround(0, traceGround());
    clearInputs(0);
    airVehicleOf(mpUnit)->cAirVehicleRig::mBladeSpeed += flightDataOf(this)->mWindupAccln;
    if (airVehicleOf(mpUnit)->cAirVehicleRig::mBladeSpeed >= flightDataOf(this)->mMinBladeSpeed) {
        mFlightState = 2;
    }
}

// The blade speed (mBladeSpeed), read again for the clamp
static inline f32 bladeSpeedOf(const cAirVehicle* vehicle) { f32 speed = vehicle->cAirVehicleRig::mBladeSpeed; return speed; }

// max by the difference select
static inline f32 atLeastByDifference(f32 a, f32 b) { f32 d = a - b; return d >= 0.0f ? a : b; }
// (state 6): the blades slow down by mWindupAccln to 0 (then state 8); the local player's forward or climb input
// above 0.75 starts them again (state 1)
void cAirVehicleController::stateSpinDown() {
    airVehicleOf(mpUnit)->cAirVehicleRig::mBladeSpeed -= flightDataOf(this)->mWindupAccln;
    if (airVehicleOf(mpUnit)->cAirVehicleRig::mBladeSpeed <= 0.0f) {
        airVehicleOf(mpUnit)->cAirVehicleRig::mBladeSpeed = atLeastByDifference(bladeSpeedOf(airVehicleOf(mpUnit)), 0.0f);
        mFlightState = 8;
    }
    if (mbCommandedByLocalPlayer) {
        if (airVehicleOf(mpUnit)->cAirVehicleControls::mInputs[2] > 0.75f || airVehicleOf(mpUnit)->cAirVehicleControls::mInputs[3] > 0.75f) {
            mFlightState = 1;
        }
    }
    queryAround(0, traceGround());
    clearInputs(0);
}

static inline f32 maxByDifference(f32 a, f32 b) { f32 d = a - b; return d >= 0.0f ? a : b; }
static inline f32 minByDifference(f32 a, f32 b) { f32 d = b - a; return d >= 0.0f ? a : b; }
// (state 2): the blades kept in mMinBladeSpeed..mMaxBladeSpeed, full climb; state 3 above mMinHAG
void cAirVehicleController::stateTakeOff() {
    static_cast<cAirVehicle*>(static_cast<cUnit*>(mpUnit))->cAirVehicleRig::mBladeSpeed =
        clampByOd(static_cast<cAirVehicle*>(static_cast<cUnit*>(mpUnit))->cAirVehicleRig::mBladeSpeed, flightDataOf(this)->mMinBladeSpeed, flightDataOf(this)->mMaxBladeSpeed);
    clearInputs(0);
    setClimb(1.0f);
    f32 ground = traceGround();
    if (mpUnit->mPosition.y - ground > flightDataOf(this)->mMinHAG) {
        mFlightState = 3;
        clearInputs(1);
    }
}

// the unit's speed read first and compared as speed < minimum
// the forward input without one set this frame: the cruise speed's share of the maximum (0 for a vehicle with
// no minimum speed); with one, full forward while slower than mForwardMinSpeed
void cAirVehicleController::keepMinimumSpeed() {
    cFlightData* flight = flightDataOf(this);
    if (!mbForwardSet) {
        f32 forward;
        if (0.0f == flight->mForwardMinSpeed) {
            forward = 0.0f;
        } else {
            forward = flight->mCruiseSpeed / flight->mForwardMaxSpeed;
        }
        setForward(forward);
    } else if (0.0f != flight->mForwardMinSpeed) {
        f32 speed = mpUnit->mSpeed;
        if (speed < flight->mForwardMinSpeed) {
            setForward(1.0f);
        }
    }
}

// no forward input (for a vehicle with a minimum speed) unless a player with the command bar's flag
// commands it
void cAirVehicleController::stopForward() {
    // the commanding player is the controller cPlayerController
    cPlayerController* player = reinterpret_cast<cPlayerController*>(mpUnit->mpPlayer);
    if (player && player->interaction().mbCanUseCursor) {
        return;
    }
    f32 forward = 0.0f;
    if (forward != flightDataOf(this)->mForwardMinSpeed) {
        setForward(forward);
    }
}

// climb toward the cruise height (mCruiseHeight) when more than 10 away
void cAirVehicleController::keepCruiseHeight() {
    cAirVehicle* air = airVehicleOf(mpUnit);
    if (__fabsf(air->mPosition.y - air->mCruiseHeight) > 10.0f) {
        f32 climb = (air->mCruiseHeight - air->mPosition.y) / 75.0f;
        setClimb(clampByOd(climb, -1.0f, 1.0f));
    }
}

// the climb input kept within limits: near the lowest height (mMinHAG + 10) it may not sink faster than the
// vertical speed allows, near the highest (mMaxHAG - 10) not climb, both by the vertical share of the velocity
void cAirVehicleController::limitClimb() {
    cAirVehicle* air = airVehicleOf(mpUnit);
    cFlightData* flight = flightDataOf(this);
    f32 rate;
    f32 highest, climb, lowest, height;
    height = air->mPosition.y;
    height -= mpUnit->mGroundHeight;
    climb = air->cAirVehicleControls::mInputs[3];
    lowest = -1.0f;
    highest = 1.0f;
    if (height < 10.0f + flight->mMinHAG && !air->mbHoverHeld) {
        f32 speed = mpUnit->mSpeed;
        if (0.0f == speed) {
            rate = mpUnit->mVelocity.y;
        } else {
            rate = mpUnit->mVelocity.y / speed;
        }
        rate = clampByOd(rate, -1.0f, 1.0f);
        lowest = (flight->mMinHAG - height) / 10.0f;
        lowest -= 1.5f * rate;
        clampInPlaceRef(lowest, -0.5f, 0.5f);
    } else if (height > flight->mMaxHAG - 10.0f) {
        if (!mbCommandedByLocalPlayer) {
            f32 speed = mpUnit->mSpeed;
            if (0.0f == speed) {
                rate = mpUnit->mVelocity.y;
            } else {
                rate = mpUnit->mVelocity.y / speed;
            }
            rate = clampByOd(rate, -1.0f, 1.0f);
            if (height > flight->mMaxHAG) {
                highest = -0.2f + -rate;
            } else {
                highest = (flight->mMaxHAG - height) / 10.0f;
                highest -= 1.5f * rate;
            }
            clampInPlaceRef(highest, -1.0f, 1.0f);
        } else {
            highest = 0.0f;
        }
    }
    setClimb(clampByOd(climb, lowest, highest));
}

// (state 3): flying; a player's vehicle keeps the cruise height at its own, the others keep the minimum speed;
// with mbLandAtGoal set can switch to state 7
void cAirVehicleController::state3() {
    if (!airVehicleOf(mpUnit)->mbHoverHeld && !airVehicleHasPlayerAimTarget(airVehicleOf(mpUnit))) {
        avoidGround();
    }
    if (!mbCommandedByLocalPlayer) {
        keepMinimumSpeed();
    } else {
        if (airVehicleOf(mpUnit)->mbHoverHeld) {
            stopForward();
        } else {
            keepCruiseHeight();
        }
        airVehicleOf(mpUnit)->mCruiseHeight = airVehicleOf(mpUnit)->mPosition.y;
    }
    limitClimb();
    static_cast<cAirVehicle*>(static_cast<cUnit*>(mpUnit))->cAirVehicleRig::mBladeSpeed =
        clampByOd(static_cast<cAirVehicle*>(static_cast<cUnit*>(mpUnit))->cAirVehicleRig::mBladeSpeed, flightDataOf(this)->mMinBladeSpeed, flightDataOf(this)->mMaxBladeSpeed);
    if (mbLandAtGoal) {
        if (isNearGoal()) {
            mFlightState = 7;
        }
    } else if (!mbCommandedByLocalPlayer && hasReachedGoal()) {
        clearInputs(0);
    }
}

// (state 7): the approach to the goal, at half the distance as speed (5 up to mForwardMaxSpeed), turned to the
// heading mHeadingDegrees (degrees, -1 none); state 5 inside the radius once slow (under 7.5) and agrees; a player's
// vehicle goes back to state 3
void cAirVehicleController::state7() {
    if (mbCommandedByLocalPlayer) {
        mFlightState = 3;
        return;
    }
    f32 radius = mGoal.mStopRadius;
    sGroundXZ target(mGoal.mCurrentTarget.x, mGoal.mCurrentTarget.z);
    f32 fastest = flightDataOf(this)->mForwardMaxSpeed;
    sVector4 flat = psSub3Pairs(mpUnit->mPosition, mGoal.mCurrentTarget);
    f32 distance = lengthOnGround(flat);
    f32 speed = clampByDifference(0.5f * distance, 5.0f, fastest);
    flyTowards(target, radius, speed);
    if (mHeadingDegrees != -1) {
        sVector4 heading = gAxisZ;
        turnToHeading(this, heading);
    }
    static_cast<cAirVehicle*>(static_cast<cUnit*>(mpUnit))->cAirVehicleRig::mBladeSpeed =
        clampByOd(static_cast<cAirVehicle*>(static_cast<cUnit*>(mpUnit))->cAirVehicleRig::mBladeSpeed, flightDataOf(this)->mMinBladeSpeed, flightDataOf(this)->mMaxBladeSpeed);
    if (distance < radius && mpUnit->mSpeed < 7.5f && isLevelGround()) {
        mFlightState = 5;
    }
}

// the world sphere query around the unit at height y (radius: the model's size; mask 0x100, 0x1C0 with wide)
void cAirVehicleController::queryAround(int wide, f32 y) {
    sVector4 sphere;
    psCopyVec4(&sphere, &mpUnit->mPosition);
    sphere.y = y;
    u32 mask = 0x100;
    if (wide) {
        mask = 0x1C0;
    }
    sphere.w = mpUnit->mpModel->mpResource->mSize;
    worldQuerySphere(gWorld, &sphere, mask, reinterpret_cast<bool (*)(sVector4*, void*)>(airQueryCallback), this, 3);
}

// (state 5): the landing: down at -1 above 15, slower below; on the ground (0.05) the hold (mbLandAtGoal clear,
// heading none) and state 6 once settled; an AI vehicle away from the goal climbs again (state 2), a player's vehicle
// takes off with forward or climb over 0.75
void cAirVehicleController::state5() {
    if (mbCommandedByLocalPlayer) {
        if (airVehicleOf(mpUnit)->cAirVehicleControls::mInputs[3] > 0.75f || airVehicleOf(mpUnit)->cAirVehicleControls::mInputs[2] > 0.75f) {
            mFlightState = 2;
        }
        clearInputs(0);
    }
    if (mHeadingDegrees != -1) {
        sVector4 heading = gAxisZ;
        turnToHeading(this, heading);
    }
    f32 ground = traceGround();
    f32 height = mpUnit->mPosition.y - ground;
    queryAround(1, ground);
    if (height > 15.0f) {
        setClimb(-1.0f);
    } else {
        setClimb(-(height / 15.0f) - 0.1f);
    }
    static_cast<cAirVehicle*>(static_cast<cUnit*>(mpUnit))->cAirVehicleRig::mBladeSpeed =
        clampByOd(static_cast<cAirVehicle*>(static_cast<cUnit*>(mpUnit))->cAirVehicleRig::mBladeSpeed, flightDataOf(this)->mMinBladeSpeed, flightDataOf(this)->mMaxBladeSpeed);
    if (height <= 0.05f) {
        mbLandAtGoal = 0;
        mHeadingDegrees = -1;
        if (!mbGroundAbove) {
            mFlightState = 6;
        }
    }
    if (!mbCommandedByLocalPlayer && !isNearGoal()) {
        mFlightState = 2;
    }
}

s32 gRunOverWarningMessageTypeId;                       // the type id of cRunOverWarningMessage (event_ids.h)
s8 gRunOverWarningMessageTypeIdGuard;                        // its guard
s32 gAerialManoeuvreOrderMessageTypeId;                       // the type id of cAerialManoeuvreOrderMessage (its users: cAerialAttackOrder ..)
s8 gAerialManoeuvreOrderMessageTypeIdGuard;                        // its guard

// queryAround's sphere callback: a troop that is a player's gets pushed away from the vehicle (500),
// another troop gets the run-over message; while landing (state 5) a vehicle inside 0.75 of the model's size and the air
// vehicle take each other's health as damage (gSkipDamageRules set meanwhile)
extern "C" bool airQueryCallback(sAirQueryHit* hit, cAirVehicleController* self) {
    cMovingUnit* unit = self->mpUnit;
    cUnit* other = hit->mpObject;
    if (other == unit) {
        return true;
    }
    if (other->isKindOf(&cTroop::sClass)) {
        if (other->mpPlayer) {
            sVector4 push = psSub3Pairs(other->mPosition, unit->mPosition);
            push.y = 5.0f;
            f32 length = psSqrtNewton(psLengthSq3(&push));
            if (length > 1e-6f) {
                f32 scale = 1.0f / length;
                push.x *= scale;
                push.y *= scale;
                push.z *= scale;
            } else {
                push.x = push.y = push.z = 0.0f;
            }
            other->applyRamForce(unit, &other->mPosition, 500.0f, &push);
        } else {
            cRunOverWarningMessage message(unit);
            // the inline dispatch written out
            msgQueueDispatch(&static_cast<cMsgQueue&>(*other), &message, getEventTypeId(gRunOverWarningMessageTypeIdGuard, gRunOverWarningMessageTypeId));
        }
        return true;
    }
    if (self->mFlightState == 5) {
        f32 reach = 0.75f * unit->mpModel->mpResource->mSize;
        sVector4 offset = psSub3Pairs(other->mPosition, unit->mPosition);
        if (psLengthSq3(&offset) < reach * reach && other->isKindOf(&cVehicle::sClass)) {
            int health = (int)unit->getHealth();
            int otherHealth = (int)other->getHealth();
            gSkipDamageRules = 1;
            unit->takeDamage((f32)otherHealth, 0, 0x63, 0, 0);
            other->takeDamage((f32)health, 0, 0x63, 0, 0);
            gSkipDamageRules = 0;
        }
    }
    return true;
}

// (state 8): on the ground; the inputs cleared while the player's vehicle is dead or an AI one has reached its goal, else
// the blades start (state 1) with the unit at rest
void cAirVehicleController::state8() {
    if (mbCommandedByLocalPlayer && !objectIsLive(mpUnit)) {
        clearInputs(0);
    } else if (!mbCommandedByLocalPlayer && hasReachedGoal()) {
        clearInputs(0);
    } else {
        mFlightState = 1;
        clearInputs(0);
        psCopyVec4HiFirst(&mpUnit->mLocalVelocity, &gOrigin);
        unitSetVelocity(reinterpret_cast<cPhysicsObject*>(mpUnit), &gOrigin);
    }
}

// (state 4): the goal is the unit's position (radius 40000), state 5
void cAirVehicleController::state4() {
    psCopyVec4(&mGoal.mCurrentTarget, &mpUnit->mPosition);
    mGoal.mStopRadius = 40000.0f;
    mFlightState = 5;
}

// (state 10): forward 0 or 1, the turn drifting by mDriftTurnRate and the climb sinking by mSinkRate a
// second; on the ground the goal is the position and the state 8
void cAirVehicleController::state10() {
    if (canHover()) {
        airVehicleOf(mpUnit)->cAirVehicleControls::mInputs[2] = 0.0f;
    } else {
        airVehicleOf(mpUnit)->cAirVehicleControls::mInputs[2] = 1.0f;
    }
    f32 frame = gFrameTime;
    airVehicleOf(mpUnit)->cAirVehicleControls::mInputs[1] += mDriftTurnRate * frame;
    airVehicleOf(mpUnit)->cAirVehicleControls::mInputs[1] =
        clampInPlace(airVehicleOf(mpUnit)->cAirVehicleControls::mInputs[1], -1.0f, 1.0f);
    mbTurnSet = 1;
    airVehicleOf(mpUnit)->cAirVehicleControls::mInputs[3] -= mSinkRate * frame;
    mbClimbSet = 1;
    cMovingUnit* unit = mpUnit;
    if (unit->mPosition.y <= traceGround()) {
        psCopyVec4(&mGoal.mCurrentTarget, &mpUnit->mPosition);
        mGoal.mStopRadius = 40000.0f;
        mFlightState = 8;
    }
}

// (state 9): forward toward a stop (the local forward speed between -5 and 5); on the ground with
// little speed state 5 with a 25 radius, in the air down to the ground and state 6; leaves the state when the unit asks
void cAirVehicleController::state9() {
    clearInputs(0);
    f32 forward = mpUnit->mLocalVelocity.z;
    if (forward > 5.0f) {
        setForward(-1.0f);
    } else if (forward < -5.0f) {
        setForward(1.0f);
    }
    if (!mbGroundAbove) {
        if (__fabsf(mpUnit->mSpeed) < 5.0f) {
            psCopyVec4(&mGoal.mCurrentTarget, &mpUnit->mPosition);
            mGoal.mStopRadius = 25.0f;
            mFlightState = 5;
        }
    } else {
        psCopyVec4(&mGoal.mCurrentTarget, &mpUnit->mPosition);
        mGoal.mStopRadius = 40000.0f;
        setClimb(-1.0f);
        cMovingUnit* unit = mpUnit;
        if (unit->mPosition.y - traceGround() <= 0.0f) {
            mFlightState = 6;
        }
    }
    if (mpUnit->hasDriver()) {
        endState9();
    }
}

// out of state 9: 8 on the ground, else 3
void cAirVehicleController::endState9() {
    if (mFlightState == 9) {
        cMovingUnit* unit = mpUnit;
        if (unit->mPosition.y - traceGround() <= 0.0f) {
            mFlightState = 8;
        } else {
            mFlightState = 3;
        }
    }
}

// the unit is within twice the goal's radius (the xz distance; kept in mLastDistanceSq)
bool cAirVehicleController::isNearGoal() {
    sVector4 flat = psSub3Pairs(mpUnit->mPosition, mGoal.mCurrentTarget);
    flat.y = 0.0f;
    mLastDistanceSq = psLengthSq3(&flat);
    return mLastDistanceSq <= 4.0f * (mGoal.mStopRadius * mGoal.mStopRadius);
}

// with mbLandAtGoal the base's goal test in a ground state, else the base's
int cAirVehicleController::hasReachedGoal() {
    if (mbLandAtGoal) {
        int reached = 0;
        if (cMovementController::hasReachedGoal() && isGroundState()) {
            reached = 1;
        }
        return reached;
    }
    return cMovementController::hasReachedGoalWithSize();
}

// the vehicle has no minimum speed (it can hover)
bool cAirVehicleController::canHover() {
    return 0.0f == flightDataOf(this)->mForwardMinSpeed;
}

// states 1, 6 and 8 (on the ground)
int cAirVehicleController::isGroundState() {
    switch (mFlightState) {
    case 6:
    case 1:
    case 8:
        return 1;
    }
    return 0;
}

// the ground under a point given by address
static inline f32 terrainHeightAt(const sVector4* p) {
    return getTerrainHeight(0, p->x, p->z);
}

// the climb that keeps a position at least mMinHAG + 10 above the ground (inside the 4096 square) or the water:
// 0.1 more than the missing height over 10, -1 when high enough
f32 cAirVehicleController::climbAbove(sVector4 position) {
    f32 limit;
    f32 climb = -1.0f;
    f32 lowest = flightDataOf(this)->mMinHAG;
    f32 ground = 0.0f;
    if (position.x > -2048.0f && position.x < 2048.0f && position.z > -2048.0f && position.z < 2048.0f) {
        ground = terrainHeightAt(&position);
    }
    if (ground < gWorld->mWaterLevel) {
        ground = gWorld->mWaterLevel;
    }
    f32 height = position.y - ground;
    limit = 10.0f + lowest;
    if (height < limit) {
        climb = 0.1f + (limit - height) / 10.0f;
        climb = clampByOd(climb, -1.0f, 1.0f);
    }
    return climb;
}

// d = a + b over xyz, w a's, written straight into d
static inline void sumInto(sVector4& d, const sVector4& a, const sVector4& b) {
    psAddVec3KeepW(&d, &a, &b);
}

// an AI vehicle's look-ahead: the climb needed above the ground at points ahead along the velocity (to
// mLookAhead seconds, rising by the up axis away from the middle step) sets the lower limit; units in the sphere swept
// ahead push it up or down; mDamageFlashColour follows the lower limit halfway each frame; the climb input is kept between,
// and the turn input clamped when the vehicle is nearly still
void cAirVehicleController::avoidGround() {
    f32 climb;
    sAvoidQuery query;
    sVector4 point;
    f32 lowest = -1.0f;
    f32 highest = 1.0f;
    f32 step;
    f32 minTurn, t, turn, k, maxTurn, one;
    cMovingUnit* unit = mpUnit;
    cFlightData* flight = flightDataOf(this);
    f32 speedSq = unit->mVelocity.x * unit->mVelocity.x + unit->mVelocity.z * unit->mVelocity.z;
    f32 speed = psSqrtNewton(speedSq);
    if (flight->mLookAhead > 0.0f) {
        sVector4 velocity = unit->mVelocity;
        if (0.0f == flight->mForwardMinSpeed) {
            velocity.y = 0.0f;
        } else {
            velocity.y /= 2.0f;
        }
        step = 25.0f;
        if (speed > 1.0f) {
            step = step / speed;
        }
        for (t = step; t <= 4.0f; t += step) {
            cMovingUnit* moving = mpUnit;
            one = 1.0f;
            k = 0.01f;
            f32 fromMiddle = t - one;
            sumInto(point, psAdd3(moving->mPosition, psScale4(psScale4XyFirst(moving->mVelocity, t), flight->mLookAhead)),
                    psScale4XyFirst(moving->mUp, liftAt(speed, k, fromMiddle, flight)));
            lowest = clampByOd(lowest, climbAbove(point), 1.0f);
        }
    }
    turn = airVehicleOf(mpUnit)->cAirVehicleControls::mInputs[1];
    climb = airVehicleOf(mpUnit)->cAirVehicleControls::mInputs[3];
    minTurn = -1.0f;
    maxTurn = 1.0f;
    cAnimatedModel* model = mpUnit->getModel();
    sVector4 sphere;
    sphere.x = model->mWorldEntry[0];
    sphere.y = model->mWorldEntry[1];
    sphere.z = model->mWorldEntry[2];
    sphere.w = model->mBoundingRadius;
    sphere.x += flight->mLookAhead * mpUnit->mVelocity.x;
    sphere.z += flight->mLookAhead * mpUnit->mVelocity.z;
    sphere.w += speed * flight->mLookAhead;
    query.mpUnit = mpUnit;
    query.mCount = 0;
    query.mHighest = highest;
    query.mLowest = lowest;
    if (!mbCommandedByLocalPlayer) {
        worldQuerySphere(gWorld, &sphere, 0xA1721FEB, reinterpret_cast<bool (*)(sVector4*, void*)>(avoidQueryCallback), &query, 3);
        if (query.mCount) {
            highest = query.mHighest;
            lowest = query.mLowest;
        }
    }
    mMinClimbInput = clampByOd(0.5f * (lowest - mMinClimbInput) + mMinClimbInput, -1.0f, 1.0f);
    if (highest < mMinClimbInput) {
        highest = mMinClimbInput;
    }
    setClimb(clampByOd(climb, mMinClimbInput, highest));
    if (mpUnit->mSpeed < 0.1f) {
        setTurn(clampByOd(turn, minTurn, maxTurn));
    }
}

// avoidGround's sphere callback: another unit (not a parked ground vehicle or character)
// whose capsule from its model sphere along its velocity (the radius grown by the cruise height) meets the sphere is
// counted; an air vehicle below the hit makes the vehicle descend (highest -1), anything else climb (lowest 1)
extern "C" bool avoidQueryCallback(sAirQueryHit* hit, sAvoidQuery* query) {
    cAirVehicle* air = airVehicleOf(query->mpUnit);
    cUnit* other = hit->mpObject;
    if (air == other) {
        return true;
    }
    if (other->isKindOf(&cSurfaceVehicle::sClass) && (other->mFlags2E8 & 1)) {
        return true;
    }
    if (other->isKindOf(&cCharacter::sClass) && (other->mFlags2E8 & 1)) {
        return true;
    }
    sVector4 point;
    sCapsule capsule;
    psCopyVec4Pairs(capsule.mTop, air->getModel()->mWorldEntry);
    psCopyVec4(&capsule.mBottom, air->getModel()->mWorldEntry);
    capsule.mTop.w += air->cAirVehicleController::mpFlightPhysics->mpPhysics->mFlightMode->mCruiseHAG;
    capsule.mBottom.w += air->cAirVehicleController::mpFlightPhysics->mpPhysics->mFlightMode->mCruiseHAG;
    const sVector4* velocity = air->getVelocity();
    sVector4 move;
    move.x = velocity->x;
    move.y = velocity->y;
    move.z = velocity->z;
    move.w = 0.0f;
    psAddVec3(&capsule.mBottom, &capsule.mBottom, &move);
    if (capsuleIntersectSphere(&capsule, reinterpret_cast<sSphere*>(hit), &point)) {
        query->mCount++;
        if (other->isKindOf(&cAirVehicle::sClass) && hit->mCentre.y > point.y) {
            query->mHighest = -1.0f;
        } else {
            query->mLowest = 1.0f;
        }
    }
    return true;
}

// the ground under the unit is level enough to land, not when the
// ground is above the probe (mbGroundAbove)
int cAirVehicleController::isLevelGround() {
    if (!mbGroundAbove) {
        cGroundProbe probe;
        mpUnit->traceGround(&probe);
        if (psDot3(&probe.mAim, &gAxisY) > kNearlyOne) {
            return 1;
        }
    }
    return 0;
}

// the four inputs at once (the climb through setClimb)
void cAirVehicleController::setInputs(const sVector4* inputs) {
    psCopyVec4(airVehicleOf(mpUnit)->cAirVehicleControls::mInputs, inputs);
    setClimb(inputs->w);
}

void cAirVehicleController::setTurn(f32 value) {
    airVehicleOf(mpUnit)->cAirVehicleControls::mInputs[1] = value;
    mbTurnSet = 1;
}

// the ground height under the unit
static inline f32 groundUnder(const cMovingUnit* unit) { return unit->mGroundHeight; }

// in state 3 the climb is at most -0.25 at the highest height (mMaxHAG over the ground) and at least 0.25
// the lowest (mMinHAG)
void cAirVehicleController::setClimb(f32 value) {
    if (mFlightState == 3) {
        if (value > 0.0f && mpUnit->mPosition.y >= groundUnder(mpUnit) + flightDataOf(this)->mMaxHAG) {
            { f32 d = -0.25f - value; value = d >= 0.0f ? value : -0.25f; }
        }
        if (value < 0.0f && mpUnit->mPosition.y <= groundUnder(mpUnit) + flightDataOf(this)->mMinHAG) {
            { f32 d = value - 0.25f; value = d >= 0.0f ? value : 0.25f; }
        }
    }
    airVehicleOf(mpUnit)->cAirVehicleControls::mInputs[3] = value;
    mbClimbSet = 1;
}

void cAirVehicleController::setStrafe(f32 value) {
    airVehicleOf(mpUnit)->cAirVehicleControls::mInputs[0] = value;
    mbStrafeSet = 1;
}

void cAirVehicleController::setForward(f32 value) {
    airVehicleOf(mpUnit)->cAirVehicleControls::mInputs[2] = value;
    mbForwardSet = 1;
}

// the inputs not set this frame to 0 (unless keep), then the set flags cleared
void cAirVehicleController::clearInputs(int keep) {
    if (!mbTurnSet && !keep) {
        setTurn(0.0f);
    }
    if (!mbClimbSet && !keep) {
        setClimb(0.0f);
    }
    if (!mbStrafeSet && !keep) {
        setStrafe(0.0f);
    }
    if (!mbForwardSet && !keep) {
        setForward(0.0f);
    }
    mbTurnSet = mbClimbSet = mbStrafeSet = mbForwardSet = 0;
}

void cAirVehicleController::updateSteering() {
}

void cAirVehicleController::updateGroundContact() {
}

// the state machine, the flight state, then the in-bounds record
void cAirVehicleController::applyMovement() {
    update();
    reinterpret_cast<cAirVehiclePhysics*>(mpFlightPhysics)->update();
    recordInBoundsPosition();
}

// the base's, for a live unit
int cAirVehicleController::recordInBoundsPosition() {
    if (objectIsLive(mpUnit)) {
        return cMovementController::recordInBoundsPosition();
    }
    return 0;
}

// global constants other units read too; defined after their uses here
