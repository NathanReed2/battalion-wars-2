// cPadControlOrder: the base of the unit behaviours that read the player's controller, and its message handlers.
#include "game/cObject.h"
#include "game/net/cPadControlOrder.h"
#include "game/net/cMsgNode.h"
#include "game/net/cPassengerLeftMessage.h"
#include "game/net/cProjectileDodgeEvent.h"
#include "game/net/cUnloadPassengersOrderMessage.h"
#include "game/cCharacterMovementController.h"
#include "game/cBuildingImp.h"
#include "game/cObjectId.h"
#include "game/net/event_ids.h"
#include "game/net/net6_calls.h"
#include "game/net/cExitCarrierMessage.h"
#include "game/net/cAttachedWeapon.h"
#include "game/net/cPlayerControllers.h"
#include "game/sPlayerSettingsValues.h"
#include "game/cCapturePoint.h"
#include "game/cBuilding.h"
#include "game/cWaterVehicle.h"
#include "game/cUnit.h"
#include "game/aim_math.h"
#include "game/kuju_ps.h"
#include "game/msl_math_calls.h"
#include "game/unit_inlines.h"
#include "game/net/cOrder.h"
#include "game/scalar_ops.h"
#include "game/cUnitCarrier.h"
#include "game/net/cPlayerController.h"

extern s8 gOutOfBoundsMessageTypeIdGuard;                         // type id of the message cOutOfBoundsMessage (the statics live with the senders)
extern s32 gOutOfBoundsMessageTypeId;
extern s8 gProjectileDodgeMessageTypeIdGuard;                         // type id of the message cProjectileDodgeEvent
extern s32 gProjectileDodgeMessageTypeId;

// the type id of a message class
template <class M> int msgTypeId();
template <> inline int msgTypeId<cPassengerLeftMessage>() { return getMsgTypeId(gPassengerLeftMessageTypeIdGuard, gPassengerLeftMessageTypeId); }
template <> inline int msgTypeId<cProjectileDodgeEvent>() { return getMsgTypeId(gProjectileDodgeMessageTypeIdGuard, gProjectileDodgeMessageTypeId); }
template <> inline int msgTypeId<cUnloadPassengersOrderMessage>() { return getMsgTypeId(gUnloadPassengersOrderMessageTypeIdGuard, gUnloadPassengersOrderMessageTypeId); }
template <> inline int msgTypeId<cOutOfBoundsMessage>() { return getMsgTypeId(gOutOfBoundsMessageTypeIdGuard, gOutOfBoundsMessageTypeId); }
template <> inline int msgTypeId<cFallingMessage>() { return getMsgTypeId(gFallingMessageTypeIdGuard, gFallingMessageTypeId); }

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

extern f32 kCameraSlideThreshold;

extern "C" {
void unitNotifyPlayer(cOrderUnit* unit);
void unitBindController(cOrderUnit* unit, cPlayerController* controller);
void controllerTrackNearestMissile(cPlayerController* controller, cObjectId object, f32 value);     // cPlayerController (the object goes by a copy)
void controllerOnMissileGone(cPlayerController* controller, cObjectId object);                // cPlayerController
}

bool cPadControlOrder::onOutOfBoundsMessage(cOutOfBoundsMessage* msg) {
    return onMsgA(msg);
}

