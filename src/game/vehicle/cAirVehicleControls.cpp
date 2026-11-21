// cAirVehicleControls (cAirVehicle's inputs) and cUnitBrainCommand
#include "game/cUnitBrainCommand.h"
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

// x and z of a direction on the ground
struct sGroundXZ {
    sGroundXZ() {}
    sGroundXZ(f32 px, f32 pz) : x(px), z(pz) {}
  f32 x;
  f32 z;
};

static inline f32 dotXZ(const sGroundXZ& a, const sGroundXZ& b) {
    return a.x * b.x + a.z * b.z;
}

// ---- cAirVehicleControls: cAirVehicle's inputs ----

cAirVehicleControls::cAirVehicleControls() : mpBase(0) {
    mInputs[0] = gZeroVector4.x;
    mInputs[1] = gZeroVector4.y;
    mInputs[2] = gZeroVector4.z;
    mInputs[3] = gZeroVector4.w;
}

void cAirVehicleControls::initLimits(cUnit* unit, sAirVehicleBase* base) {
    mpUnit = unit;
    mpBase = base;
}

// a row of the body's matrix (sProbeBody keeps it as floats): 2 the forward axis, 3 the position
static inline const sVector4& bodyRow(sProbeBody* body, int row) {
    return *reinterpret_cast<const sVector4*>(body->mTransform[row]);
}

// the player's aimed object lies too far below: the pitch toward it (atan2 of the height difference over the
// xz distance between the bodies, negated) above the flight data's mfMaxPlayerAimingTilt; false with nothing aimed
bool cAirVehicleControls::aimTiltExceedsMax() {
    f32 pitch = 0.0f;
    cOrderUnit* aimed = reinterpret_cast<cPlayerController*>(mpUnit->mpPlayer)->mpPicked;
    if (aimed) {
        sProbeBody* own = mpUnit->getBody();
        sVector4 to = psSub3(aimed->getBody()->mPosition, bodyRow(own, 3));
        sGroundXZ flat(to.x, to.z);
        pitch = -(f32)atan2(to.y, squareRoot(dotXZ(flat, flat)));
    }
    f32 maxTilt = static_cast<cAirVehicle*>(mpUnit)->cAirVehicleController::mpFlightPhysics->mpPhysics->mFlightMode->mfMaxPlayerAimingTilt;
    return pitch > maxTilt;
}

// the pitch positive, the body below mMinHAG over the ground and the velocity (when not nearly 0) within 45
// degrees of the body's forward row
bool cAirVehicleControls::isMovingForwardBelowMinHAG() {
    f32 value = mpUnit->getPitch();
    f32 y = bodyRow(mpUnit->getBody(), 3).y;
    f32 height = y - static_cast<cAirVehicle*>(mpUnit)->getAirController()->traceGround();
    sVector4 direction = mpUnit->mVelocity;
    f32 lowest = static_cast<cAirVehicle*>(mpUnit)->cAirVehicleController::mpFlightPhysics->mpPhysics->mFlightMode->mMinHAG;
    f32 speedSq = psLengthSq3(&direction);
    f32 length = psSqrtNewton(psLengthSq3(&direction));
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        direction.x *= scale;
        direction.y *= scale;
        direction.z *= scale;
    } else {
        direction.x = direction.y = direction.z = 0.0f;
    }
    sVector4 forward = bodyRow(mpUnit->getBody(), 2);
    f32 dot = psDot3(&direction, &forward);
    bool ahead = false;
    if (speedSq > 1e-4f && dot > 0.707f) {
        ahead = true;
    }
    return value > 0.0f && height < lowest && ahead;
}

// ---- cUnitBrainCommand ----

cUnitBrainCommand::cUnitBrainCommand(cUnit* owner) : mpOwner(owner) {
}

cUnitBrainCommand::~cUnitBrainCommand() {
}
