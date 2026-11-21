// Two behaviours: cBeachOrder (walks a water vehicle to a destination) and cIdleOrder (a plain behaviour with 18 message handlers).
#include "game/cTroopAnimationStateMachine.h"
#include "game/cIdleOrder.h"
#include "game/net/cBeachOrder.h"
#include "game/cCharacter.h"
#include "game/cCharacterMovementController.h"
#include "game/net/cGuardPositionOrderMessage.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/cPhysicsObject.h"
#include "game/cAnimatedModel.h"
#include "game/cWorld.h"
#include "game/cMovementController.h"
#include "game/cSurfaceVehicleController.h"
#include "game/cVehicleCollisionResponse.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/cWaterVehiclePhysicsBase.h"
#include "game/cDamagedMessage.h"
#include "game/collision_tests.h"
#include "game/ground_height_calls.h"
#include "game/net/cExitCarrierMessage.h"
#include "game/net/cObjectInReachMessage.h"
#include "game/net/cPushMessage.h"
#include "game/net/cMsgNode.h"
#include <math.h>

extern "C" {
void* unitGetMovement(cOrderUnit* unit);                     // (the movement command)
cMovementController* unitGetMoveController(void* block);
cMovementController* waterVehicleGetMoveController(void* block);
int unitTurnToPosition(void* block, const sVector4* position, f32 angle);   // 1 once turned
void unitStopMovement(void* block, int value);
int unitIsHostileTo(cUnit* unit, cUnit* other);
f32 randomFloatBelow(f32 limit);

}
class cProbeHit;

// a hit's reaction message: no source, flag 14 set, flag 15 the owner's !mRemote (flag 16 is 1)
inline cDamagedMessage::cDamagedMessage(cNetObject* source, bool flag14, bool flag15)
    : mAmount(0.0f), mpSource(source), mFlag14(flag14), mFlag15(flag15), mFlag16(1) {}

extern f32 gFrameTime;                        // one frame (1/60 s)

extern sVector4 gAxisZ;

// the heading (0, 0, 1) turned by the angle; the target starts 30 units back from the destination along it
static inline void rotateAboutY(sVector4& v, f32 sine, f32 cosine) {
    f32 x = v.x;
    f32 z = v.z;
    v.z = cosine * z - sine * x;
    v.x = sine * z + cosine * x;
}

cBeachOrder::cBeachOrder(cOrderUnit* owner, f32 angle, f32 radius, const sVector4* position, bool flag)
    : cMoveToTargetOrder(owner, 2, 4, 2) {
    mbUnloadPassengers = flag;
    mDestination = *position;
    mbShoreFound = 0;
    mHeading = angle;
    mTargetRadius = radius;
    mState = 0;
    psCopyVec4(&mHeadingDirection, &gAxisZ);
    f32 turn = mHeading;
    f32 sine = sin(turn);
    f32 cosine = cos(turn);
    rotateAboutY(mHeadingDirection, sine, cosine);
    sVector4 start = psSub3(mDestination, scaled(mHeadingDirection, 30.0f));
    targetRefSetPosition(&mTarget, &start, mTargetRadius);
}

cBeachOrder::~cBeachOrder() {
    clearBeached();
}

void cBeachOrder::onReplaced() {
    clearBeached();
}

