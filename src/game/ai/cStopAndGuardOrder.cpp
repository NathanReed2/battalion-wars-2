// cStopAndGuardOrder: the order that walks a unit to a position.
#include "game/cObject.h"
#include "game/cUnitBrain.h"
#include "game/net/cStopAndGuardOrder.h"
#include "game/net/cUseCoverOrder.h"
#include "game/net/cTargetOrder.h"
#include "game/net/cActionStack.h"
#include "game/net/cMsgNode.h"
#include "game/cLevelSettings.h"
#include "game/cAnimatedModel.h"
#include "game/cUnitBase.h"
#include "game/cCharacter.h"
#include "game/cCapturePoint.h"
#include "game/kuju_ps.h"
#include "game/fastSqrt.h"
#include "game/msl_math_calls.h"                 // __fabs
#include "game/sActionData.h"
#include "game/net/net6_calls.h"                // unitGetActions
#include "game/net/relation_calls.h"            // unitOwnersAreHostile
#include "game/net/cFollowObjectOrder.h"
#include "game/net/cSwimOrder.h"
#include "game/net/cEnterCapturePointOrder.h"
#include "game/net/cPlayerController.h"
#include "game/net/cStopAndGuardOrderMessage.h"
#include "game/net/event_ids.h"
#include "game/cFollowLink.h"
#include "game/cFollowerList.h"
#include "game/cCharacterMovementController.h"
#include "game/cUnit.h"
#include "game/cBuilding.h"
#include "game/cAirVehicle.h"
#include "game/cWaterVehicle.h"
#include "game/cSurfaceVehicle.h"
#include "game/cDestroyableObject.h"
#include "game/cUnitObjectTable.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/vec_ops.h"
#include "MSL/cmath"

extern "C" {
void* unitGetAnimation(cOrderUnit* unit);
int unitGetAnimationState(void* block);

void unitStopMovement(void* block, int value);
void* unitGetMovement(cOrderUnit* unit);
int unitNoticeInvisUnit(cOrderUnit* unit, cUnit* other, f32 value);
void unitTryBanter(cOrderUnit* unit);
int unitIsCommandable(cUnit* unit);
cPlayerController* unitFindLocalPlayer(cOrderUnit* unit);
int unitHeadForPosition(void* block, const sVector4* position, f32 reach, f32 other, int c);   // heads for the position; 1 when there
void unitTurnToPosition(void* block, f32 value, const sVector4* position);
cMovementController* unitGetMoveController(void* block);
cMovementController* characterGetMoveController(void* block);
int unitIsSwimming(void* block);
int objectTableAddForTenSeconds(void* table, cReflect* object, u32 flags);

int moveIsObjectPickable(cMovementController* controller);

}

extern s8 gRunOverWarningMessageTypeIdGuard;                                 // guard of the type id of cRunOverWarningMessage
extern s32 gRunOverWarningMessageTypeId;

// the order link of a unit: leaves the list it leads or follows
static inline void leaveLink(cStopAndGuardOrder* self) {
    if (self->mpOwner->mOrderLink.getLinkKind()) {
        self->mpOwner->mOrderLink.disband();
    }
}

// the next follower, 0 at the list's end
static inline cFollowLink* nextBefore(sOrderList* end, cFollowLink* node) {
    cFollowLink* next = node->mLinks.mpNext;
    return &next->mLinks == end ? 0 : next;
}

// the next follower of the list, 0 behind the last
static inline cFollowLink* nextNode(cFollowerList* list, cFollowLink* node) {
    cFollowLink* next = node->mLinks.mpNext;
    return &next->mLinks == &list->mListB ? 0 : next;
}

cStopAndGuardOrder::cStopAndGuardOrder(cOrderUnit* owner, int kind, const sVector4* position, f32 radius) : cOrder(owner, kind, 0) {
    if (radius < 5.0f) {
        radius = 5.0f;
    }
    mbStayNearPoint = 1;
    mbLinkable = 1;
    mEntryIndex = -1;
    targetRefSetPosition(&mTarget, position, radius);
    unitStopMovement((u8*)mpOwner->mpAnim + 0x10, 0);
    mfPhaseEnd = 1.0f + orderGetTime(this);
    if (mpOwner->isKindOf(&cCharacter::sClass)) {
        reinterpret_cast<cCharacter*>(mpOwner)->mbGuardingCapturePoint = 0;
    }
}

