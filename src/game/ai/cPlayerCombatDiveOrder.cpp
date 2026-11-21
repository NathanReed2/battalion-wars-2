// cPlayerCombatDiveOrder: a behaviour of the cCombatDiveOrder family and its two message handlers.
#include "game/net/cPlayerCombatDiveOrder.h"
#include "game/net/event_ids.h"
#include "game/net/cPlayerController.h"
#include "game/net/cAttachedWeapon.h"
#include "game/net/cPlayerJumpOrder.h"
#include "game/net/cActionStack.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/cCharacterMovementController.h"
#include "game/sPlayerSettingsValues.h"
#include "game/unit_inlines.h"
#include "game/net/sUnitProfile.h"
#include "game/msl_math_calls.h"

extern f32 gFrameRate;                        // the frame rate
extern f32 gJumpHeightScale;

extern s8 gOutOfBoundsMessageTypeIdGuard;                         // type id of the message cOutOfBoundsMessage (the statics live with the senders)
extern s32 gOutOfBoundsMessageTypeId;

// the type id of a message class
template <class M> int msgTypeId();
template <> inline int msgTypeId<cOutOfBoundsMessage>() { return getMsgTypeId(gOutOfBoundsMessageTypeIdGuard, gOutOfBoundsMessageTypeId); }
template <> inline int msgTypeId<cFallingMessage>() { return getMsgTypeId(gFallingMessageTypeIdGuard, gFallingMessageTypeId); }

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

bool cPlayerCombatDiveOrder::onOutOfBoundsMessage(cOutOfBoundsMessage* msg) {
    return onMsgA(msg);
}

// with a controller the pad turns the unit (inputs 21 - 20 while the interaction's mbCanUseCursor is set, through
// controllerRampTurnInput with the heading) by the mover around the unit's rect; in phase 2 the order holds until the animation is
// state 0x10, else the base update runs (also without a controller)
bool cPlayerCombatDiveOrder::update(f32 time) {
    cPlayerController* pad = mpOwner->mpController;
    if (!pad) {
        return cCombatDiveOrder::update(time);
    }
    cCharacterMovementController* mover = mpOwner->getMoveController();
    sVector4 held = pad->mAimPosition;
    f32 turn = 0.0f;
    if (pad->interaction().mbCanUseCursor) {
        f32 turnLeft = inputOf(pad, 20);
        f32 turnRight = inputOf(pad, 21);
        turn = turnRight - turnLeft;
    }
    f32 z = mpOwner->mForward.z;
    f32 heading = (f32)atan2(mpOwner->mForward.x, z);
    controllerRampTurnInput(pad, &turn, 1, gPlayerSettings->LOOK_FACTOR_PER_FRAME, gPlayerSettings->MAX_AIM_TURN_ANGLE_PER_FRAME, heading);
    f32 rate = gFrameRate;
    characterControllerSetVelocityAndTurn(mover, &mpOwner->mRect, turn * rate);
    int state = mpOwner->getAnimationStateMachine()->mState;
    if (mFlags == 2 && state != 0x10) {
        return true;
    }
    return cCombatDiveOrder::update(time);
}

f32 cPlayerCombatDiveOrder::getDamageScale(int) const {
    return 0.2f;
}

// the message starts a cPlayerJumpOrder action at the unit's rect (its y from the unit's profile), after the
// current kind-5 action stops
bool cPlayerCombatDiveOrder::onFallingMessage(cFallingMessage* msg) {
    cActionStack* actions = mpActions;
    cAttachedWeapon* weapon = unitSelectWeapon(mpOwner, 1);
    if (weapon) {
        weapon->stopFiring();
    }
    f32 rect[4];
    cOrderUnit* unit = mpOwner;
    rect[0] = unit->mRect.x;
    rect[1] = unit->mRect.y;
    rect[2] = unit->mRect.z;
    rect[3] = unit->mRect.w;
    rect[1] = gJumpHeightScale * mpOwner->getTypeData()->mJumpHeight;
    cPlayerJumpOrder* order = new cPlayerJumpOrder(mpOwner, rect, false, 0, 0.0f, 0);
    if (order) {
        actionStackStopCurrentOfKind5(actions);
        actionStackPushAction(actions, order);
    }
    return false;
}

void* cPlayerCombatDiveOrder::getClassId() {
    return &gPlayerCombatDiveOrderMsgClassId;
}

int cPlayerCombatDiveOrder::getOrderType() const {
    return 0x18;
}

cPlayerCombatDiveOrder::~cPlayerCombatDiveOrder() {}

// builds the handler list and the two message nodes
cMsgClassId gPlayerCombatDiveOrderMsgClassId(&gCombatDiveOrderMsgClassId);
static cMsgNode<cPlayerCombatDiveOrder, cOutOfBoundsMessage> sOutOfBoundsMessageNode(gPlayerCombatDiveOrderMsgClassId, &cPlayerCombatDiveOrder::onOutOfBoundsMessage);
static cMsgNode<cPlayerCombatDiveOrder, cFallingMessage> sFallingMessageNode(gPlayerCombatDiveOrderMsgClassId, &cPlayerCombatDiveOrder::onFallingMessage);