// state 0's subtraction through psSubVec3From; state 1: the distance before the position copy
// and the scale's zw pair before xy (psScale4XyFirst)
// 0 waits on the water (or lowers the destination to the ground), 1 turns to the heading, 2 steers to the
// destination, 3 stops there and (once, mbPreferWaypointLinks) sends the passengers an event with the heading; then rams hostile units
bool cBeachOrder::update(f32 dt) {
    bool done = false;
    sVector4 back = psScale4(mHeadingDirection, 30.0f);
    sVector4 position;
    cOrderUnit* owner = mpOwner;
    switch (mState) {
    case 0:
        if (!mbShoreFound) {
            sWaterHit hit;
            psCopyVec4Pairs(hit.mPosition, &mDestination);
            f32 water = getGroundHeight(&hit);
            f32 ground = getTerrainHeight(0, mDestination.x, mDestination.z);
            if (water > 0.1f + ground) {
                mbShoreFound = 1;
            } else {
                psSubVec3From(&mDestination, &mHeadingDirection);
                mDestination.y = ground;
                targetRefSetPosition(&mTarget, &psSub3(mDestination, back), mTargetRadius);
            }
        }
        done = cMoveToTargetOrder::update(dt);
        break;
    case 1: {
        f32 reach = owner->getModel()->mBoundingRadius;
        cMovementController* controller = unitGetMoveController(unitGetMovement(owner));
        f32 distance = 0.1f + (reach + controller->mGoal.mStopRadius);
        position = mpOwner->mPosition;
        sVector4 aim = psAdd3(position, psScale4XyFirst(mHeadingDirection, distance));
        if (unitTurnToPosition(unitGetMovement(owner), &aim, 0.034906585f) == 1) {
            mState = 2;
        }
        break;
    }
    case 2: {
        sVector4 offset = psSub3(mDestination, owner->mPosition);
        offset.y = 0.0f;
        cSurfaceVehicleController* steer = reinterpret_cast<cSurfaceVehicleController*>(waterVehicleGetMoveController(unitGetMovement(owner)));
        f32 heading = atan2f(offset.x, offset.z);
        steerSetDrive(steer, 0, 0, static_cast<cWaterVehiclePhysicsBase*>(owner->getPhysicsController()->mpParams)->mBeachingSpeed, heading, 0.0f);
        f32 near = owner->getModel()->mBoundingRadius;
        near *= 0.75f;
        if (psLengthSq3(&offset) < near * near) {
            mState = 3;
        }
        break;
    }
    case 3:
        unitStopMovement(unitGetMovement(owner), 0);
        reinterpret_cast<cWaterVehicle*>(owner)->mbBeached = 1;
        if (mbUnloadPassengers && reinterpret_cast<cWaterVehicle*>(owner)->mDiveAnimState == 3) {
            sVector4 heading;
            heading.x = owner->mForward.x;
            heading.z = owner->mForward.z;
            heading.w = owner->mForward.w;
            heading.y = 0.0f;
            for (int seat = 1; seat < 10; seat++) {
                cUnit* passenger = reinterpret_cast<sSeat*>(owner->getSeat(seat))->mpUnit;
                if (passenger) {
                    cExitCarrierMessage event(&heading.x, 1.0f, false, 0.0f, 1);
                    event.send(&static_cast<cMsgQueue&>(*passenger));
                }
            }
            mbUnloadPassengers = 0;
        }
        break;
    }
    worldQuerySphere(gWorld, reinterpret_cast<sVector4*>(mpOwner->mpModel->mWorldEntry), 0x1C0, hostileTouchDamageCallback, this, 3);
    return done;
}

// the shape whose bounding sphere the world's sphere query reports
static inline sCollisionShape* shapeOfSphere(sVector4* sphere) {
    return reinterpret_cast<sCollisionShape*>(reinterpret_cast<u8*>(sphere) - offsetof(sCollisionShape, mSphere));
}

// the owner of the behaviour the query was given
static inline cOrderUnit* ownerOfUser(void* user) {
    cOrderUnit* owner = static_cast<cBeachOrder*>(user)->mpOwner;
    return owner;
}

// the sphere query's callback: a hostile unit that touches the owner takes a third of its maximum health a second
extern "C" bool hostileTouchDamageCallback(sVector4* sphere, void* user) {
    cOrderUnit* owner = ownerOfUser(user);
    cUnit* other = reinterpret_cast<cUnit*>(shapeOfSphere(sphere)->mpOwner);
    if (!unitIsHostileTo(other, reinterpret_cast<cUnit*>(owner))) {
        return true;
    }
    sContact contact;
    sCollisionShape* ownerShape = reinterpret_cast<sCollisionShape*>(owner->getModel());
    if (collisionShapeVsShape(reinterpret_cast<sCollisionShape*>(reinterpret_cast<cOrderUnit*>(other)->getModel()), &contact,
                              ownerShape, 0)) {
        f32 frame = gFrameTime;
        cPhysicsObject* victim = reinterpret_cast<cPhysicsObject*>(other);
        f32 third = (f32)reinterpret_cast<cOrderUnit*>(other)->part88().getMaxHealth() / 3.0f;
        victim->takeDamage(0, 0x63, 0, 0, third * frame);
    }
    return true;
}

bool cBeachOrder::onReachedTarget() {
    cOrderUnit* owner = mpOwner;
    switch (mState) {
    case 0:
        targetRefSetPosition(&mTarget, &mDestination, mTargetRadius);
        reinterpret_cast<cWaterVehicle*>(owner)->mBeachState = 1;
        mState = 1;
        break;
    case 1:                                     // the other states have nothing to do here
    case 2:
        break;
    }
    return false;
}

