// The order of buildings (cUnoccupiedOrder): its per-frame update, the reaction to a new order message of the unit, and the
// static initialiser that registers the eight message handlers.
#include "game/net/cMsgNode.h"                  // first: cMsgHandler defined before the order classes (cMsgHandler.h)
#include "game/net/cBuildingControlOrder.h"
#include "game/net/cSurfaceVehicleControlOrder.h"
#include "game/net/cAirVehicleControlOrder.h"
#include "game/cUnoccupiedAirVehicleOrder.h"
#include "game/net/cCapturePointOrder.h"
#include "game/cAirVehicle.h"
#include "game/cBuildingImp.h"
#include "game/cBuilding.h"
#include "game/cCapturePoint.h"
#include "game/cSurfaceVehicle.h"
#include "game/cWorld.h"
#include "game/net/cPassengerEnteredMessage.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/sSeatArray.h"
#include "game/net/sAirMovementControl.h"
#include "game/net/event_ids.h"
#include "game/net/cWaitOrder.h"
#include "game/net/cAttackTargetOrderMessage.h"
#include "game/net/cFollowObjectOrderMessage.h"
#include "game/net/cEnterVehicleOrderMessage.h"
#include "game/net/cGoToAreaOrderMessage.h"
#include "game/net/cFollowWaypointOrderMessage.h"
#include "game/net/cEnterCapturePointOrderMessage.h"
#include "game/net/cActionStack.h"
#include "game/cPlayerSettings.h"

extern "C" {
void* unitGetMovement(cOrderUnit* unit);
int unitStopMovement(void* block, int reset);
void* airVehicleGetMoveController(void* animation);
void endState9__21cAirVehicleControllerFv(void* controller);
}

// The class list of these orders (the handlers below are registered in it)
cMsgClassId gUnoccupiedOrderMsgClassId(&gOrderMsgClassId);

// The type ids of the message classes that are not event classes (the statics live with the message senders)
extern s8 gPassengerEnteredMessageTypeIdGuard;
extern s32 gPassengerEnteredMessageTypeId;
extern s8 gUnusedOrderMessageATypeIdGuard;
extern s32 gUnusedOrderMessageATypeId;

template <class M>
s32 msgTypeId();

template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

template <> inline s32 msgTypeId<cPassengerEnteredMessage>() { return getMsgTypeId(gPassengerEnteredMessageTypeIdGuard, gPassengerEnteredMessageTypeId); }
template <> inline s32 msgTypeId<cFollowObjectOrderMessage>() { return getEventTypeId(gFollowObjectOrderMessageTypeIdGuard, gFollowObjectOrderMessageTypeId); }
template <> inline s32 msgTypeId<cGoToAreaOrderMessage>() { return getEventTypeId(gGoToAreaOrderMessageTypeIdGuard, gGoToAreaOrderMessageTypeId); }
template <> inline s32 msgTypeId<cFollowWaypointOrderMessage>() { return getEventTypeId(gFollowWaypointOrderMessageTypeIdGuard, gFollowWaypointOrderMessageTypeId); }
template <> inline s32 msgTypeId<cEnterVehicleOrderMessage>() { return getEventTypeId(gEnterVehicleOrderMessageTypeIdGuard, gEnterVehicleOrderMessageTypeId); }
template <> inline s32 msgTypeId<cEnterCapturePointOrderMessage>() { return getEventTypeId(gEnterCapturePointOrderMessageTypeIdGuard, gEnterCapturePointOrderMessageTypeId); }
template <> inline s32 msgTypeId<cAttackTargetOrderMessage>() { return getEventTypeId(gAttackTargetOrderMessageTypeIdGuard, gAttackTargetOrderMessageTypeId); }
template <> inline s32 msgTypeId<sUnusedOrderMessageA>() { return getMsgTypeId(gUnusedOrderMessageATypeIdGuard, gUnusedOrderMessageATypeId); }

// a new order of any other message class has the same reaction
bool cUnoccupiedOrder::onMessage(cFollowObjectOrderMessage*) {
    return onOrder();
}

bool cUnoccupiedOrder::onMessage(cGoToAreaOrderMessage*) {
    return onOrder();
}

bool cUnoccupiedOrder::onMessage(cFollowWaypointOrderMessage*) {
    return onOrder();
}

bool cUnoccupiedOrder::onMessage(cEnterVehicleOrderMessage*) {
    return onOrder();
}

bool cUnoccupiedOrder::onMessage(cEnterCapturePointOrderMessage*) {
    return onOrder();
}

