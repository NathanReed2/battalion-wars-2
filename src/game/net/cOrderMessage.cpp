// The order messages (cOrderMessage's classes): each one hands itself to a listener list and builds a handler object for
// a unit.
#include "game/net/mp_wrappers.h"
#include "game/cCharacter.h"
#include "game/cAirVehicle.h"
#include "game/cTroop.h"
#include "game/cBuilding.h"
#include "game/net/cGame.h"
#include "game/net/event_ids.h"
#include "game/net/event_calls.h"
#include "game/net/cDefeatLamentOrder.h"
#include "game/net/cFollowWaypointOrder.h"
#include "game/net/cEnterVehicleOrder.h"
#include "game/net/cFollowObjectOrder.h"
#include "game/net/cGoToAreaOrder.h"
#include "game/cBraceOrder.h"
#include "game/cCowerOrder.h"
#include "game/cIdleOrder.h"
#include "game/net/cWaitOrder.h"
#include "game/net/cStopAndGuardOrder.h"
#include "game/net/cAttackTargetOrderMessage.h"
#include "game/net/cCarrierAttackOrderMessage.h"

f32 gJumpHeightScale = 0.05f;                   // read by the orders (cOrder, the dive / roll / strafe orders) and cHUDInteractionPrompt
#include "game/net/cFollowObjectOrderMessage.h"
#include "game/net/cEnterVehicleOrderMessage.h"
#include "game/net/cGoToAreaOrderMessage.h"
#include "game/net/cFollowWaypointOrderMessage.h"
#include "game/net/cLandOrderMessage.h"
#include "game/net/cBeachOrderMessage.h"
#include "game/net/cEnterCapturePointOrderMessage.h"
#include "game/net/cUnloadPassengersOrderMessage.h"
#include "game/net/cGuardPositionOrderMessage.h"
#include "game/net/cGuardPositionOrder.h"
#include "game/net/cFollowLeaderOrder.h"
#include "game/net/cWaitOrderMessage.h"
#include "game/net/cStopAndGuardOrderMessage.h"
#include "game/net/cFollowLeaderOrderMessage.h"
#include "game/net/cVictoryDanceOrderMessage.h"
#include "game/net/cDefeatLamentOrderMessage.h"
#include "game/net/cBraceOrderMessage.h"
#include "game/net/cCowerOrderMessage.h"
#include "game/net/cVictoryDanceOrder.h"
#include "game/net/cIdleOrderMessage.h"
#include "game/net/cEnterCapturePointOrder.h"
#include "game/net/cUnloadPassengersOrder.h"

// The id of cDefeatLamentOrderMessage is the one instance this unit owns.
s32 gDefeatLamentOrderMessageTypeId;
s8 gDefeatLamentOrderMessageTypeIdGuard;

// Event classes: each one hands itself to a listener list and builds a handler object for a unit.
// Allocations are actionHeapAlloc (operator new); the handler constructors belong to other units.

bool cOrderMessage::isOwnerActive() const {
    bool active = false;
    if (mpOwner && mpOwner->mpPlayer) {
        active = true;
    }
    return active;
}

void* cFollowObjectOrderMessage::create(cOrderUnit* unit, void* parent) const {
    if (mFlag10) {
        if (unitIsCommandedByLocalPlayer(gPlayerControllers, mpTarget)) {
            if (mpTarget->isKindOf(&cCharacter::sClass)) {
                unit->queueVoice(0);
            }
        }
    }
    if (mTime < 0.0f) {
        return new cFollowObjectOrder(unit, (int)parent, mpTarget, unit->getFollowDistance());
    }
    return new cFollowObjectOrder(unit, (int)parent, mpTarget, mTime);
}

void* cGoToAreaOrderMessage::create(cOrderUnit* unit, void* parent) const {
    cGoToAreaOrder* object = new cGoToAreaOrder(unit, (int)parent, &mPos, 1, 0, mRadius, 0);
    object->setLinkable(mbLinkable);
    object->mAreaFlag = mAreaFlag;
    return object;
}

void* cFollowWaypointOrderMessage::create(cOrderUnit* unit, void* parent) const {
    if (!mpWaypoint) {
        return 0;
    }
    cFollowWaypointOrder* object = new cFollowWaypointOrder(unit, (int)parent, mpWaypoint, &mPos, mScale);
    object->setLinkable(mbLinkable);
    return object;
}

