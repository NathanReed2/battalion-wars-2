// cPlayerSwimOrder: a behaviour that holds the unit's animation in state 0xE, and its two message handlers.
#include "game/net/cMsgNode.h"                  // first: cMsgHandler defined before the order classes (cMsgHandler.h)
#include "game/net/cPlayerSwimOrder.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/net/event_ids.h"
#include "game/net/cPlayerController.h"
#include "game/net/cAttachedWeapon.h"
#include "game/cCharacter.h"
#include "game/cCharacterMovementController.h"
#include "game/sPlayerSettingsValues.h"
#include "game/unit_inlines.h"
#include "game/kuju_ps.h"
#include "game/msl_math_calls.h"
#include "game/scalar_ops.h"

extern f32 gFrameRate;                        // the frame rate

extern s8 gSteepSlopeMessageTypeIdGuard;                         // type id of the message cSteepSlopeMessage (the statics live with the senders)
extern s32 gSteepSlopeMessageTypeId;
extern s8 gOutOfBoundsMessageTypeIdGuard;                         // type id of the message cOutOfBoundsMessage
extern s32 gOutOfBoundsMessageTypeId;

// the type id of a message class
template <class M> int msgTypeId();
template <> inline int msgTypeId<cSteepSlopeMessage>() { return getMsgTypeId(gSteepSlopeMessageTypeIdGuard, gSteepSlopeMessageTypeId); }
template <> inline int msgTypeId<cOutOfBoundsMessage>() { return getMsgTypeId(gOutOfBoundsMessageTypeIdGuard, gOutOfBoundsMessageTypeId); }

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

bool cPlayerSwimOrder::onSteepSlopeMessage(cSteepSlopeMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cPlayerSwimOrder::onOutOfBoundsMessage(cOutOfBoundsMessage* msg) {
    return onMsgA(msg);
}

cPlayerSwimOrder::cPlayerSwimOrder(cOrderUnit* owner) : cOrder(owner, 4, 0) {
    cTroopAnimationStateMachine* animation = mpOwner->getAnimationStateMachine();
    if (animation) {
        animEnterState(animation, 0xE, 1.0f);
    }
    reinterpret_cast<cCharacter*>(owner)->mbShowWeaponModel = 0;
}

// |value| read through a reference
static inline f32 absOf(const f32& value) { return __fabsf(value); }
// the unit holding its position (state 0xE, or 0xF while the item 0x35 is pressed): without the mover's slot 8 the
// animation goes back to state 1 and the order ends; tryTransferPlayer (the pad's action) ends it too; else the pad steers the unit (the
// forward input scaled by the unit's getSwimSpeed / getSwimBackSpeed, the turn through controllerRampTurnInput, a direction of the unit's matrix to
// characterControllerSetVelocityAndTurn), the aim's pitch through controllerScalePitchStep (clamped into the barrel limits once it counts), and the weapon's stopFiring
bool cPlayerSwimOrder::update(f32) {
    cPlayerController* pad;
    cCharacterMovementController* mover = mpOwner->getMoveController();
    cOrderUnit* owner = mpOwner;
    cTroopAnimationStateMachine* animation = owner->getAnimationStateMachine();
    if (!mover->isSwimming()) {
        animEnterState(animation, 1, 1.0f);
        reinterpret_cast<cCharacter*>(owner)->mbShowWeaponModel = 1;
        return true;
    }
    if (animation->mState != 0xE && animation->mState != 0xF) {
        animEnterState(animation, 0xE, 1.0f);
    }
    pad = mpOwner->mpController;
    sVector4 held = pad->mAimPosition;
    if (tryTransferPlayer(pad)) {
        return false;
    }
    mpOwner->mbTransferReady = 1;
    bool pressed = pad->mItemDisabled35 ? 0 : pad->mItem35.mState1;
    if (pressed) {
        animEnterState(animation, 0xF, 1.0f);
    }
    f32 ahead = inputOf(pad, 18) * reinterpret_cast<cCharacter*>(mpOwner)->getSwimSpeed();
    f32 back = inputOf(pad, 19) * reinterpret_cast<cCharacter*>(mpOwner)->getSwimBackSpeed();
    f32 forward = ahead - back;
    f32 turnLeft = inputOf(pad, 20);
    f32 turnRight = inputOf(pad, 21);
    f32 turn = turnRight - turnLeft;
    f32 z = mpOwner->mForward.z;
    f32 heading = (f32)atan2(mpOwner->mForward.x, z);
    controllerRampTurnInput(pad, &turn, 1, gPlayerSettings->LOOK_FACTOR_PER_FRAME, gPlayerSettings->MAX_AIM_TURN_ANGLE_PER_FRAME, heading);
    sVector4 input(0.0f, 0.0f, forward, 0.0f);
    sVector4 direction;
    psXformDir3(&direction, &input, &mpOwner->mRight);
    direction.w = input.w;
    f32 rate = gFrameRate;
    characterControllerSetVelocityAndTurn(mover, &direction, turn * rate);
    f32 pitchDown = inputOf(pad, 25);
    f32 pitchUp = inputOf(pad, 24);
    f32 pitch = pitchUp - pitchDown;
    sVector4 aim = mpOwner->mAimAngles;
    controllerScalePitchStep(pad, &pitch, 0, 1, 1, gPlayerSettings->LOOK_FACTOR_PER_FRAME, gPlayerSettings->MAX_AIM_TURN_ANGLE_PER_FRAME, aim.x);
    if (absOf(pitch) > gPlayerSettings->mMinBarrelInput) {
        aim.x = clampInPlace(aim.x + pitch, gPlayerSettings->MIN_CAM_X, gPlayerSettings->MAX_CAM_X);
        psCopyVec4(&mpOwner->mAimAngles, &aim);
    }
    cAttachedWeapon* weapon = unitSelectWeapon(mpOwner, 1);
    if (weapon) {
        weapon->stopFiring();
    }
    return false;
}

f32 cPlayerSwimOrder::getDamageScale(int state) const {
    cTroopAnimationStateMachine* animation = mpOwner->getAnimationStateMachine();
    if (animation && animation->mState == 0xF && state != 0xC) {
        return 0.0f;
    }
    return 1.0f;
}

int cPlayerSwimOrder::getOrderType() const {
    return 0x18;
}

void* cPlayerSwimOrder::getClassId() {
    return &gPlayerSwimOrderMsgClassId;
}

cPlayerSwimOrder::~cPlayerSwimOrder() {}

// builds the handler list and the two message nodes
cMsgClassId gPlayerSwimOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cPlayerSwimOrder, cSteepSlopeMessage> sSteepSlopeMessageNode(gPlayerSwimOrderMsgClassId, &cPlayerSwimOrder::onSteepSlopeMessage);
static cMsgNode<cPlayerSwimOrder, cOutOfBoundsMessage> sOutOfBoundsMessageNode(gPlayerSwimOrderMsgClassId, &cPlayerSwimOrder::onOutOfBoundsMessage);
