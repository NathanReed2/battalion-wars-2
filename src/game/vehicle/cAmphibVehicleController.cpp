// cAmphibVehicleController and cAmphibVehicleNetState
#include "game/cAmphibVehicleNetState.h"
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

// ---- cAmphibVehicleController: cAmphibVehicle's movement controller ----

cAmphibVehicleController::cAmphibVehicleController(cMovingUnit* unit) : cSurfaceVehicleController(unit) {
}

cAmphibVehicleController::~cAmphibVehicleController() {
}

// keeps the vehicle on the ground it floats over (flag 8 of mFlags5F4 while it does): the ground
// height under the unit less its float height, when the ground is above the probe start, with its normal
void cAmphibVehicleController::updateWaterContact() {
    cMovingUnit* unit = mpUnit;
    sWaterHit ground;
    ground.mPosition.y = -1.0f;
    psCopyVec4Pairs(ground.mPosition, &unit->mPosition);
    getGroundHeight(&ground);
    unit->mFlags5F4 &= ~8;
    if (ground.mPosition.y >= 0.0f) {
        f32 offset = unit->getDraft();
        if (ground.mPosition.y > mProbe.mStart.y + offset) {
            mProbe.mStart.y = ground.mPosition.y - offset;
            psCopyVec4(&mProbe.mAim, &ground.mNormal);
            unit->mFlags5F4 |= 8;
        }
    }
}

f32 cSurfaceVehicleController::getMinSlopeNormalY() {
    return 0.819f;
}

f32 cSurfaceVehicleController::getSpeed() {
    return mDriveSpeed;
}

void cAmphibVehicleController::applyMovement() {
}

// ---- cAmphibVehicleNetState ----

void cAmphibVehicleNetState::sendState() {
}

cAmphibVehicleNetState::~cAmphibVehicleNetState() {
}