int cBeachOrder::getMarkerState() const {
    return 4;
}

int cBeachOrder::getOrderType() const {
    return 0x2E;
}

int cBeachOrder::allowsPassingAttacks() {
    return 1;
}

// the handlers that leave a message to the base class
bool cIdleOrder::onFallingMessage(cFallingMessage* msg) { return orderIgnoreMessage(this, msg); }
bool cIdleOrder::onFollowObjectOrderMessage(cFollowObjectOrderMessage* msg) { return orderIgnoreMessage(this, msg); }
bool cIdleOrder::onGoToAreaOrderMessage(cGoToAreaOrderMessage* msg) { return orderIgnoreMessage(this, msg); }
bool cIdleOrder::onFollowWaypointOrderMessage(cFollowWaypointOrderMessage* msg) { return orderIgnoreMessage(this, msg); }
bool cIdleOrder::onEnterVehicleOrderMessage(cEnterVehicleOrderMessage* msg) { return orderIgnoreMessage(this, msg); }
bool cIdleOrder::onEnterCapturePointOrderMessage(cEnterCapturePointOrderMessage* msg) { return orderIgnoreMessage(this, msg); }
bool cIdleOrder::onAttackTargetOrderMessage(cAttackTargetOrderMessage* msg) { return orderIgnoreMessage(this, msg); }
bool cIdleOrder::onIncomingProjectileMessage(cIncomingProjectileMessage* msg) { return orderIgnoreMessage(this, msg); }
bool cIdleOrder::onObjectInReachMessage(cObjectInReachMessage* msg) { return orderIgnoreMessage(this, msg); }
bool cIdleOrder::onUnusedOrderMessageA(cUnusedOrderMessageA* msg) { return orderIgnoreMessage(this, msg); }
bool cIdleOrder::onEnemyNotificationEvent(cEnemyNotificationEvent* msg) { return orderIgnoreMessage(this, msg); }
bool cIdleOrder::onPassengerEnteredMessage(cPassengerEnteredMessage* msg) { return orderIgnoreMessage(this, msg); }
bool cIdleOrder::onPassengerLeftMessage(cPassengerLeftMessage* msg) { return orderIgnoreMessage(this, msg); }
bool cIdleOrder::onControlTransferMessage(cControlTransferMessage* msg) { return orderIgnoreMessage(this, msg); }
bool cIdleOrder::onBoardRequestMessage(cBoardRequestMessage* msg) { return orderIgnoreMessage(this, msg); }
bool cIdleOrder::onUnitRevivedMessage(cUnitRevivedMessage* msg) { return orderIgnoreMessage(this, msg); }

cIdleOrder::cIdleOrder(cOrderUnit* owner) : cOrder(owner, 2, 0) {}

bool cIdleOrder::update(f32) {
    cCharacterMovementController* controller = mpOwner->getMoveController();
    if (controller) {
        controller->stop();
    }
    if (mpOwner->isKindOf(&cCharacter::sClass)) {
        cTroopAnimationStateMachine* animation = mpOwner->getAnimationStateMachine();
        if (animation && animation->mState != 10) {
            animEnterState(animation, 10, 1.0f);
        }
    }
    return false;
}

bool cIdleOrder::onGuardPositionOrderMessage(cGuardPositionOrderMessage* msg) {
    if (msg->mFlag12) {
        return orderReplaceActionsFromMessage(this, msg, 0);
    }
    return false;
}

// a hit makes the owner react
bool cIdleOrder::onPushMessage(cPushMessage* msg) {
    if (randomFloatBelow(1.0f) < 0.15f) {
        cDamagedMessage message(0, true, !mpOwner->mRemote);
        message.send(&mpOwner->mMessages);
    } else if (msg->mStrength > 2.0f) {
        cDamagedMessage message(0, true, !mpOwner->mRemote);
        message.send(&mpOwner->mMessages);
    } else {
        return true;
    }
    return false;
}

cIdleOrder::~cIdleOrder() {}

// ---- static initialiser: the handler list of cIdleOrder and its 18 nodes ----

