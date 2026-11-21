// Entity behaviours: walking to a waypoint (cFollowWaypointOrder) and moving away from a unit that ran over this one (cAvoidRunOverOrder).
#include "game/cUnitBrain.h"
#include "game/net/cAvoidRunOverOrder.h"
#include "game/net/cFollowWaypointOrder.h"
#include "game/net/cFollowWaypointOrderMessage.h"
#include "game/net/cStopAndGuardOrderMessage.h"
#include "game/net/event_ids.h"
#include "game/net/cNetObject.h"
#include "game/cCharacterMovementController.h"
#include "game/net/cMsgNode.h"
#include "game/cRunOverWarningMessage.h"
#include "game/cWaypoint.h"
#include "game/cWorldObject.h"
#include "game/cAnimatedModel.h"
#include "game/cAirVehicle.h"
#include "game/cLevelSettings.h"
#include "game/kuju_ps.h"

extern "C" {
void* unitGetMovement(cOrderUnit* entity);
void unitHeadForPosition(void* block, const sVector4* position, int a, f32 b, f32 c);
}

// The order constructors.
inline cStopAndGuardOrderMessage::cStopAndGuardOrderMessage() : mPos(gOrigin), mScale(0.0f) {}

inline cFollowWaypointOrderMessage::cFollowWaypointOrderMessage() : mpWaypoint(0), mPos(gOrigin), mScale(1.0f), mbLinkable(0) {}

cFollowWaypointOrder::cFollowWaypointOrder(cOrderUnit* owner, int kind, cWaypoint* target, const sVector4* offset, f32 radius)
    : cOrder(owner, kind, 0), mpTarget(target), mRadius(radius), mArrived(0), mWaiting(0), mLeaveTime(0.0f), mbLinkable(1), mbFinished(0) {
    targetRefInit(&mOwnerGoal);
    targetRefSetObject(&mTarget, target, radius, offset);
    cOrderUnit* unit = mpOwner;
    targetRefSetPosition(&mOwnerGoal, &unit->mPosition, unit->getInfo()->mDefensiveRadius);
    psCopyVec4(&mGoalPosition, &mpTarget->mPosition);
}

bool cFollowWaypointOrder::update(f32 dt) {
    if (mpTarget) {
        f32 radius = mpOwner->getModel()->mBoundingRadius;
        f32 height = -1.0f;
        if (!(mpTarget->mFlags & 1)) {
            height = mpOwner->getPatrolSpeed();
        }
        unitHeadForPosition(unitGetMovement(mpOwner), &mpTarget->mPosition, 0, radius, height);
    }
    cOrderUnit* unit;
    sActionData* action = getActionData();
    int found = 0;
    if (mKind != 4) {
        unit = mpOwner;
        targetRefSetPosition(&mOwnerGoal, &unit->mPosition, unit->getInfo()->mDefensiveRadius);
        found = brainEngageThreat(mpOwner->mpAnim, action, &mOwnerGoal);
    }
    if (!found) {
        found = brainCheckPickupsAndMarkers(mpOwner->mpAnim, action);
    }
    if (!found) {
        found = brainReactToThreat(mpOwner->mpAnim);
    }
    if (!found) {
        updateArrival(dt);
    }
    return false;
}

sActionData* cFollowWaypointOrder::getActionData() const {
    cWaypoint* target = mpTarget;
    if (target) {
        sVector4 delta = psSub3Pairs(mpOwner->mPosition, target->mPosition);
        if (delta.x * delta.x + delta.z * delta.z > 16384.0f) {
            return gLevelSettings->getActionData(0x2B, 1);
        }
    }
    return gLevelSettings->getActionData(0x2B, 0);
}

void cFollowWaypointOrder::updateArrival(f32) {
    cCharacterMovementController* steer = mpOwner->getMoveController();
    if (steer->hasReachedGoal()) {
        mWaiting = 1;
        if (mpTarget && ((mpTarget->mFlags & 0x10) || (mpTarget->mFlags & 4)) && !mArrived) {
            mArrived = 1;
            f32 wait = mpTarget->mPauseTime;
            f32 now = orderGetTime(this);
            cWaypoint* waypoint = mpTarget;  // read before the store
            mLeaveTime = now + wait;
            sVector4 stop = psAdd3(mpOwner->mPosition, waypoint->mForward);
            if (mpTarget->mFlags & 2) {
                steer->turnTowardsPosition(&stop);
            }
            if (mpTarget->mFlags & 4) {
                if (!waypointChooseNext(mpTarget, mpTarget)) {
                    mLeaveTime = 1.5f + orderGetTime(this);
                    steer->turnTowardsPosition(&stop);
                }
            }
        }
    }
    if (mWaiting && orderGetTime(this) >= mLeaveTime) {
        mWaiting = 0;
        mArrived = 0;
        if (mpTarget) {
            mpOwner->isKindOf(&cAirVehicle::sClass);
            mpTarget = waypointChooseNext(mpTarget, mpTarget);
            if (mpTarget) {
                psCopyVec4(&mGoalPosition, &mpTarget->mPosition);
                targetRefSetObjectKeepRadius(&mTarget, mpTarget);
                return;
            }
        }
        targetRefClear(&mTarget);
    }
}

