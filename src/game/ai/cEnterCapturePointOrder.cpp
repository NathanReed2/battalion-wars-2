// cEnterCapturePointOrder: a character's behaviour at a capture point it was ordered to enter, and its message handler list.
#include "game/net/cEnterCapturePointOrder.h"
#include "game/net/cEnterCapturePointOrderMessage.h"
#include "game/net/event_ids.h"
#include "game/net/cNetObject.h"
#include "game/cWorldObject.h"
#include "game/cAnimatedModel.h"
#include "game/cLevelSettings.h"
#include "game/cCapturePoint.h"
#include "game/kuju_ps.h"
#include "game/vec_inlines.h"
#include "game/cCharacter.h"
#include "game/cAirVehicle.h"
#include "game/cUnitBrain.h"
#include "game/cCharacterMovementController.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/sControlOrder.h"
#include "game/net/cActionStack.h"
#include "game/net/cGame.h"
#include "game/net/cNetGame.h"
#include "game/net/cNetObjectTable.h"
#include "game/net/cPlayerController.h"
#include "game/net/cAttackOrder.h"
#include "game/net/cFollowObjectOrder.h"
#include "game/net/cStopAndGuardOrder.h"
#include "game/vec_ops.h"
#include "game/cUnit.h"
#include "game/cPlayerSettings.h"

extern f32 gGameTime;                        // game time (seconds)

class cUnit;
extern "C" {
cOrderUnit* carrierFindNearestPassenger(cOrderUnit* object, const sVector4* position);
void* unitGetMovement(cOrderUnit* unit);                     // (the movement command)
void unitStopMovement(void* block, int value);
int unitHeadForPosition(void* block, const sVector4* position, f32 reach, f32 speed, cReflect* object);
cMovementController* unitGetMoveController(void* block);       // the block's movement controller
sControlOrder* moveGetCurrentOrder(cMovementController* controller);   // cMovementController: the controller's current order
int unitGetPointPosition(cMovingUnit* unit, int index, sVector4* point);
int unitSteerAlongDirection(void* block, const sVector4* direction, int, f32 value);
int unitTurnToPosition(void* block, const sVector4* position, f32 angle);
}

// The order constructor without the time.
inline cEnterCapturePointOrderMessage::cEnterCapturePointOrderMessage() {}

// the type id of a message class M, specialised for each class with its statics
template <class M> int msgTypeId();

template <> inline int msgTypeId<cEnterCapturePointOrderMessage>() { return getEventTypeId(gEnterCapturePointOrderMessageTypeIdGuard, gEnterCapturePointOrderMessageTypeId); }
template <> inline int msgTypeId<const cEnterCapturePointOrderMessage>() { return getEventTypeId(gEnterCapturePointOrderMessageTypeIdGuard, gEnterCapturePointOrderMessageTypeId); }

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

cEnterCapturePointOrder::cEnterCapturePointOrder(cOrderUnit* owner, int kind, cOrderUnit* target, f32 radius)
    : cOrder(owner, kind, 0), mpTarget(target), mSeatIndex(-1), mEntryIndex(-1), mClosestDistanceSq(3.402823466e+38f), mClosestTime(0.0f), mLastRequestTime(0.0f) {
    targetRefSetObject(&mTarget, target, radius, &gOrigin);
    mFlags = 0;
}