// the type ids of the messages (guard, value; the statics live with the senders)
extern s8 gFallingMessageTypeIdGuard;
extern s32 gFallingMessageTypeId;
extern s8 gFollowObjectOrderMessageTypeIdGuard;
extern s32 gFollowObjectOrderMessageTypeId;
extern s8 gGoToAreaOrderMessageTypeIdGuard;
extern s32 gGoToAreaOrderMessageTypeId;
extern s8 gFollowWaypointOrderMessageTypeIdGuard;
extern s32 gFollowWaypointOrderMessageTypeId;
extern s8 gEnterVehicleOrderMessageTypeIdGuard;
extern s32 gEnterVehicleOrderMessageTypeId;
extern s8 gEnterCapturePointOrderMessageTypeIdGuard;
extern s32 gEnterCapturePointOrderMessageTypeId;
extern s8 gAttackTargetOrderMessageTypeIdGuard;
extern s32 gAttackTargetOrderMessageTypeId;
extern s8 gIncomingProjectileMessageTypeIdGuard;
extern s32 gIncomingProjectileMessageTypeId;
extern s8 gUnusedOrderMessageATypeIdGuard;
extern s32 gUnusedOrderMessageATypeId;
extern s8 gEnemyNotificationMessageTypeIdGuard;
extern s32 gEnemyNotificationMessageTypeId;
extern s8 gPassengerEnteredMessageTypeIdGuard;
extern s32 gPassengerEnteredMessageTypeId;
extern s8 gPassengerLeftMessageTypeIdGuard;
extern s32 gPassengerLeftMessageTypeId;
extern s8 gControlTransferMessageTypeIdGuard;
extern s32 gControlTransferMessageTypeId;
extern s8 gBoardRequestMessageTypeIdGuard;
extern s32 gBoardRequestMessageTypeId;
extern s8 gUnitRevivedMessageTypeIdGuard;
extern s32 gUnitRevivedMessageTypeId;
extern s8 gPushMessageTypeIdGuard;
extern s32 gPushMessageTypeId;
extern s8 gGuardPositionOrderMessageTypeIdGuard;
extern s32 gGuardPositionOrderMessageTypeId;

// the type id of a message class M, specialised for each class with its statics
template <class M> int msgTypeId();
template <> inline int msgTypeId<cFallingMessage>() { return getMsgTypeId(gFallingMessageTypeIdGuard, gFallingMessageTypeId); }
template <> inline int msgTypeId<cFollowObjectOrderMessage>() { return getMsgTypeId(gFollowObjectOrderMessageTypeIdGuard, gFollowObjectOrderMessageTypeId); }
template <> inline int msgTypeId<cGoToAreaOrderMessage>() { return getMsgTypeId(gGoToAreaOrderMessageTypeIdGuard, gGoToAreaOrderMessageTypeId); }
template <> inline int msgTypeId<cFollowWaypointOrderMessage>() { return getMsgTypeId(gFollowWaypointOrderMessageTypeIdGuard, gFollowWaypointOrderMessageTypeId); }
template <> inline int msgTypeId<cEnterVehicleOrderMessage>() { return getMsgTypeId(gEnterVehicleOrderMessageTypeIdGuard, gEnterVehicleOrderMessageTypeId); }
template <> inline int msgTypeId<cEnterCapturePointOrderMessage>() { return getMsgTypeId(gEnterCapturePointOrderMessageTypeIdGuard, gEnterCapturePointOrderMessageTypeId); }
template <> inline int msgTypeId<cAttackTargetOrderMessage>() { return getMsgTypeId(gAttackTargetOrderMessageTypeIdGuard, gAttackTargetOrderMessageTypeId); }
template <> inline int msgTypeId<cIncomingProjectileMessage>() { return getMsgTypeId(gIncomingProjectileMessageTypeIdGuard, gIncomingProjectileMessageTypeId); }
template <> inline int msgTypeId<cObjectInReachMessage>() { return cObjectInReachMessage::typeId(); }
template <> inline int msgTypeId<cUnusedOrderMessageA>() { return getMsgTypeId(gUnusedOrderMessageATypeIdGuard, gUnusedOrderMessageATypeId); }
template <> inline int msgTypeId<cEnemyNotificationEvent>() { return getMsgTypeId(gEnemyNotificationMessageTypeIdGuard, gEnemyNotificationMessageTypeId); }
template <> inline int msgTypeId<cPassengerEnteredMessage>() { return getMsgTypeId(gPassengerEnteredMessageTypeIdGuard, gPassengerEnteredMessageTypeId); }
template <> inline int msgTypeId<cPassengerLeftMessage>() { return getMsgTypeId(gPassengerLeftMessageTypeIdGuard, gPassengerLeftMessageTypeId); }
template <> inline int msgTypeId<cControlTransferMessage>() { return getMsgTypeId(gControlTransferMessageTypeIdGuard, gControlTransferMessageTypeId); }
template <> inline int msgTypeId<cBoardRequestMessage>() { return getMsgTypeId(gBoardRequestMessageTypeIdGuard, gBoardRequestMessageTypeId); }
template <> inline int msgTypeId<cUnitRevivedMessage>() { return getMsgTypeId(gUnitRevivedMessageTypeIdGuard, gUnitRevivedMessageTypeId); }
template <> inline int msgTypeId<cPushMessage>() { return getMsgTypeId(gPushMessageTypeIdGuard, gPushMessageTypeId); }
template <> inline int msgTypeId<cGuardPositionOrderMessage>() { return getMsgTypeId(gGuardPositionOrderMessageTypeIdGuard, gGuardPositionOrderMessageTypeId); }

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