bool cPadControlOrder::onFallingMessage(cFallingMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

cPadControlOrder::cPadControlOrder(cOrderUnit* owner, int kind) : cOrder(owner, kind, 0) {}

// the behaviour of a unit the player drives: takes the controller (the local player's when the unit has none) and runs the aim and the buttons
bool cPadControlOrder::update(f32) {
    cPlayerController* controller = mpOwner->mpController;
    if (!controller) {
        controller = reinterpret_cast<cPlayerController*>(gPlayerControllers->mpPlayer[0]);
        if (controller->mpOwnUnit == mpOwner) {
            unitBindController(mpOwner, controller);
        } else {
            orderReplaceActions(this, mpOwner->createDefaultOrder(0));
            return false;
        }
    }
    if (handleActionButton(controller) || tryTransferPlayer(controller)) {
        return false;
    }
    applyAimInput(controller);
    sVector4 aim;
    psCopyVec4Pairs(aim, &controller->mAimPosition);
    if (!controller->interaction().mbCanUseCursor && controller->mpCamera->mCameraSlide > kCameraSlideThreshold && !controller->mpPicked) {
        mpOwner->adjustAimPoint(&aim);
    }
    updateWeapons(controller, reinterpret_cast<int>(&aim));
    return false;
}

void cPadControlOrder::updateWeapons(cPlayerController*, int) {}

// the button (item 0x36): the unit's seat or its carrier gets the turn event and the order to board
int cPadControlOrder::handleActionButton(cPlayerController* controller) {
    sControllerCameraView* view;
    cOrderUnit* owner = mpOwner;
    int pressed;
    if (controller->mItemDisabled36) {
        pressed = 0;
    } else {
        pressed = controller->mItem36.mState1;
    }
    if (pressed && canLeave()) {
        controller->mItem36.mState1 = 0;
        controllerMarkBoardButtonPress(controller);
        cOrderUnit* target = reinterpret_cast<cOrderUnit*>(reinterpret_cast<cUnitCarrier*>(owner)->mpPlayerPassenger);
        view = controller->mpCamera;
        if (!target) {
            int seatIndex = owner->findOccupiedSeat(0);
            if (seatIndex >= 0) {
                sSeat* seat = reinterpret_cast<sSeat*>(owner->getSeat(seatIndex));
                if (seat && seat->mpUnit) {
                    if (!seatIsLocked(seat) || owner->canOverrideSeatLock()) {
                        target = reinterpret_cast<cOrderUnit*>(seat->mpUnit);
                    }
                }
            }
        }
        if (target) {
            owner->onPlayerLeaving();
            cExitCarrierMessage event(&view->mForward.x, 1.0f, false, 0.0f, 1);
            if (owner->isKindOf(&cCapturePoint::sClass)) {
                event.mJumpScale = 0.0f;
            }
            event.mPlayerController = reinterpret_cast<u32>(controller);
            int typeId = cExitCarrierMessage::typeId();
            msgQueueDispatch(queueOf(target), &event, typeId);
            unitTransferPlayer(reinterpret_cast<cNetObject*>(owner), reinterpret_cast<cNetObject*>(target), 1, 5, 1);
            return 1;
        }
    }
    return 0;
}

bool cPadControlOrder::canLeave() {
    cPlayerController* controller = mpOwner->mpController;
    return !(controller->mTimer.mpTarget && controller->mActive);
}

// |value| read through a reference
static inline f32 absOf(const f32& value) { return __fabsf(value); }

// the aim input steps the unit barrel (x) and turret (y) angles, kept within the limits of its weapon
void cPadControlOrder::applyAimInput(cPlayerController* controller) {
    cOrderUnit* owner = mpOwner;
    cAttachedWeapon* weapon = unitSelectWeapon(owner, 0);
    f32 minus = inputOf(controller, 5);
    f32 plus = inputOf(controller, 4);
    f32 barrelStep = plus - minus;
    f32 turretStep;
    if (!controller->interaction().mbCanUseCursor && inputOf(controller, 60) && !mpOwner->isKindOf(&cBuilding::sClass) && !mpOwner->isKindOf(&cWaterVehicle::sClass)) {
        turretStep = 0.0f;
    } else {
        f32 right = inputOf(controller, 7);
        f32 left = inputOf(controller, 6);
        turretStep = left - right;
    }
    sVector4 aim;
    aim.x = owner->mAimAngles.x;
    aim.y = owner->mAimAngles.y;
    aim.z = owner->mAimAngles.z;
    aim.w = owner->mAimAngles.w;
    controllerScalePitchStep(controller, &barrelStep, 0, 1, 1, gPlayerSettings->LOOK_FACTOR_PER_FRAME, gPlayerSettings->MAX_AIM_TURN_ANGLE_PER_FRAME, aim.x);
    if (absOf(barrelStep) > gPlayerSettings->mMinBarrelInput) {
        aim.x += barrelStep;
        if (weapon) {
            aim.x = clampByNamedDifferences(aim.x, weapon->mpInfo->mMinBarrelAngle, weapon->mpInfo->mMaxBarrelAngle);
        } else {
            aim.x = clampByNamedDifferences(aim.x, gPlayerSettings->MIN_CAM_X, gPlayerSettings->MAX_CAM_X);
        }
    }
    controllerRampTurnInput(controller, &turretStep, 1, -gPlayerSettings->LOOK_FACTOR_PER_FRAME, gPlayerSettings->MAX_AIM_TURN_ANGLE_PER_FRAME, aim.y);
    if (absOf(turretStep) > gPlayerSettings->mMinTurretInput) {
        if (weapon) {
            f32 lower = weapon->mpInfo->mMinTurretAngle;
            f32 upper = weapon->mpInfo->mMaxTurretAngle;
            if (!(lower <= -3.1241393f && upper >= 3.1241393f)) {
                f32 z = owner->mForward.z;
                f32 base = wrapAngle(atan2(owner->mForward.x, z));
                f32 relative = wrapAngleSigned(aim.y - base);
                relative = clampByNamedDifferences(relative, lower, upper);
                aim.y = wrapAngle(relative + base);
            }
        }
        aim.y = fmod(aim.y + turretStep, 6.2831855f);
    }
    psCopyVec4HiFirst(&owner->mAimAngles, &aim);
}

int cPadControlOrder::getControlMode() {
    return 0;
}

// shows the unit's attachment and runs the owner's slot 0x5D0 with the event's flags
bool cPadControlOrder::onUnloadPassengersOrderMessage(cUnloadPassengersOrderMessage* msg) {
    if (!mpOwner->isKindOf(&cBuildingImp::sClass)) {
        mpOwner->getMoveController()->stop();
    }
    mpOwner->unloadPassengers(msg->mbAll, msg->mbForce);
    return false;
}

bool cPadControlOrder::onPassengerLeftMessage(cPassengerLeftMessage* msg) {
    if (!mpOwner->getPassengerCount()) {
        if (!objectIsLive(reinterpret_cast<cObject*>(msg->mpUnit))) {
            unitNotifyPlayer(mpOwner);
        }
    }
    return true;
}

// hands the message's object to the controller
bool cPadControlOrder::onProjectileDodgeMessage(cProjectileDodgeEvent* __restrict msg) {
    if (mpOwner->mpController) {
        if (msg->mKind == 0) {
            controllerTrackNearestMissile(mpOwner->mpController, msg->mProjectileId, msg->mDistanceSq);
        } else if (msg->mKind == 1) {
            controllerOnMissileGone(mpOwner->mpController, msg->mProjectileId);
        }
    }
    return false;
}

// builds the handler list and the five message nodes
cMsgClassId gPadControlOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cPadControlOrder, cPassengerLeftMessage> sPassengerLeftMessageNode(gPadControlOrderMsgClassId, &cPadControlOrder::onPassengerLeftMessage);
static cMsgNode<cPadControlOrder, cProjectileDodgeEvent> sProjectileDodgeEventNode(gPadControlOrderMsgClassId, &cPadControlOrder::onProjectileDodgeMessage);
static cMsgNode<cPadControlOrder, cUnloadPassengersOrderMessage> sUnloadPassengersOrderMessageNode(gPadControlOrderMsgClassId, &cPadControlOrder::onUnloadPassengersOrderMessage);
static cMsgNode<cPadControlOrder, cOutOfBoundsMessage> sOutOfBoundsMessageNode(gPadControlOrderMsgClassId, &cPadControlOrder::onOutOfBoundsMessage);
static cMsgNode<cPadControlOrder, cFallingMessage> sFallingMessageNode(gPadControlOrderMsgClassId, &cPadControlOrder::onFallingMessage);