// 0 walks to the unit's point of the capture point (a held one makes the unit regroup; a new point stops it); 1
// the point steers onto it, stops when close (3) or after a second without getting nearer; 2 hands the nearest passenger of a
// carrier to a cAttackOrder order; 3 boards the point's seat (4 when there is none); 4 waits at an entry of the capture point
// (taking it back when held or lost) and follows the regroup / player orders
bool cEnterCapturePointOrder::update(f32) {
    f32 distanceSq;
    cOrderUnit* passenger = 0;
    if (!unitArmiesAreEqualOrArmy5(mpTarget, mpOwner, 1) && (passenger = carrierFindNearestPassenger(mpTarget, &mpOwner->mPosition))) {
        mFlags = 2;
    }
    switch (mFlags) {
    case 0: {
        if (mpOwner->isKindOf(&cCharacter::sClass) && reinterpret_cast<cCharacter*>(mpOwner)->mbGuardingCapturePoint == 1
            && capturePointGetHolderArmy(reinterpret_cast<cCapturePoint*>(mpTarget)) == mpOwner->getArmy()
            && capturePointGetFlagHeightPercent(reinterpret_cast<cCapturePoint*>(mpTarget)) == 100) {
            cStopAndGuardOrder* regroup = new cStopAndGuardOrder(mpOwner, mKind, mpTarget);
            actionStackStopCurrent(mpActions);
            actionStackPushAction(mpActions, regroup);
            return false;
        }
        if (capturePointCanBeCaptured(reinterpret_cast<cCapturePoint*>(mpTarget))) {
            u32 previous = mSeatIndex;
            mSeatIndex = mpTarget->chooseSeatForUnit(mpOwner, 0);
            if (previous != mSeatIndex) {
                unitStopMovement(unitGetMovement(mpOwner), 0);
            }
            if (mSeatIndex < 0) {
                mFlags = 4;
                return false;
            }
        } else {
            mSeatIndex = -1;
        }
        sVector4 point;
        if (mSeatIndex >= 0 && unitGetPointPosition(reinterpret_cast<cMovingUnit*>(mpTarget), mSeatIndex, &point)) {
            sVector4 destination = psAdd3(mpTarget->mPosition, psScale4(psSub3(point, mpTarget->mPosition), 2.0f));
            if (unitHeadForPosition(unitGetMovement(mpOwner), &destination, 4.0f, -1.0f, 0) == 1) {
                mFlags = 1;
            }
        } else {
            return true;
        }
        sControlOrder* order = moveGetCurrentOrder(unitGetMoveController(unitGetMovement(mpOwner)));
        if (order) {
            bool blocked = false;
            if (order->mKind == 2 && order->mPath.mType == 3) {
                blocked = true;
            }
            if (blocked) {
                mpOwner->queueVoice(0xE);
                return true;
            }
        }
        break;
    }
    case 1: {
        if (!mpTarget->isSeatFree(mSeatIndex)) {
            mSeatIndex = -1;
        }
        if (mSeatIndex < 0) {
            mSeatIndex = mpTarget->chooseSeatForUnit(mpOwner, 0);
        }
        if (mSeatIndex >= 0) {
            sVector4 point;
            if (!unitGetPointPosition(reinterpret_cast<cMovingUnit*>(mpTarget), mSeatIndex, &point)) {
                break;
            }
            sVector4 toPoint = psSub3Pairs(point, mpOwner->mPosition);
            f32 distanceSq = toPoint.x * toPoint.x + toPoint.z * toPoint.z;
            if (distanceSq > 1.0f) {
                f32 targetSq = lengthSqXZ(psSub3Pairs(mpTarget->mPosition, mpOwner->mPosition));
                if (targetSq <= 16.0f) {
                    if (targetSq < mClosestDistanceSq) {
                        mClosestDistanceSq = targetSq;
                        mClosestTime = gGameTime;
                    } else if (mClosestTime > 0.0f && gGameTime > 1.0f + mClosestTime) {
                        unitStopMovement(unitGetMovement(mpOwner), 0);
                        mFlags = 3;
                    }
                }
                if (distanceSq > 4.0f) {
                    f32 speed = mpOwner->getAnimationStateMachine()->mRunSpeed[0];
                    setLengthIpa(toPoint, speed);
                } else {
                    f32 speed = mpOwner->getAnimationStateMachine()->mWalkSpeed[0];
                    setLengthIpa(toPoint, speed);
                }
                f32 angle = unitSignedAngleTo(reinterpret_cast<cUnit*>(mpOwner), &toPoint);
                angle = mpOwner->getMoveController()->stepTurnRate(angle);
                unitSteerAlongDirection(unitGetMovement(mpOwner), &toPoint, 0, angle);
            } else {
                unitStopMovement(unitGetMovement(mpOwner), 0);
                mFlags = 3;
            }
        } else {
            mSeatIndex = -1;
            mFlags = 0;
        }
        break;
    }
    case 2:
        if (passenger) {
            cAttackOrder* order = new cAttackOrder(mpOwner, 0, passenger, 0);
            actionStackPushAction(mpActions, order);
        } else {
            mFlags = 0;
        }
        break;
    case 3: {
        if (!mpTarget->isSeatFree(mSeatIndex)) {
            mSeatIndex = -1;
        }
        bool board = true;
        if (gGame.mIsNetworkGame) {
            if (mpTarget->mRemote) {
                board = false;
                if (gGameTime - mLastRequestTime > 3.0f) {
                    mLastRequestTime = gGameTime;
                    gGame.mpSession->mpMessages->sendLocalControlRequest(reinterpret_cast<cNetObject*>(mpTarget));
                }
            } else {
                mLastRequestTime = 0.0f;
            }
        }
        if (board && !mpOwner->boardCarrier(mpTarget, mSeatIndex)) {
            mSeatIndex = -1;
            mFlags = 0;
        }
        break;
    }
    case 4: {
        if (capturePointGetHolderArmy(reinterpret_cast<cCapturePoint*>(mpTarget)) == mpOwner->getArmy()
            && capturePointGetFlagHeightPercent(reinterpret_cast<cCapturePoint*>(mpTarget)) == 100) {
            if (mpOwner->isKindOf(&cCharacter::sClass) && reinterpret_cast<cCharacter*>(mpOwner)->mbGuardingCapturePoint == 1) {
                cStopAndGuardOrder* regroup = new cStopAndGuardOrder(mpOwner, mKind, mpTarget);
                actionStackStopCurrent(mpActions);
                actionStackPushAction(mpActions, regroup);
            } else {
                actionStackStopCurrent(mpActions);
                cPlayerController* player = unitFindLocalPlayer(mpOwner);
                if (player) {
                    cOrderUnit* own = player->getOwnUnit();
                    if (own) {
                        cFollowObjectOrder* follow = new cFollowObjectOrder(mpOwner, getKind(), own, mpOwner->getFollowDistance());
                        if (follow) {
                            actionStackPushAction(mpActions, follow);
                        }
                    }
                }
            }
            return false;
        }
        if (reinterpret_cast<cCapturePoint*>(mpTarget)->hasFreeSeat() == 1) {
            mSeatIndex = mpTarget->chooseSeatForUnit(mpOwner, 0);
            mFlags = 0;
            return false;
        }
        f32 size = mpOwner->getModel()->mBoundingRadius;
        f32 reach = size + mTarget.mReachRadius;
        distanceSq = lengthSqXZ(psSub3Pairs(mpOwner->mPosition, *targetRefGetPosition(&mTarget)));
        f32 headReach = size;
        sVector4 destination = *targetRefGetPosition(&mTarget);
        int entry = mEntryIndex;
        if (entry == -1 || !capturePointIsEntryHeldBy(reinterpret_cast<cCapturePoint*>(mpTarget), entry, reinterpret_cast<cUnit*>(mpOwner))) {
            mEntryIndex = capturePointFindEntry(reinterpret_cast<cCapturePoint*>(mpTarget), reinterpret_cast<cUnit*>(mpOwner));
        }
        if (mEntryIndex != entry) {
            unitStopMovement(unitGetMovement(mpOwner), 0);
        }
        if (mEntryIndex != -1) {
            capturePointGetEntryPosition(reinterpret_cast<cCapturePoint*>(mpTarget), mEntryIndex, &destination);
            headReach += 1.0f;
        } else if (mTarget.mpObject) {
            headReach = size + reinterpret_cast<cOrderUnit*>(mTarget.mpObject)->getModel()->mBoundingRadius;
            headReach += 5.0f + size;
        }
        int arrived = 1;
        if (mEntryIndex != -1 || distanceSq > reach * reach) {
            arrived = unitHeadForPosition(unitGetMovement(mpOwner), &destination, headReach, -1.0f, 0);
        } else {
            unitStopMovement(unitGetMovement(mpOwner), 0);
        }
        if (arrived == 1 && !mpOwner->isKindOf(&cAirVehicle::sClass)) {
            sVector4 facing = psAdd3(mpOwner->mPosition, psSub3Pairs(mpOwner->mPosition, mpTarget->mPosition));
            unitTurnToPosition(unitGetMovement(mpOwner), &facing, 0.0f);
        }
        if (mEntryIndex != -1) {
            if (arrived == 1) {
                capturePointClaimEntry(reinterpret_cast<cCapturePoint*>(mpTarget), mEntryIndex, reinterpret_cast<cUnit*>(mpOwner));
            } else {
                capturePointReleaseEntry(reinterpret_cast<cCapturePoint*>(mpTarget), mEntryIndex, reinterpret_cast<cUnit*>(mpOwner));
            }
        }
        sActionData* action = getActionData();
        if (!brainEngageThreat(mpOwner->mpAnim, action, &mTarget)) {
            brainCheckPickupsAndMarkers(mpOwner->mpAnim, action);
        }
        break;
    }
    }
    return false;
}