cMsgClassId gIdleOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cIdleOrder, cFallingMessage> sFallingMessageNode(gIdleOrderMsgClassId, &cIdleOrder::onFallingMessage);
static cMsgNode<cIdleOrder, cFollowObjectOrderMessage> sFollowObjectOrderMessageNode(gIdleOrderMsgClassId, &cIdleOrder::onFollowObjectOrderMessage);
static cMsgNode<cIdleOrder, cGoToAreaOrderMessage> sGoToAreaOrderMessageNode(gIdleOrderMsgClassId, &cIdleOrder::onGoToAreaOrderMessage);
static cMsgNode<cIdleOrder, cFollowWaypointOrderMessage> sFollowWaypointOrderMessageNode(gIdleOrderMsgClassId, &cIdleOrder::onFollowWaypointOrderMessage);
static cMsgNode<cIdleOrder, cEnterVehicleOrderMessage> sEnterVehicleOrderMessageNode(gIdleOrderMsgClassId, &cIdleOrder::onEnterVehicleOrderMessage);
static cMsgNode<cIdleOrder, cEnterCapturePointOrderMessage> sEnterCapturePointOrderMessageNode(gIdleOrderMsgClassId, &cIdleOrder::onEnterCapturePointOrderMessage);
static cMsgNode<cIdleOrder, cAttackTargetOrderMessage> sAttackTargetOrderMessageNode(gIdleOrderMsgClassId, &cIdleOrder::onAttackTargetOrderMessage);
static cMsgNode<cIdleOrder, cIncomingProjectileMessage> sIncomingProjectileMessageNode(gIdleOrderMsgClassId, &cIdleOrder::onIncomingProjectileMessage);
static cMsgNode<cIdleOrder, cObjectInReachMessage> sObjectInReachMessageNode(gIdleOrderMsgClassId, &cIdleOrder::onObjectInReachMessage);
static cMsgNode<cIdleOrder, cUnusedOrderMessageA> sUnusedOrderMessageANode(gIdleOrderMsgClassId, &cIdleOrder::onUnusedOrderMessageA);
static cMsgNode<cIdleOrder, cEnemyNotificationEvent> sEnemyNotificationEventNode(gIdleOrderMsgClassId, &cIdleOrder::onEnemyNotificationEvent);
static cMsgNode<cIdleOrder, cPassengerEnteredMessage> sPassengerEnteredMessageNode(gIdleOrderMsgClassId, &cIdleOrder::onPassengerEnteredMessage);
static cMsgNode<cIdleOrder, cPassengerLeftMessage> sPassengerLeftMessageNode(gIdleOrderMsgClassId, &cIdleOrder::onPassengerLeftMessage);
static cMsgNode<cIdleOrder, cControlTransferMessage> sControlTransferMessageNode(gIdleOrderMsgClassId, &cIdleOrder::onControlTransferMessage);
static cMsgNode<cIdleOrder, cBoardRequestMessage> sBoardRequestMessageNode(gIdleOrderMsgClassId, &cIdleOrder::onBoardRequestMessage);
static cMsgNode<cIdleOrder, cUnitRevivedMessage> sUnitRevivedMessageNode(gIdleOrderMsgClassId, &cIdleOrder::onUnitRevivedMessage);
static cMsgNode<cIdleOrder, cPushMessage> sPushMessageNode(gIdleOrderMsgClassId, &cIdleOrder::onPushMessage);
static cMsgNode<cIdleOrder, cGuardPositionOrderMessage> sGuardPositionOrderMessageNode(gIdleOrderMsgClassId, &cIdleOrder::onGuardPositionOrderMessage);
