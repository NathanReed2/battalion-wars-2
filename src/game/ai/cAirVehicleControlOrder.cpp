// cSurfaceVehicleControlOrder's fire, cAirVehicleControlOrder and cBuildingControlOrder: the controller behaviours of an air vehicle and of a building (derived
// from cPadControlOrder), a few helpers of the fire, and the building's message handler.
#include "game/net/cMsgNode.h"                  // first: cMsgHandler defined before the order classes (cMsgHandler.h)
#include "game/net/cAirVehicleControlOrder.h"
#include "game/net/cBuildingControlOrder.h"
#include "game/cCamera.h"
#include "game/net/cAttachedWeapon.h"
#include "game/net/cIncomingProjectileMessage.h"
#include "game/net/event_ids.h"
#include "game/cPhysicsObject.h"
#include "game/cCapturePoint.h"
#include "game/cProbeHit.h"                     // gNoObject
#include "game/cObjectId.h"
#include "game/cUnit.h"
#include "game/cAirVehicle.h"
#include "game/cSurfaceVehicle.h"
#include "game/cAirVehiclePhysics.h"
#include "game/net/cGame.h"
#include "game/net/cMissionEndMessage.h"
#include "game/unit_inlines.h"
#include "game/sProjectileBase.h"
#include "game/cAnimatedModel.h"
#include "game/fastSqrt.h"
#include "game/kuju_ps.h"
#include "game/net/cSurfaceVehicleControlOrder.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/cSurfaceVehiclePhysicsBase.h"
#include "game/cSurfaceVehicleBase.h"
#include "game/cObjectRef.h"
#include "game/cMatrix4x4.h"
#include "game/cNodeHierarchy.h"
#include "game/sPlayerSettingsValues.h"
#include "game/cUnitBase.h"
#include "game/net/cPlayerController.h"
#include "game/cInputHelpers.h"
#include "game/cWeapon.h"
#include "game/cPlayerAim.h"
#include "game/cDestroyableObject.h"
#include "game/cCutsceneSkip.h"
#include "game/cProjectile.h"

extern "C" {
bool controllerIsFiring(cPlayerController* controller);
void weaponAimMatrixAtTarget(cAttachedWeapon* weapon, const sVector4* direction, cObjectId* target);   // cWeapon
int unitCanFireSelectedWeapon(cOrderUnit* unit);
class cWeapon;
}
extern f32 gFrameTime;                                // the frame time
extern sVector4 gZeroVector4;
// -pi / 5, defined here for the other users
extern const f32 gReverseDirectionHysteresis = -0.62831855f;
class cAimTargetSearch;
struct sWeaponPlayer;
class cHUD;
class cPlayerAim;
extern "C" {
struct sHUDReticuleView;
void* hudGetReticule(sHUDReticuleView* object);
cNodeHierarchy* modelGetResource(cAnimatedModel* model);
int vehiclePhysicsIsSimulated(cSurfaceVehiclePhysics* controller);              // cSurfaceVehicleControlOrder (the flag byte; tested as a word here)
cHUD* playerGetHUD(cPlayerController* controller);
cOrderUnit* getAimedTarget__12cHUDReticuleFv(void* view);
cObjectIdRef objectGetId(const cUnit* owner);           // (returns the id through the hidden pointer)
void unitSetAngularVelocity(cPhysicsObject* unit, const sVector4* angularVelocity);
}

// the reticule record a getter returns
struct sHUDReticuleView {
  u8 pad_00[0x5C];
  void* mpReticule;
};

static inline f32 lengthSqOf(const sVector4& v) { return vec3SquaredLength(&v); }
static inline void copyTo(sVector4* dst, const sVector4& v) { vec4Copy(dst, &v); }
// the shot's id set from a returned id
static inline void assignShot(cObjectRef* shot, const cObjectIdRef& id) { objectIdAssign(shot, (cObjectId*)&id); }
static inline void setSpin(cPhysicsObject* unit, const sVector4& v) { unitSetAngularVelocity(unit, &v); }