sActionData* cEnterCapturePointOrder::getActionData() const {
    f32 extra = mpOwner->getModel()->mBoundingRadius;
    f32 reach = extra + mTarget.mReachRadius;
    sVector4 delta = psSub3Pairs(mpOwner->mPosition, *targetRefGetPosition(&mTarget));
    if (delta.x * delta.x + delta.z * delta.z > reach * reach) {
        return gLevelSettings->getActionData(0x2B, 1);
    }
    return gLevelSettings->getActionData(0x2B, 0);
}

// the owner set again after the default event
int cEnterCapturePointOrder::sendOrderTo(cWorldObject* receiver) const {
    cOrderUnit* target = static_cast<cOrderUnit*>(mTarget.mpObject);
    cEnterCapturePointOrderMessage order;
    order.mpOwner = 0;
    order.mFlag11 = (mKind == 4);
    order.mpTarget = target;
    msgQueueDispatch(&static_cast<cMsgQueue&>(*receiver), &order, getEventTypeId(gEnterCapturePointOrderMessageTypeIdGuard, gEnterCapturePointOrderMessageTypeId));
    return 1;
}

bool cEnterCapturePointOrder::onEnterCapturePointOrderMessage(const cEnterCapturePointOrderMessage* msg) {
    if (msg->mpTarget == mTarget.mpObject) {
        return false;
    }
    onMessage(const_cast<cEnterCapturePointOrderMessage*>(msg));   // the base handler takes it non-const
    return false;
}