// the order to go to an object (a capture point: to its position)
cStopAndGuardOrder::cStopAndGuardOrder(cOrderUnit* owner, int kind, cOrderUnit* target) : cOrder(owner, kind, 0) {
    mbStayNearPoint = 1;
    mbLinkable = 1;
    mEntryIndex = -1;
    if (target->isKindOf(&cBuildingImp::sClass) && target->getUnitHolder() && target->getUnitHolder()->mpCapturePoint) {
        target = target->getUnitHolder()->mpCapturePoint;
    }
    if (target->isKindOf(&cCapturePoint::sClass)) {
        cOrderUnit* point = target->getUnitHolder();
        if (point) {
            f32 radius = point->mAreaRadius;
            targetRefSetPosition(&mTarget, &point->mPosition, radius);
        }
        if (mpOwner->isKindOf(&cCharacter::sClass)) {
            reinterpret_cast<cCharacter*>(mpOwner)->mbGuardingCapturePoint = 1;
        }
    } else if (mpOwner->isKindOf(&cCharacter::sClass)) {
        reinterpret_cast<cCharacter*>(mpOwner)->mbGuardingCapturePoint = 0;
    }
    if (mTarget.mpObject == 0) {
        targetRefSetObject(&mTarget, target, mpOwner->getInfo()->mDefensiveRadius, &gOrigin);
    }
    unitStopMovement((u8*)mpOwner->mpAnim + 0x10, 0);
    mfPhaseEnd = 1.0f + orderGetTime(this);
}

cStopAndGuardOrder::~cStopAndGuardOrder() {
    resetAnimation();
}

void cStopAndGuardOrder::resetAnimation() {
    if (mpOwner->isKindOf(&cCharacter::sClass)) {
        int state = unitGetAnimationState(unitGetAnimation(mpOwner));
        if (state == 0x1C || state == 0x1D) {
            unitPlayAnimation(unitGetAnimation(mpOwner), 0x1B);
        }
    }
}

void cStopAndGuardOrder::startAnimation() {
    if (mpOwner->isKindOf(&cCharacter::sClass)) {
        int state = unitGetAnimationState(unitGetAnimation(mpOwner));
        if (state != 0x1C && state != 0x1D) {
            unitPlayAnimation(unitGetAnimation(mpOwner), 0x1C);
        }
    }
}

static inline cOrderUnit* ownUnitOf(const cPlayerController* player) {
    return player->mpOwnUnit;
}
static inline int kindOf(const cStopAndGuardOrder* order) {
    return order->mKind;
}
static inline cTimedUnitList* timedUnitsOf(cUnit* unit) {
    return &unit->mAttackers;
}
static inline cUnit* unitAt(const cTimedUnitList* table, u16 i) {
    return table->mEntries[i].mpUnit;
}
static inline cReflect* objectOf(const sTargetRef& target) {
    return target.mpObject;
}