// ready or the camera busy nothing happens; an aim point inside the model's size moves out to it; the weapon turns toward it
// and, when the player fires and a shot leaves, a recoil (unless the physics keeps the flag): the barrel's direction and
// mount point in the unit's frame give a spin (14000 over the moment of inertia, per frame time) and the camera shakes
void cSurfaceVehicleControlOrder::updateWeapons(cPlayerController* controller, int aimArg) {
    cOrderUnit* owner = mpOwner;
    cSurfaceVehiclePhysics* physics = owner->getPhysicsController();
    cSurfaceVehiclePhysicsBase* params = physics->getParams();
    void* viewer = controllerGetCamera(reinterpret_cast<cPlayerController*>(unitGetPlayer(reinterpret_cast<cUnit*>(owner))));
    if (gameAreAllViewsReady() || cameraIsStepping(reinterpret_cast<cCamera*>(viewer))) {
        return;
    }
    if (!unitCanFireSelectedWeapon(owner)) {
        return;
    }
    cAttachedWeapon* weapon = unitSelectWeapon(owner, 1);
    f32 size = modelGetResource(mpOwner->getModel())->mSize;
    if (lengthSqOf(vec3Sub(*reinterpret_cast<sVector4*>(aimArg), objectGetMatrix(mpOwner)->mRow[3])) < size * size) {
        sVector4 direction = vec3Sub(*reinterpret_cast<sVector4*>(aimArg), objectGetMatrix(mpOwner)->mRow[3]);
        vec3Normalize(&direction);
        copyTo(reinterpret_cast<sVector4*>(aimArg), vec3Add(objectGetMatrix(mpOwner)->mRow[3], vec4ScaleInto(direction, size)));
    }
    weaponTurnTowardPoint(reinterpret_cast<cWeapon*>(weapon), reinterpret_cast<sVector4*>(aimArg));
    owner->mpModel->placeJoints();
    if (!weapon->updatePlayerInput(reinterpret_cast<cPlayerController*>(unitGetPlayer(reinterpret_cast<cUnit*>(owner))))) {
        return;
    }
    cObjectRef shot;
    bool useSelection = false;
    if (interactionCanUseCursor(&controller->interaction()) && controllerGetActive(controller)) {
        useSelection = true;
    }
    cOrderUnit* target;
    if (useSelection) {
        target = aimGetCursorTarget(controller->aim());
    } else {
        target = aimGetPickedObject(controller->aim());
    }
    if (!target && weaponUsesReticuleTarget(weapon)) {
        target = getAimedTarget__12cHUDReticuleFv(hudGetReticule(reinterpret_cast<sHUDReticuleView*>(playerGetHUD(controller))));
    }
    if (target) {
        assignShot(&shot, weapon->fireShot(objectGetId(reinterpret_cast<cUnit*>(target)), &gZeroVector4));
    } else {
        assignShot(&shot, weapon->fireShot(cObjectIdRef((const s32*)gNoObject), &gZeroVector4));
    }
    if (!objectIdIsSet(&shot)) {
        return;
    }
    if (vehiclePhysicsIsSimulated(physics)) {
        physics->setFlag64();
        if (!owner->getSurfaceVehicleBase()->mFiringAnimWeapon) {
            unitSetFlagBits(reinterpret_cast<cPhysicsObject*>(owner), 0x200000);
        }
        return;
    }
    sVector4 barrel;
    __ct__8sVector4Fv(&barrel);
    sVector4 mount;
    __ct__8sVector4Fv(&mount);
    sMatrix frame;
    matrixCopyByFloats(reinterpret_cast<cMatrix4x4*>(&frame), &gIdentityMatrix);
    matrixRotateY(&frame, unitGetRotationAngles(reinterpret_cast<cPhysicsObject*>(owner))->y);
    matrixRotateX(&frame, unitGetRotationAngles(reinterpret_cast<cPhysicsObject*>(owner))->x);
    matrixRotateZ(&frame, unitGetRotationAngles(reinterpret_cast<cPhysicsObject*>(owner))->z);
    vec4Copy(&frame.mRow[3], &objectGetMatrix(owner)->mRow[3]);
    matrixInverseTransformDirection(&weapon->mMatrixForward, &frame, &barrel);
    matrixInverseTransformPoint(&weapon->mMatrixPosition, &frame, &mount);
    f32 kick = 14000.0f;
    sVector4 torque;
    __ct__8sVector4Fv(&torque);
    torque.x = kick * -(barrel.y * mount.z);       // each sum in two steps: the second product fused
    torque.x -= kick * (barrel.z * mount.y);
    torque.y = kick * (barrel.z * mount.x);
    torque.y += kick * (barrel.x * mount.z);
    torque.z = kick * (barrel.y * mount.x);
    torque.z += kick * (barrel.x * mount.y);
    sVector4 acceleration = vec3Divide(torque, params->MomentOfInertia);
    setSpin(reinterpret_cast<cPhysicsObject*>(owner),
            vec3Add(*unitGetAngularVelocity(reinterpret_cast<cPhysicsObject*>(owner)), vec4ScaleInto(acceleration, gameGetFrameTime())));
    cameraAddShake(reinterpret_cast<cCamera*>(controllerGetCamera(controller)), 0.05f);
}