// the capture point's state for the unit
int cEnterCapturePointOrder::getMarkerState() const {
    int army = mpOwner->mArmy;
    int holder = capturePointGetHolderArmy(reinterpret_cast<cCapturePoint*>(mpTarget));
    if (holder == army && capturePointGetFlagHeightPercent(reinterpret_cast<cCapturePoint*>(mpTarget)) == 100) {
        return reinterpret_cast<cCharacter*>(mpOwner)->mbGuardingCapturePoint ? 0x11 : 2;
    }
    if (reinterpret_cast<cCharacter*>(mpOwner)->mbGuardingCapturePoint && reinterpret_cast<cCapturePoint*>(mpTarget)->mHolderArmy == mpOwner->mArmy) {
        return 0x11;
    }
    return 0x10;
}

int cEnterCapturePointOrder::getOrderType() const {
    return 0x11;
}

void* cEnterCapturePointOrder::getClassId() {
    return &gEnterCapturePointOrderMsgClassId;
}

cEnterCapturePointOrder::~cEnterCapturePointOrder() {}

// the static initialiser registers the handler
cMsgClassId gEnterCapturePointOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cEnterCapturePointOrder, const cEnterCapturePointOrderMessage> sEnterCapturePointOrderMessageNode(gEnterCapturePointOrderMsgClassId, &cEnterCapturePointOrder::onEnterCapturePointOrderMessage);