int cFollowWaypointOrder::sendOrderTo(cWorldObject* receiver) const {
    if (mpTarget) {
        cFollowWaypointOrderMessage order;
        order.mpOwner = 0;
        order.mFlag11 = (mKind == 4);
        order.mpWaypoint = mpTarget;
        psCopyVec4(&order.mPos, &mTarget.mOffset);
        order.mScale = mTarget.radius();
        order.mbLinkable = mbLinkable;
        msgQueueDispatch(&static_cast<cMsgQueue&>(*receiver), &order, getEventTypeId(gFollowWaypointOrderMessageTypeIdGuard, gFollowWaypointOrderMessageTypeId));
    } else {
        cStopAndGuardOrderMessage order;
        order.mpTarget = 0;
        psCopyVec4(&order.mPos, &mGoalPosition);
        order.mScale = mRadius;
        order.mpOwner = 0;
        order.mFlag11 = (mKind == 4);
        msgQueueDispatch(&static_cast<cMsgQueue&>(*receiver), &order, getEventTypeId(gStopAndGuardOrderMessageTypeIdGuard, gStopAndGuardOrderMessageTypeId));
    }
    return 1;
}

f32 cFollowWaypointOrder::getHeight() {
    if (mpTarget) {
        return mpTarget->mPosition.y;
    }
    return mpOwner->mPosition.y;
}

int cFollowWaypointOrder::isWaypointOrder() {
    return 1;
}

void cFollowWaypointOrder::setLinkable(bool value) {
    mbLinkable = value;
}

bool cFollowWaypointOrder::isLinkable() {
    return mbLinkable;
}

int cFollowWaypointOrder::getLinkGroup() {
    return 5;
}

int cFollowWaypointOrder::getOrderType() const {
    return 0x2B;
}

int cFollowWaypointOrder::isFollowingWaypoints() {
    return 1;
}

int cFollowWaypointOrder::isLeaveTimePending() {
    return orderGetTime(this) < mLeaveTime;
}

int cFollowWaypointOrder::isDefensive() const {
    return 1;
}

cFollowWaypointOrder::~cFollowWaypointOrder() {}

static f32 sRunOverDelay = 1.0f;

extern s8 gRunOverWarningMessageTypeIdGuard;                         // guard of the type id of cRunOverWarningMessage
extern s32 gRunOverWarningMessageTypeId;

cAvoidRunOverOrder::cAvoidRunOverOrder(cOrderUnit* owner) : cOrder(owner, 0, 0) {
    targetRefSetPosition(&mTarget, &mpOwner->mPosition, 0.0f);
    f32 delay = sRunOverDelay;
    mfPhaseEnd = delay + orderGetTime(this);
}

bool cAvoidRunOverOrder::update(f32) {
    cCharacterMovementController* mover = mpOwner->getCharacterMovementController();
    bool expired = mfPhaseEnd <= orderGetTime(this);
    if (expired || mover->getPushLengthSq() < 16.0f) {
        mpOwner->getMoveController()->stop();
        return true;
    }
    const sVector4* goal = targetRefGetPosition(&mTarget);
    f32 high = mpOwner->getMaxTurnRate();
    f32 low = mpOwner->getForwardSpeed();
    mover->goToPosition(goal, 1, 0, 0, 2, 0.0f, low, high, 0.0f);
    return false;
}

bool cAvoidRunOverOrder::onRunOver(cRunOverWarningMessage*) {
    f32 delay = sRunOverDelay;
    mfPhaseEnd = delay + orderGetTime(this);
    return true;
}

void* cAvoidRunOverOrder::getClassId() {
    return &gAvoidRunOverOrderMsgClassId;
}

int cAvoidRunOverOrder::allowsFollowerUpdate() {
    return 0;
}

int cAvoidRunOverOrder::getOrderType() const {
    return 0x1B;
}

cAvoidRunOverOrder::~cAvoidRunOverOrder() {}

cMsgClassId gAvoidRunOverOrderMsgClassId(&gOrderMsgClassId);

// The node form that takes its type id from the message class (cMsgNode.h): the id is read inside the constructor, after the
// member pointer is bound
template <class M> s32 msgTypeId();

template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

template <> inline s32 msgTypeId<cRunOverWarningMessage>() { return getMsgTypeId(gRunOverWarningMessageTypeIdGuard, gRunOverWarningMessageTypeId); }

static cMsgNode<cAvoidRunOverOrder, cRunOverWarningMessage> sRunOverWarningMessageNode(gAvoidRunOverOrderMsgClassId, &cAvoidRunOverOrder::onRunOver);