// the update; walks to the target, keeps the animation and the cover or capture point bookkeeping, and hands over to
// the next order when the target is gone
bool cStopAndGuardOrder::update(f32) {
    cReflect* target = mTarget.mpObject;
    bool chasing = true;
    if (target) {
        if (!objectIsLive(reinterpret_cast<cObject*>(target))) {
            resetAnimation();
            leaveLink(this);
            cFollowObjectOrder* next = 0;
            cPlayerController* player = unitFindLocalPlayer(mpOwner);
            if (player) {
                cOrderUnit* goal = player->mpOwnUnit;
                if (goal) {
                    next = new cFollowObjectOrder(mpOwner, kindOf(this), goal, mpOwner->getFollowDistance());
                }
            }
            actionStackStopCurrent(mpActions);
            if (next) {
                actionStackPushAction(mpActions, next);
            }
            return false;
        }
        if (target->isKindOf(&cCharacter::sClass) || target->isKindOf(&cSurfaceVehicle::sClass)) {
            chasing = false;
        }
    }
    f32 bodyReach = mpOwner->getModel()->mBoundingRadius;
    f32 chaseReach = bodyReach + mTarget.mReachRadius;
    f32 reach = bodyReach;
    int arrived = 1;
    bool waiting = false;
    cOrderUnit* point = 0;
    sVector4 goal = *targetRefGetPosition(&mTarget);
    if (target && mpOwner->isKindOf(&cWaterVehicle::sClass) && target->isKindOf(&cBuildingImp::sClass)) {
        psCopyVec4Ref(&goal, psAdd3(goal, reinterpret_cast<const sVector4&>(static_cast<cBuildingImp*>(target)->mNavalGuardOffset)));
    }
    f32 distanceSq = lengthSqXZ(psSub3Pairs(mpOwner->mPosition, goal));
    if (target && target->isKindOf(&cUnit::sClass)) {
        cTimedUnitList* nearby = timedUnitsOf(reinterpret_cast<cUnit*>(target));
        if (nearby->mCount != 0) {
            for (u16 i = 0; i < 8; i++) {
                cUnit* other = unitAt(nearby, i);
                if (other && objectIsLive(reinterpret_cast<cObject*>(other)) && other->State && unitOwnersAreHostile(reinterpret_cast<cNetObject*>(other), reinterpret_cast<cNetObject*>(mpOwner))
                    && unitNoticeInvisUnit(mpOwner, other, 0.0f)) {
                    objectTableAddForTenSeconds((u8*)mpOwner->mpAnim + 0x48, reinterpret_cast<cReflect*>(other), 4);
                }
            }
        }
    }
    if (chasing == true) {
        if (target) {
            int oldSlot = mEntryIndex;
            if (target->isKindOf(&cCapturePoint::sClass) && !mpOwner->isKindOf(&cAirVehicle::sClass) && !mpOwner->isKindOf(&cWaterVehicle::sClass)) {
                point = static_cast<cOrderUnit*>(target);
                if (point->getCapturePointBase()->mCapturePointType && reinterpret_cast<cCapturePoint*>(point)->mActive) {
                    cPlayerController* player = unitFindLocalPlayer(mpOwner);
                    if (player && player->mpOwnUnit && unitIsCommandable(reinterpret_cast<cUnit*>(mpOwner))) {
                        cOrder* next = new cFollowObjectOrder(mpOwner, 0, ownUnitOf(player), mpOwner->getFollowDistance());
                        resetAnimation();
                        leaveLink(this);
                        orderReplaceActions(this, next);
                        return false;
                    }
                }
                if (mEntryIndex == -1 || !capturePointIsEntryHeldBy(reinterpret_cast<cCapturePoint*>(point), mEntryIndex, reinterpret_cast<cUnit*>(mpOwner))) {
                    mEntryIndex = capturePointFindEntry(reinterpret_cast<cCapturePoint*>(point), reinterpret_cast<cUnit*>(mpOwner));
                }
            }
            if (mEntryIndex != oldSlot) {
                unitStopMovement(unitGetMovement(mpOwner), 0);
            }
            if (mEntryIndex != -1) {
                capturePointGetEntryPosition(reinterpret_cast<cCapturePoint*>(point), mEntryIndex, &goal);
                f32 margin = 1.0f;
                reach = bodyReach + margin;
            } else {
                reach = bodyReach + static_cast<cOrderUnit*>(mTarget.mpObject)->getModel()->mBoundingRadius;
                reach += 5.0f + bodyReach;
                if (target->isKindOf(&cBuilding::sClass)) {
                    reach += static_cast<cBuilding*>(target)->getBase()->mMinGuardRadius;
                }
            }
        }
        if (distanceSq > chaseReach * chaseReach || (distanceSq > reach * reach && mbStayNearPoint == 1)) {
            arrived = unitHeadForPosition(unitGetMovement(mpOwner), &goal, reach, -1.0f, 0);
            if (unitGetMoveController(unitGetMovement(mpOwner))->hasReachedGoal()) {
                arrived = 1;
            }
        } else if (distanceSq < reach * reach) {
            unitStopMovement(unitGetMovement(mpOwner), 0);
            if (unitIsSwimming(unitGetMovement(mpOwner))) {
                resetAnimation();
                leaveLink(this);
                cSwimOrder* next = new cSwimOrder(mpOwner, 0, 5.0f, false);
                orderReplaceActions(this, next);
                return false;
            }
        }
        if (point && mEntryIndex != -1) {
            if (arrived == 1) {
                capturePointClaimEntry(reinterpret_cast<cCapturePoint*>(point), mEntryIndex, reinterpret_cast<cUnit*>(mpOwner));
            } else {
                capturePointReleaseEntry(reinterpret_cast<cCapturePoint*>(point), mEntryIndex, reinterpret_cast<cUnit*>(mpOwner));
            }
        }
        if (arrived == 1) {
            if (!mpOwner->isKindOf(&cAirVehicle::sClass) && mTarget.mpObject) {
                const sVector4* targetPosition = targetRefGetPosition(&mTarget);
                sVector4 away = psAdd3(mpOwner->mPosition, psSub3(mpOwner->mPosition, *targetPosition));
                unitTurnToPosition(unitGetMovement(mpOwner), 0.0f, &away);
            }
            if (mpOwner->isKindOf(&cCharacter::sClass)) {
                if (mTarget.mpObject) {
                    waiting = true;
                } else {
                    animEnterState(mpOwner->getAnimationStateMachine(), 0xB, 1.0f);
                }
            }
        }
    } else {
        if (mpOwner->getMoveController()) {
            mpOwner->getMoveController()->mpPassThrough = reinterpret_cast<cMovingUnit*>(objectOf(mTarget));
        }
        reach = mpOwner->getFollowDistance();
        if (mpOwner->isKindOf(&cSurfaceVehicle::sClass)) {
            reach += mpOwner->getModel()->mBoundingRadius;
        }
        arrived = unitHeadForPosition(unitGetMovement(mpOwner), targetRefGetPosition(&mTarget), reach, -1.0f, 0);
        if (arrived == 1) {
            if (mpOwner->isKindOf(&cCharacter::sClass)) {
                unitTurnToPosition(unitGetMovement(mpOwner), 0.0f, targetRefGetPosition(&mTarget));
                if (mTarget.mpObject) {
                    waiting = true;
                }
            } else if (mpOwner->isKindOf(&cSurfaceVehicle::sClass)) {
                unitStopMovement(unitGetMovement(mpOwner), 0);
            }
        }
    }
    if (chasing == true) {
        moveOrderDisbandLinkNearTarget(this, distanceSq);
    }
    sActionData* data = getActionData();
    eBrainResult result = BRAIN_NOTHING;
    if (arrived == 1 && moveOrderTakeCapturePoint(this) == true) {
        return false;
    }
    if (!result && (arrived == 1 || distanceSq < chaseReach * chaseReach)) {
        result = (eBrainResult)brainEngageThreat(mpOwner->mpAnim, data, &mTarget);
    }
    if (!result) {
        result = (eBrainResult)brainCheckPickupsAndMarkers(mpOwner->mpAnim, data);
    }
    bool nearAir = mpOwner->isKindOf(&cAirVehicle::sClass) && distanceSq < 10000.0f;
    if (!result && (arrived == 1 || distanceSq < chaseReach * chaseReach || nearAir)) {
        result = (eBrainResult)brainReactToThreat(mpOwner->mpAnim);
    }
    if (result) {
        resetAnimation();
        waiting = false;
    }
    if ((data->mFlags & 0x200) && chasing == true && !result && arrived == 1 && (!mbLinkable || !target) && mpOwner->isKindOf(&cCharacter::sClass)
        && moveOrderStartTakeCover(this)) {
        return false;
    }
    unitTryBanter(mpOwner);
    if (waiting == true) {
        startAnimation();
    }
    return false;
}