void* cAttackTargetOrderMessage::create(cOrderUnit* unit, void* parent) const {
    return 0;
}

void* cCarrierAttackOrderMessage::create(cOrderUnit* unit, void* parent) const {
    return 0;
}

void* cEnterVehicleOrderMessage::create(cOrderUnit* unit, void* parent) const {
    cOrderUnit* target = mpTarget;
    if (mFlag10 && target->isKindOf(&cBuilding::sClass)) {
        unit->queueVoice(0x23);
    }
    return new cEnterVehicleOrder(unit, (int)parent, target, mTime);
}

void* cEnterCapturePointOrderMessage::create(cOrderUnit* unit, void* parent) const {
    if (!unit->isKindOf(&cTroop::sClass)) {
        return 0;
    }
    cOrderUnit* target = mpTarget;
    if (mFlag10 && target) {
        if (target->getCapturePointBase()) {
            s32 kind = target->getCapturePointBase()->mCapturePointType;
            if (kind == 1) {
                unit->queueVoice(0x22);
            } else if (kind == 0) {
                unit->queueVoice(0x21);
            }
        }
    }
    reinterpret_cast<cCharacter*>(unit)->mbGuardingCapturePoint = 0;
    return new cEnterCapturePointOrder(unit, (int)parent, target, mTime);
}

void* cBeachOrderMessage::create(cOrderUnit* unit, void* parent) const {
    void* object = actionHeapAlloc(0x90);
    if (object) {
        f32 scale = mScale;
        f32 one = 1.0f;
        object = __ct__11cBeachOrderFP10cOrderUnitffPC8sVector4b(object, unit, &mPos, mbUnloadPassengers, scale, one);
    }
    return object;
}

void* cLandOrderMessage::create(cOrderUnit* unit, void* parent) const {
    reinterpret_cast<cAirVehicle*>(unit)->mbLandAtGoal = 1;
    reinterpret_cast<cAirVehicle*>(unit)->mHeadingDegrees = mHeading;
    return new cGoToAreaOrder(unit, (int)parent, &mPos, 1, 0, mRadius, mbUnloadPassengers);
}

void* cUnloadPassengersOrderMessage::create(cOrderUnit* unit, void* parent) const {
    return new cUnloadPassengersOrder(unit, mbAll, mbForce);
}

void* cGuardPositionOrderMessage::create(cOrderUnit* unit, void* parent) const {
    return new cGuardPositionOrder(unit, (int)parent, 0, 0.0f);       // the third argument is the behaviour's kind
}

void* cWaitOrderMessage::create(cOrderUnit* unit, void* parent) const {
    if (mFlag10) {
        unit->queueVoice(0x1F);
    }
    return new cWaitOrder(unit, (int)parent, 0, 0.0f);
}

void* cStopAndGuardOrderMessage::create(cOrderUnit* unit, void* parent) const {
    if (mFlag10) {
        unit->queueVoice(0x20);
    }
    void* object;
    if (mpTarget) {
        object = new cStopAndGuardOrder(unit, (int)parent, mpTarget);
    } else {
        object = new cStopAndGuardOrder(unit, (int)parent, &mPos, mScale);
    }
    return object;
}

void* cFollowLeaderOrderMessage::create(cOrderUnit* unit, void* parent) const {
    return new cFollowLeaderOrder(unit, (int)parent);
}

void* cVictoryDanceOrderMessage::create(cOrderUnit* unit, void* parent) const {
    // parent reaches the base constructor as `kind`: one of the two types is open
    return new cVictoryDanceOrder(unit, (int)parent);
}

void* cDefeatLamentOrderMessage::create(cOrderUnit* unit, void* parent) const {
    // the 3rd ctor argument is mKind
    return new cDefeatLamentOrder(unit, (int)parent);
}

void* cBraceOrderMessage::create(cOrderUnit* unit, void* parent) const {
    return new cBraceOrder(unit, (int)parent);           // the 3rd constructor argument is the base's mKind
}

void* cCowerOrderMessage::create(cOrderUnit* unit, void* parent) const {
    return new cCowerOrder(unit, (int)parent);           // the 3rd constructor argument is the base's mKind
}

void* cIdleOrderMessage::create(cOrderUnit* unit, void* parent) const {
    return new cIdleOrder(unit);
}

void cIdleOrderMessage::dispatch(void* listeners) {
    msgQueueDispatch(listeners, this, getEventTypeId(gIdleOrderMessageTypeIdGuard, gIdleOrderMessageTypeId));
}