bool cUnoccupiedOrder::onMessage(cAttackTargetOrderMessage*) {
    return onOrder();
}

bool cUnoccupiedOrder::onMessage(sUnusedOrderMessageA*) {
    return onOrder();
}

cUnoccupiedOrder::cUnoccupiedOrder(cOrderUnit* unit) : cOrder(unit, 0, 0) {}

bool cUnoccupiedOrder::update(f32) {
    if (mFlags == 0) {
        if (!mpOwner->isKindOf(&cBuildingImp::sClass)) {
            unitStopMovement(unitGetMovement(mpOwner), 0);
        }
        mFlags = 1;
    }
    return false;
}

// the unit is ordered to an object: it takes the order that fits its class
// restrict on message and an order of its own in each branch
bool cUnoccupiedOrder::onMessage(cPassengerEnteredMessage* __restrict message) {
    cOrderUnit* target = message->mpObject;
    if (target == mpOwner) {
        cActionStack* actions = mpActions;
        if (unitIsCommandedByLocalPlayer(gPlayerControllers, message->mpUnit)) {
            cOrder* order = 0;
            if (mpOwner->isKindOf(&cBuildingImp::sClass)) {
                order = new cBuildingControlOrder(mpOwner, message->mpUnit);
            } else if (mpOwner->isKindOf(&cSurfaceVehicle::sClass)) {
                order = new cSurfaceVehicleControlOrder(mpOwner, 1);
            } else if (mpOwner->isKindOf(&cAirVehicle::sClass)) {
                order = new cAirVehicleControlOrder(mpOwner);
            }
            actionStackPopAll(actions, actions);
            actionStackPushAction(actions, order);
        } else {
            cOrder* order;
            if (mpOwner->isKindOf(&cCapturePoint::sClass)) {
                order = new cCapturePointOrder(mpOwner, message->mpUnit);
            } else if (mpOwner->isKindOf(&cBuilding::sClass)) {
                order = new cBuildingGuardOrder(mpOwner);
            } else {
                order = new cWaitOrder(mpOwner, 0, 0, 0.0f);
            }
            actionStackPopAll(actions, actions);
            actionStackPushAction(actions, order);
        }
        if (mpOwner->isKindOf(&cAirVehicle::sClass)) {
            endState9__21cAirVehicleControllerFv(airVehicleGetMoveController(unitGetMovement(mpOwner)));
        }
    }
    return false;
}

// stops what the unit does; true when the record slot 222 gives out has bit 5 of its data's flags
bool cUnoccupiedOrder::onOrder() {
    mpOwner->getSeat(0);
    sSeatArray* record = mpOwner->getSeatData();
    if (record && (record->mpData->mFlags & 0x20)) {
        return true;
    }
    return false;
}

// the eight message handlers
static cMsgNode<cUnoccupiedOrder, cPassengerEnteredMessage> sPassengerEnteredMessageNode(gUnoccupiedOrderMsgClassId, &cUnoccupiedOrder::onMessage);
static cMsgNode<cUnoccupiedOrder, cFollowObjectOrderMessage> sFollowObjectOrderMessageNode(gUnoccupiedOrderMsgClassId, &cUnoccupiedOrder::onMessage);
static cMsgNode<cUnoccupiedOrder, cGoToAreaOrderMessage> sGoToAreaOrderMessageNode(gUnoccupiedOrderMsgClassId, &cUnoccupiedOrder::onMessage);
static cMsgNode<cUnoccupiedOrder, cFollowWaypointOrderMessage> sFollowWaypointOrderMessageNode(gUnoccupiedOrderMsgClassId, &cUnoccupiedOrder::onMessage);
static cMsgNode<cUnoccupiedOrder, cEnterVehicleOrderMessage> sEnterVehicleOrderMessageNode(gUnoccupiedOrderMsgClassId, &cUnoccupiedOrder::onMessage);
static cMsgNode<cUnoccupiedOrder, cEnterCapturePointOrderMessage> sEnterCapturePointOrderMessageNode(gUnoccupiedOrderMsgClassId, &cUnoccupiedOrder::onMessage);
static cMsgNode<cUnoccupiedOrder, cAttackTargetOrderMessage> sAttackTargetOrderMessageNode(gUnoccupiedOrderMsgClassId, &cUnoccupiedOrder::onMessage);
static cMsgNode<cUnoccupiedOrder, sUnusedOrderMessageA> sUnusedOrderMessageANode(gUnoccupiedOrderMsgClassId, &cUnoccupiedOrder::onMessage);
