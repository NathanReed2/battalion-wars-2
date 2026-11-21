// cGoToAreaOrder: the behaviour of the order GoToArea (cGoToAreaOrderMessage) that takes its unit to a position, its one message handler and the
// small slots (cMoveToTargetOrder::getOrderType is emitted here).
#include "game/cUnitBrain.h"
#include "game/net/cGoToAreaOrder.h"
#include "game/net/cExitCarrierMessage.h"
#include "game/net/cGoToAreaOrderMessage.h"
#include "game/net/cPlayerJumpOrder.h"
#include "game/net/sAirMovementControl.h"
#include "game/net/event_ids.h"
#include "game/net/event_calls.h"
#include "game/net/cWaitOrder.h"

#include "game/net/cMsgNode.h"
#include "game/net/cNetObject.h"
#include "game/gNoObject.h"
#include "game/cCharacterMovementController.h"
#include "game/cMovingUnit.h"
#include "game/cWorldObject.h"
#include "game/cAnimatedModel.h"
#include "game/cAirVehicle.h"
#include "game/cLevelSettings.h"
#include "game/cUnit.h"
#include "game/cUnitBase.h"
#include "game/startup_calls.h"            // unitIsActive
#include "game/kuju_ps.h"

extern "C" {
void unitStopBottomAction(cOrderUnit* unit);
int unitHasLocalPlayer(cOrderUnit* unit);
void unitFindPlaceAtZoneEdge(cOrderUnit* unit, sVector4* out, f32 height, f32 other);
}

// the inline max of the vector library
static inline f32 maxf(f32 a, f32 b) {
    f32 d = a - b;
    return (d >= 0.0f) ? a : b;
}

// the order's inline constructor
inline cGoToAreaOrderMessage::cGoToAreaOrderMessage() : mPos(gOrigin), mScriptOption(0), mRadius(1.0f), mbLinkable(0), mAreaFlag(0) {}

cGoToAreaOrder::cGoToAreaOrder(cOrderUnit* owner, int kind, const sVector4* position, int a, cMovingUnit* passThrough, f32 radius, int c)
    : cMoveToTargetOrder(owner, kind, 11, 0) {
    mbStopBottomAction = a;
    mbUnloadPassengers = c;
    mpPassThrough = passThrough;
    mAreaFlag = 0;
    targetRefInit(&mOwnerGoal);
    cAnimatedModel* model = owner->getModel();
    f32 reach = maxf(radius, 1.0f + model->mBoundingRadius);
    if (mpOwner->isKindOf(&cAirVehicle::sClass)) {
        cOrderUnit* air = mpOwner;
        sAirMovementControl* state = air->getAirController();
        if (state->mFlightState == 5 || state->mFlightState == 7) {
            state->mFlightState = 3;
        }
        if (c || air->getAirController()->mbExactArrival) {
            reach = radius;
        }
    }
    targetRefSetPosition(&mTarget, position, reach);
    cOrderUnit* unit = mpOwner;
    targetRefSetPosition(&mOwnerGoal, &unit->mPosition, unit->getInfo()->mDefensiveRadius);
}

bool cGoToAreaOrder::update(f32 dt) {
    cMovingUnit* passThrough;
    cOrderUnit* unit;
    if (mFlags == 0) {
        mFlags = 1;
    }
    sActionData* action = getActionData();
    eBrainResult found = BRAIN_NOTHING;
    if (mKind != 4) {
        unit = mpOwner;
        targetRefSetPosition(&mOwnerGoal, &unit->mPosition, unit->getInfo()->mDefensiveRadius);
        if (!found) {
            found = (eBrainResult)brainEngageThreat(mpOwner->mpAnim, action, &mOwnerGoal);
        }
        if (!found) {
            found = (eBrainResult)brainCheckPickupsAndMarkers(mpOwner->mpAnim, action);
        }
    }
    if (!found) {
        passThrough = mpPassThrough;
        mpOwner->getMoveController()->mpPassThrough = passThrough;
        return cMoveToTargetOrder::update(dt);
    }
    return false;
}

sActionData* cGoToAreaOrder::getActionData() const {
    return gLevelSettings->getActionData(0x2B, 1);
}