extern "C" {
// the reverse of cGame::anyViewNotReady
bool gameAreAllViewsReady() {
    bool ready = true;
    if (gLocalCameras[0] && !(gLocalCameras[0]->mFlags & 4)) {
        ready = false;
    }
    if (gLocalCameras[1] && !(gLocalCameras[1]->mFlags & 4)) {
        ready = false;
    }
    return ready;
}

bool weaponUsesReticuleTarget(cAttachedWeapon* weapon) {
    return (weapon->mpInfo->mFlagsF4 >> 15) & 1;
}

void* hudGetReticule(sHUDReticuleView* object) {
    return object->mpReticule;
}

int objectIdIsSet(const cObjectId* id) {
    return id->mValue != gNoObject[0];
}

void unitSetFlagBits(cPhysicsObject* unit, u32 mask) {
    reinterpret_cast<cSurfaceVehicle*>(unit)->mFlags5F4 |= mask;
}
}

cAirVehicleControlOrder::cAirVehicleControlOrder(cOrderUnit* owner) : cPadControlOrder(owner, 1) {}

// the end-of-mission message reaches the unit first; then the flight inputs and a roll on the stick (17 with 23:
// one way, 16 with 22: the other), then the base update
bool cAirVehicleControlOrder::update(f32 time) {
    cPlayerController* controller;
    if (gGame.mVictoryArmy != -1) {
        cMissionEndMessage message(gGame.mVictoryArmy, 0, 0);
        message.dispatch(queueOf(mpOwner));
        return false;
    }
    cOrderUnit* owner = mpOwner;
    if (gGame.mVictoryDanceArmy == owner->mArmy) {
        cMissionEndMessage message(gGame.mVictoryDanceArmy, 1, 0);
        message.dispatch(queueOf(mpOwner));
        return false;
    }
    if (gGame.mDefeatLamentArmy == owner->mArmy) {
        cMissionEndMessage message(gGame.mDefeatLamentArmy, 0, 1);
        message.dispatch(queueOf(mpOwner));
        return false;
    }
    controller = owner->mpController;
    airSetFlightInputs(this, controller, reinterpret_cast<cAirVehicleController*>(owner->getAirController()));
    cAirVehiclePhysics* roll = reinterpret_cast<cAirVehiclePhysics*>(reinterpret_cast<cAirVehicle*>(owner)->mpFlightPhysics);
    if (roll->canRoll()) {
        if (inputOf(controller, 17) && inputOf(controller, 23)) {
            roll->startRoll(2, 1);
        } else if (inputOf(controller, 16) && inputOf(controller, 22)) {
            roll->startRoll(1, 1);
        }
    }
    return cPadControlOrder::update(time);
}

extern "C" {
// the air vehicle's inputs (cAirVehicleControls's four floats): none while it can hover and the player has no say (the view's
// mTransitionTime at most mTransitionDuration, or the controller frozen), else (0, 1, -1, 0.1); otherwise the player's air inputs
void airSetFlightInputs(cAirVehicleControlOrder* self, cPlayerController* controller, cAirVehicleController* flight) {
    sControllerCameraView* view = controller->mpCamera;
    cAirVehicle& air = *reinterpret_cast<cAirVehicle*>(self->mpOwner);
    f32* inputs = static_cast<cAirVehicleControls&>(air).mInputs;
    bool noSay = view->mTransitionTime <= view->mTransitionDuration;
    if (noSay || controller->mFlags178C) {
        if (static_cast<cAirVehicleController&>(air).canHover()) {
            inputs[0] = 0.0f;
            inputs[2] = 0.0f;
            inputs[3] = 0.0f;
            inputs[1] = 0.0f;
        } else {
            inputs[0] = 0.0f;
            inputs[2] = -1.0f;
            inputs[3] = 0.1f;
            inputs[1] = 1.0f;
        }
    } else {
        inputs[0] = controllerGetAirVehicleInput(controller)->mStrafe;
        inputs[2] = controllerGetAirVehicleInput(controller)->mForward;
        inputs[3] = controllerGetAirVehicleInput(controller)->mClimb;
        inputs[1] = controllerGetAirVehicleInput(controller)->mTurn;
    }
    flight->setInputs(reinterpret_cast<const sVector4*>(inputs));
}
}

// the share of the aim in the direction a falling bullet is fired along (the rest is the barrel's)
f32 gFallingShotAimShare = 0.5f;