sActionData* cStopAndGuardOrder::getActionData() const {
    cAnimatedModel* model = mpOwner->getModel();
    f32 reach = model->mBoundingRadius + mTarget.mReachRadius;
    sVector4 toTarget = psSub3Pairs(mpOwner->mPosition, *targetRefGetPosition(&mTarget));
    f32 distanceSq = lengthSqXZ(toTarget);
    if (distanceSq > reach * reach) {
        return gLevelSettings->getActionData(2, 1);
    }
    return gLevelSettings->getActionData(2, 0);
}

extern "C" void moveOrderDisbandLinkNearTarget(cStopAndGuardOrder* self, f32 distanceSq) {
    if (self->mbLinkable && self->mTarget.mpObject && distanceSq < self->mTarget.mReachRadius * self->mTarget.mReachRadius) {
        if (!self->mpOwner->mOrderLink.getLinkKind()) {
            self->mbLinkable = 0;
            return;
        }
        cFollowerList* followers = self->mpOwner->mOrderLink.mpFollowers;
        sOrderList* end;
        cOrderUnit* unit;
        cOrderUnit* member;
        cOrder* action;
        if (followers) {
            cFollowLink* node = followers->getFirstB();
            bool stopped = true;
            for (; node && stopped == true; node = nextNode(followers, node)) {
                unit = reinterpret_cast<cOrderUnit*>(node->mpUnit);
                if (unit->isKindOf(&cCharacter::sClass)) {
                    if (!characterGetMoveController(unitGetMovement(unit))->hasArrivedAtTarget()) {
                        stopped = false;
                    }
                }
            }
            if (stopped == true) {
                self->mbLinkable = 0;
                if (node) {
                    end = &followers->mListB;
                    for (; node; node = nextBefore(end, node)) {
                        member = reinterpret_cast<cOrderUnit*>(node->mpUnit);
                        if (member->isKindOf(&cCharacter::sClass)) {
                            action = *reinterpret_cast<cOrder**>(unitGetActions(reinterpret_cast<cNetObject*>(member)));
                            if (action->getOrderType() == 2) {   // kind 2: a stop-and-guard order
                                static_cast<cStopAndGuardOrder*>(action)->mbLinkable = 0;
                            }
                        }
                    }
                }
                self->mpOwner->mOrderLink.disband();
            }
        }
    }
}