bool cGoToAreaOrder::onReachedTarget() {
    int kind;
    cActionStack* actions = mpActions;
    if (mbStopBottomAction) {
        unitStopBottomAction(mpOwner);
    }
    if (mbUnloadPassengers) {
        cOrderUnit* unit = mpOwner;
        for (int seat = 1; seat < 10; seat++) {
            cUnit* passenger = reinterpret_cast<sSeat*>(unit->getSeat(seat))->mpUnit;
            if (passenger) {
                cMatrix4x4 matrix;
                unit->getSeatMatrix(seat, &matrix);
                sVector4 away;
                away.x = matrix.m[2][0];
                away.z = matrix.m[2][2];
                away.w = matrix.m[2][3];
                away.y = 0.0f;
                cExitCarrierMessage event(&away.x, 1.0f, false, 0.0f, 1);
                event.send(&static_cast<cMsgQueue&>(*passenger));
            }
        }
    }
    if (mpBelow == 0) {
        void* order;
        if (unitHasLocalPlayer(mpOwner)) {
            order = new cWaitOrder(mpOwner, mKind, 0, 0.0f);
        } else {
            order = actionHeapAlloc(0x58);
            if (order) {
                f32 radius = mTarget.mReachRadius;
                kind = mKind;
                order = __ct__18cStopAndGuardOrderFP10cOrderUnitiPC8sVector4f(order, mpOwner, kind, targetRefGetPosition(&mTarget), radius);
            }
        }
        actionStackStopCurrent(actions);
        actionStackPushAction(actions, static_cast<cOrder*>(order));
        return false;
    }
    return true;
}

// the order this behaviour was made from
int cGoToAreaOrder::sendOrderTo(cWorldObject* receiver) const {
    cGoToAreaOrderMessage order;
    psCopyVec4(&order.mPos, targetRefGetPosition(const_cast<sTargetRef*>(&mTarget)));
    order.mpOwner = 0;
    order.mFlag11 = mKind == 4;
    order.mAreaFlag = mAreaFlag;
    order.mbLinkable = const_cast<cGoToAreaOrder*>(this)->isLinkable();
    msgQueueDispatch(&static_cast<cMsgQueue&>(*receiver), &order, getEventTypeId(gGoToAreaOrderMessageTypeIdGuard, gGoToAreaOrderMessageTypeId));
    return 1;
}

int cGoToAreaOrder::getMarkerState() const {
    return 0;
}

// a cOutOfBoundsMessage message: re-aims the target at a position beside the unit until unitIsActive answers
bool cGoToAreaOrder::onOutOfBoundsMessage(cOutOfBoundsMessage*) {
    if (!mpOwner->mbOutOfBoundsReturning) {
        sVector4 position;
        unitFindPlaceAtZoneEdge(mpOwner, &position, 5.0f + mpOwner->getFollowDistance(), 0.0f);
        targetRefSetPosition(&mTarget, &position, mpOwner->getFollowDistance());
        if (unitIsActive(static_cast<cUnit*>(static_cast<cReflect*>(mpOwner)))) {
            mpOwner->mbOutOfBoundsReturning = 1;
        }
    }
    return false;
}

int cGoToAreaOrder::getLinkGroup() {
    return 1;
}

int cMoveToTargetOrder::getOrderType() const {
    return 0x14;
}

void* cGoToAreaOrder::getClassId() {
    return &gGoToAreaOrderMsgClassId;
}

int cGoToAreaOrder::getAreaFlag() {
    return mAreaFlag;
}

int cGoToAreaOrder::allowsPassingAttacks() {
    return 1;
}

// is cGoToAreaOrder's inline destructor (in the header).

// The type id of message class M (a specialisation per class, below).
template <class M>
s32 msgTypeId();

// The node form that takes its type id from M itself (as cDefeatLamentOrder's nodes).
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

extern s8 gOutOfBoundsMessageTypeIdGuard;                         // guard of the type id of cOutOfBoundsMessage
extern s32 gOutOfBoundsMessageTypeId;                        // its id
template <> inline s32 msgTypeId<cOutOfBoundsMessage>() { return getMsgTypeId(gOutOfBoundsMessageTypeIdGuard, gOutOfBoundsMessageTypeId); }

// the handler list and the node of the one handler
cMsgClassId gGoToAreaOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cGoToAreaOrder, cOutOfBoundsMessage> sOutOfBoundsMessageNode(gGoToAreaOrderMsgClassId, &cGoToAreaOrder::onOutOfBoundsMessage);