void cCowerOrderMessage::dispatch(void* listeners) {
    msgQueueDispatch(listeners, this, getEventTypeId(gCowerOrderMessageTypeIdGuard, gCowerOrderMessageTypeId));
}

void cBraceOrderMessage::dispatch(void* listeners) {
    msgQueueDispatch(listeners, this, getEventTypeId(gBraceOrderMessageTypeIdGuard, gBraceOrderMessageTypeId));
}

void cDefeatLamentOrderMessage::dispatch(void* listeners) {
    msgQueueDispatch(listeners, this, getEventTypeId(gDefeatLamentOrderMessageTypeIdGuard, gDefeatLamentOrderMessageTypeId));
}

void cVictoryDanceOrderMessage::dispatch(void* listeners) {
    msgQueueDispatch(listeners, this, getEventTypeId(gVictoryDanceOrderMessageTypeIdGuard, gVictoryDanceOrderMessageTypeId));
}

void cFollowLeaderOrderMessage::dispatch(void* listeners) {
    msgQueueDispatch(listeners, this, getEventTypeId(gFollowLeaderOrderMessageTypeIdGuard, gFollowLeaderOrderMessageTypeId));
}

void cStopAndGuardOrderMessage::dispatch(void* listeners) {
    msgQueueDispatch(listeners, this, getEventTypeId(gStopAndGuardOrderMessageTypeIdGuard, gStopAndGuardOrderMessageTypeId));
}

void cWaitOrderMessage::dispatch(void* listeners) {
    msgQueueDispatch(listeners, this, getEventTypeId(gWaitOrderMessageTypeIdGuard, gWaitOrderMessageTypeId));
}

void cGuardPositionOrderMessage::dispatch(void* listeners) {
    msgQueueDispatch(listeners, this, getEventTypeId(gGuardPositionOrderMessageTypeIdGuard, gGuardPositionOrderMessageTypeId));
}

void cUnloadPassengersOrderMessage::dispatch(void* listeners) {
    msgQueueDispatch(listeners, this, getEventTypeId(gUnloadPassengersOrderMessageTypeIdGuard, gUnloadPassengersOrderMessageTypeId));
}

void cEnterCapturePointOrderMessage::dispatch(void* listeners) {
    msgQueueDispatch(listeners, this, getEventTypeId(gEnterCapturePointOrderMessageTypeIdGuard, gEnterCapturePointOrderMessageTypeId));
}

void cBeachOrderMessage::dispatch(void* listeners) {
    msgQueueDispatch(listeners, this, getEventTypeId(gBeachOrderMessageTypeIdGuard, gBeachOrderMessageTypeId));
}

void cLandOrderMessage::dispatch(void* listeners) {
    msgQueueDispatch(listeners, this, getEventTypeId(gLandOrderMessageTypeIdGuard, gLandOrderMessageTypeId));
}

void cFollowWaypointOrderMessage::dispatch(void* listeners) {
    msgQueueDispatch(listeners, this, getEventTypeId(gFollowWaypointOrderMessageTypeIdGuard, gFollowWaypointOrderMessageTypeId));
}

void cGoToAreaOrderMessage::dispatch(void* listeners) {
    msgQueueDispatch(listeners, this, getEventTypeId(gGoToAreaOrderMessageTypeIdGuard, gGoToAreaOrderMessageTypeId));
}

void cEnterVehicleOrderMessage::dispatch(void* listeners) {
    msgQueueDispatch(listeners, this, getEventTypeId(gEnterVehicleOrderMessageTypeIdGuard, gEnterVehicleOrderMessageTypeId));
}

void cFollowObjectOrderMessage::dispatch(void* listeners) {
    msgQueueDispatch(listeners, this, getEventTypeId(gFollowObjectOrderMessageTypeIdGuard, gFollowObjectOrderMessageTypeId));
}

void cCarrierAttackOrderMessage::dispatch(void* listeners) {
    msgQueueDispatch(listeners, this, getEventTypeId(gCarrierAttackOrderMessageTypeIdGuard, gCarrierAttackOrderMessageTypeId));
}

void cAttackTargetOrderMessage::dispatch(void* listeners) {
    msgQueueDispatch(listeners, this, getEventTypeId(gAttackTargetOrderMessageTypeIdGuard, gAttackTargetOrderMessageTypeId));
}