inline cStopAndGuardOrderMessage::cStopAndGuardOrderMessage() : mPos(gOrigin), mScale(0.0f) {}

// tells the receiver to go to the target (the event cStopAndGuardOrderMessage)
int cStopAndGuardOrder::sendOrderTo(cWorldObject* receiver) const {
    cStopAndGuardOrderMessage order;
    if (mTarget.mpObject && mTarget.mpObject->isKindOf(&cUnit::sClass)) {
        order.mpTarget = static_cast<cOrderUnit*>(mTarget.mpObject);
    }
    psCopyVec4(&order.mPos, targetRefGetPosition(const_cast<sTargetRef*>(&mTarget)));
    f32 scale = mTarget.mReachRadius;
    order.mScale = scale;
    order.mpOwner = 0;
    order.mFlag11 = (mKind == 4);
    msgQueueDispatch(&static_cast<cMsgQueue&>(*receiver), &order, getEventTypeId(gStopAndGuardOrderMessageTypeIdGuard, gStopAndGuardOrderMessageTypeId));
    return 1;
}

// what the unit is doing: 9 while an attack order (kind 4) sits right above this one, else by the target
int cStopAndGuardOrder::getMarkerState() const {
    for (cOrder* action = mpActions->mpCurrent; action; action = action->mpBelow) {
        if (action->getOrderType() == 4 && action->mpBelow && action->mpBelow == this && static_cast<cTargetOrder*>(action)->mbGuardResponse == 1) {
            return 9;
        }
    }
    cReflect* target = mTarget.mpObject;
    if (target && target->isKindOf(&cCapturePoint::sClass) && static_cast<cCapturePoint*>(target)->mHolderArmy != mpOwner->getArmy()) {
        return mpOwner->isKindOf(&cCharacter::sClass) ? 0x10 : 9;
    }
    return 0x11;
}

extern "C" bool moveOrderTakeCapturePoint(cStopAndGuardOrder* self) {
    if (!self->mpOwner->isKindOf(&cCharacter::sClass)) {
        return false;
    }
    if (self->mTarget.mpObject && self->mTarget.mpObject->isKindOf(&cCapturePoint::sClass)) {
        cOrderUnit* point = static_cast<cOrderUnit*>(self->mTarget.mpObject);
        if (capturePointCanBeCaptured(reinterpret_cast<cCapturePoint*>(point))) {
            int army = self->mpOwner->mArmy;
            int holder = capturePointGetHolderArmy(reinterpret_cast<cCapturePoint*>(point));
            if (holder != army || capturePointGetFlagHeightPercent(reinterpret_cast<cCapturePoint*>(point)) < 100) {
                self->resetAnimation();
                leaveLink(self);
                cEnterCapturePointOrder* next = new cEnterCapturePointOrder(self->mpOwner, self->mKind, point, 0.0f);
                actionStackStopCurrent(self->mpActions);
                actionStackPushAction(self->mpActions, next);
                return true;
            }
        }
    }
    return false;
}