// keeps the controller's aim; while the player fires the selected weapon, it fires at the selected (or aimed)
// object along the aim from the weapon; a falling bullet's direction is blended with the barrel's
void cAirVehicleControlOrder::updateWeapons(cPlayerController* controller, int) {
    psCopyVec4HiFirst(&reinterpret_cast<cAirVehicle*>(mpOwner)->mPlayerAim, &controller->mAimPosition);
    cAttachedWeapon* weapon = unitSelectWeapon(mpOwner, 1);
    if (weapon && controllerIsFiring(controller)) {
        cObjectId none = { gNoObject[0] };
        weaponAimMatrixAtTarget(weapon, &gZeroVector4, &none);
        sVector4 direction = psSub3Pairs(controller->mAimPosition, weapon->mMatrixPosition);
        if (bulletFallsAtEndOfLife(reinterpret_cast<sProjectileBase*>(weapon->mpInfo->mpBulletType))) {
            static f32 sBarrelShare = 1.0f - gFallingShotAimShare;
            if (gFallingShotAimShare) {
                f32 length = psSqrtNewton(psLengthSq3(&direction));
                if (length > 0.000001f) {
                    f32 inverse = 1.0f / length;
                    direction.x = direction.x * inverse;
                    direction.y = direction.y * inverse;
                    direction.z = direction.z * inverse;
                } else {
                    direction.z = 0.0f;
                    direction.y = 0.0f;
                    direction.x = 0.0f;
                }
                sVector4 blend = psAdd3(psScale4(direction, gFallingShotAimShare), psScale4(weapon->mpNode->mForward, sBarrelShare));
                psCopyVec4(&direction, &blend);
            }
        }
        cOrderUnit* target;
        bool useSelection = controller->interaction().mbCanUseCursor && controller->mActive;
        if (useSelection) {
            target = controller->mTimer.mpTarget;
        } else {
            target = controller->mpPicked;
        }
        if (target) {
            cObjectIdRef id;
            id.mValue = target->mId;
            weapon->fireShot(id, &direction);
        } else {
            cObjectIdRef id;
            id.mValue = gNoObject[0];
            weapon->fireShot(id, &direction);
        }
    }
}

// the clamp to [lo, hi] as two selects
static inline f32 clampPitch(f32 x, f32 lo, f32 hi) {
    f32 r;
    f32 d = hi - x;
    if (d >= 0.0f) {
        r = x;
    } else {
        r = hi;
    }
    d = r - lo;
    if (d < 0.0f) {
        r = lo;
    }
    return r;
}

// on the ground the air inputs drive the throttle, the pitch (up to pi / 3, at least -1.0471976f) and the yaw (kept
// within +-pi, its history filled); in the air only the pitch, then the base's barrel and turret steps
void cAirVehicleControlOrder::applyAimInput(cPlayerController* controller) {
    cAirVehiclePhysics* roll;
    cOrderUnit* owner = mpOwner;
    sAirVehicleInput* air = controllerGetAirVehicleInput(controller);
    roll = reinterpret_cast<cAirVehiclePhysics*>(reinterpret_cast<cAirVehicle*>(owner)->mpFlightPhysics);
    if (reinterpret_cast<cAirVehicleController*>(owner->getAirController())->isGroundState()) {
        f32* inputs = static_cast<cAirVehicleControls&>(*reinterpret_cast<cAirVehicle*>(owner)).mInputs;
        inputs[0] = air->mStrafe;
        f32 pitchStep = air->mPitch;
        controllerScalePitchStep(controller, &pitchStep, 1, 1, 1, gPlayerSettings->LOOK_FACTOR_PER_FRAME, gPlayerSettings->MAX_AIM_TURN_ANGLE_PER_FRAME, roll->mPitch);
        inputs[1] = air->mTurn;
        controllerRampTurnInput(controller, &inputs[1], 1, gPlayerSettings->LOOK_FACTOR_PER_FRAME, gPlayerSettings->MAX_AIM_TURN_ANGLE_PER_FRAME, roll->mHeading);
        roll->mHeading = roll->mHeading + inputs[1];
        if (roll->mHeading > 3.1415927f) {
            roll->mHeading -= 6.2831855f;
        } else if (roll->mHeading < -3.1415927f) {
            roll->mHeading += 6.2831855f;
        }
        angleHistoryFill(&reinterpret_cast<cAirVehicle*>(owner)->mYawHistory, roll->mHeading);
        roll->mPitch = clampPitch(roll->mPitch + pitchStep, -1.0471976f, 1.0471976f);
    } else {
        f32 pitchStep = controllerGetAirVehicleInput(controller)->mPitch;
        sPlayerSettingsValues* settings = gPlayerSettings;
        controllerScalePitchStep(controller, &pitchStep, 0, 1, !(owner->getInfo()->mUnitFlags & 0x80000), settings->LOOK_FACTOR_PER_FRAME,
                    0.3f * settings->MAX_AIM_TURN_ANGLE_PER_FRAME, roll->mPitch);
        roll->mPitch = roll->mPitch + pitchStep;
        cPadControlOrder::applyAimInput(controller);
    }
}

// inline, its copy follows cPadControlOrder::getClassId's at the end of the file
inline int cAirVehicleControlOrder::handleActionButton(cPlayerController*) {
    return 0;
}

inline cAirVehicleControlOrder::~cAirVehicleControlOrder() {}
