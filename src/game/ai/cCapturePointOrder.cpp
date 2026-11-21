// cCapturePointOrder: the order of a capture point, a cBuildingGuardOrder with three message handlers.
#include "game/net/cBuildingControlOrder.h"
#include "game/net/cCapturePointOrder.h"
#include "game/net/cPassengerEnteredMessage.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cNetObject.h"
#include "game/net/event_ids.h"
#include "game/net/event_calls.h"
#include "game/cUnit.h"
#include "game/cCapturePoint.h"
#include "game/net/cActionStack.h"

// The base destructors inline here
inline cGuardOrder::~cGuardOrder() {}
inline cGuardPositionOrder::~cGuardPositionOrder() {}

cCapturePointOrder::cCapturePointOrder(cOrderUnit* owner, cOrderUnit* unit) : cBuildingGuardOrder(owner) {
    if (unit) {
        cOrderUnit* capturePoint = mpOwner;
        capturePointStartCapture(reinterpret_cast<cCapturePoint*>(capturePoint), reinterpret_cast<cUnit*>(unit));
        if (reinterpret_cast<cCapturePoint*>(capturePoint)->mActive) {
            if (!unitArmiesAreEqualOrArmy5(unit, mpOwner, 0)) {
                reinterpret_cast<cCapturePoint*>(capturePoint)->mActive = 0;
                reinterpret_cast<cCapturePoint*>(capturePoint)->mbFlagWasLowered = 1;
            }
        }
    }
}

bool cCapturePointOrder::update(f32) {
    capturePointUpdate(reinterpret_cast<cCapturePoint*>(mpOwner), 0);
    return false;
}

// the action list takes the new order in place of what it runs
static inline void replaceOrder(cActionStack* actions, cOrder* order) {
    actionStackPopAll(actions, actions);
    actionStackPushAction(actions, order);
}

// the order's action list (an inline read: loaded ahead of the call)
static inline cActionStack* actionsOf(const cCapturePointOrder* order) { return order->mpActions; }
// the owner was ordered to a unit: a player's unit gets the order of a building with a player, any other the
// capture order with that unit
bool cCapturePointOrder::onPassengerEnteredMessage(cPassengerEnteredMessage* __restrict msg) {
    if (msg->mpObject == mpOwner) {
        cActionStack* actions = actionsOf(this);
        if (unitIsCommandedByLocalPlayer(gPlayerControllers, msg->mpUnit)) {
            replaceOrder(actions, new cBuildingControlOrder(mpOwner, 0));
        } else {
            replaceOrder(actions, new cCapturePointOrder(mpOwner, msg->mpUnit));
        }
    }
    return false;
}

bool cCapturePointOrder::onIncomingProjectileMessage(cIncomingProjectileMessage*) {
    return false;
}

// the message goes on to the units in the owner's seats
bool cCapturePointOrder::onEnemyNotificationMessage(cEnemyNotificationMessage* msg) {
    for (u32 seat = 0; seat < 10; seat++) {
        cUnit* occupant = mpOwner->getSeats()->getSeat(seat)->mpUnit;
        if (occupant) {
            cOrderUnit* view = static_cast<cOrderUnit*>(static_cast<cReflect*>(occupant));      // the unit as an order unit
            void* queue = view->mMessages;
            msgQueueDispatch(queue, msg, getMsgTypeId(gEnemyNotificationMessageTypeIdGuard, gEnemyNotificationMessageTypeId));
        }
    }
    capturePointCheckAlliedOccupant(reinterpret_cast<cCapturePoint*>(mpOwner));
    return false;
}

void* cCapturePointOrder::getClassId() {
    return &gCapturePointOrderMsgClassId;
}

cCapturePointOrder::~cCapturePointOrder() {}

// The type id of message class M (a specialisation per class, below).
template <class M>
s32 msgTypeId();

// The node form that takes its type id from M itself (see cMoveToTargetOrder.cpp).
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

template <> inline s32 msgTypeId<cPassengerEnteredMessage>() { return getMsgTypeId(gPassengerEnteredMessageTypeIdGuard, gPassengerEnteredMessageTypeId); }
template <> inline s32 msgTypeId<cIncomingProjectileMessage>() { return getEventTypeId(gIncomingProjectileMessageTypeIdGuard, gIncomingProjectileMessageTypeId); }
template <> inline s32 msgTypeId<cEnemyNotificationMessage>() { return getMsgTypeId(gEnemyNotificationMessageTypeIdGuard, gEnemyNotificationMessageTypeId); }

// the message class id and the handler nodes
cMsgClassId gCapturePointOrderMsgClassId(&gBuildingGuardOrderMsgClassId);
static cMsgNode<cCapturePointOrder, cPassengerEnteredMessage> sPassengerEnteredMessageNode(gCapturePointOrderMsgClassId, &cCapturePointOrder::onPassengerEnteredMessage);
static cMsgNode<cCapturePointOrder, cIncomingProjectileMessage> sIncomingProjectileMessageNode(gCapturePointOrderMsgClassId, &cCapturePointOrder::onIncomingProjectileMessage);
static cMsgNode<cCapturePointOrder, cEnemyNotificationMessage> sEnemyNotificationMessageNode(gCapturePointOrderMsgClassId, &cCapturePointOrder::onEnemyNotificationMessage);