// the target's cover radius
static inline f32 targetRadiusOf(const cStopAndGuardOrder* order) { return order->mTarget.mReachRadius; }

// looks for a cover slot near the target; true when an order to take cover was started
extern "C" bool moveOrderStartTakeCover(cStopAndGuardOrder* self) {
    bool due = self->mfPhaseEnd <= orderGetTime(self);
    if (!due) {
        return false;
    }
    self->mfPhaseEnd = 5.0f + orderGetTime(self);
    int flat = moveIsObjectPickable(self->mpOwner->getMoveController());
    f32 radius = targetRadiusOf(self);
    s16 count = 0;
    cDestroyableObject* covers[20];
    sUnitObjectSearch entries(unitGetObjectTable(self->mpOwner), 0, 8, 1, -1.0f);
    objectTableSearchFirst(&entries);
    cDestroyableObject** next = covers;
    for (; count < 20 && entries.mIndex != -1; objectTableSearchNext(&entries)) {
        sUnitObjectEntry* entry = entries.current();
        cDestroyableObject* cover = entry ? static_cast<cDestroyableObject*>(entry->mpObject) : 0;
        if (objectIsLive(reinterpret_cast<cObject*>(cover))) {
            if (!flat || std::fabs(cover->mPosition.y - self->mpOwner->mPosition.y) <= 5.0f) {
                if (count < 20 && cover->isKindOf(&cDestroyableObject::sClass) && cover->mNumCoverSlots
                    && !cover->isCoverUsedBy(reinterpret_cast<cNetObject*>(self->mpOwner))) {
                    sVector4 toCover = psSub3Pairs(*targetRefGetPosition(&self->mTarget), cover->mPosition);
                    if (!(lengthSqXZ(toCover) > radius * radius)) {
                        *next++ = cover;
                        count++;
                    }
                }
            }
        }
    }
    u8 slot = 0;
    f32 weight = 0.0f;
    f32 best = 3.402823466e+38f;
    cDestroyableObject* bestCover = 0;
    s8 bestSlot = 0;
    for (s16 i = 0; i < count; i++) {
        if (covers[i]->findCoverBehind(targetRefGetPosition(&self->mTarget), &slot, &weight)) {
            cDestroyableObject* cover = covers[i];
            sVector4 toCover = psSub3Pairs(*targetRefGetPosition(&self->mTarget), cover->mPosition);
            f32 score = squareRoot(lengthSqXZ(toCover)) / (1.0f + weight);
            if (score < best) {
                best = score;
                bestCover = covers[i];
                bestSlot = slot;
            }
        }
    }
    if (bestCover) {
        leaveLink(self);
        self->resetAnimation();
        int kind = orderSubOrderKind(self->mKind);
        bestCover->reserveCoverSlot(bestSlot, self->mpOwner);
        cUseCoverOrder* order = new cUseCoverOrder(self->mpOwner, kind, bestCover, bestSlot, 0);
        actionStackPushAction(self->mpActions, order);
        self->mpOwner->queueVoice(0x14);
        return true;
    }
    return false;
}

bool cStopAndGuardOrder::onRunOverWarningMessage(cRunOverWarningMessage*) {
    if (mpOwner->isKindOf(&cCharacter::sClass)) {
        resetAnimation();
        orderPushActionForOwner(this);
    }
    return true;
}

// the node takes its type id from the message class inside its constructor
template <class M> s32 msgTypeId();

template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

template <> inline s32 msgTypeId<cRunOverWarningMessage>() { return getMsgTypeId(gRunOverWarningMessageTypeIdGuard, gRunOverWarningMessageTypeId); }

// the static initialiser
cMsgClassId gStopAndGuardOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cStopAndGuardOrder, cRunOverWarningMessage> sRunOverWarningMessageNode(gStopAndGuardOrderMsgClassId, &cStopAndGuardOrder::onRunOverWarningMessage);

