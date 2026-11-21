// Two orders of a unit that go to an object: cEnterVehicleOrder (walks up to it and starts the order that fits) and cFollowObjectOrder
// (follows it), and the small slots of their base cMoveToTargetOrder. cTakePickupOrder is its own file.
#include "game/cObject.h"
#include "game/cUnitBrain.h"
#include "game/cFollowLink.h"
#include "game/net/cFollowObjectOrder.h"
#include "game/net/cEnterVehicleOrder.h"
#include "game/net/cAttackOrder.h"
#include "game/net/cWaitOrder.h"
#include "game/net/cTakePickupOrder.h"
#include "game/cPickup.h"
#include "game/net/cPickupClaimLostMessage.h"
#include "game/net/cObjectInReachMessage.h"
#include "game/net/cJumpOrder.h"
#include "game/net/cPlayerJumpOrder.h"
#include "game/net/cPlayerController.h"
#include "game/net/cEnterVehicleOrderMessage.h"
#include "game/net/cFollowObjectOrderMessage.h"
#include "game/net/cWaitOrderMessage.h"
#include "game/net/event_ids.h"
#include "game/net/cNetObject.h"
#include "game/net/event_calls.h"
#include "game/net/net6_calls.h"
#include "game/cWorldObject.h"
#include "game/net/sUnitProfile.h"
#include "game/cCharacterMovementController.h"
#include "game/cAnimatedModel.h"
#include "game/cLevelSettings.h"
#include "game/cBuilding.h"
#include "game/cCharacter.h"
#include "game/cSurfaceVehicle.h"
#include "game/cAirVehicle.h"
#include "game/cCapturePoint.h"
#include "game/cUnit.h"
#include "game/sControlOrder.h"
#include "game/cClassDescriptor.h"
#include "game/kuju_ps.h"
#include "game/net/cEnterCapturePointOrder.h"
#include "game/vec_ops.h"
#include "game/pathSearchKeys.h"

class cUnit;

// a path point (weaponTableFindFirstSlotTarget's result)
struct sPathPoint {
  u8 pad_00[0x60];
  sVector4 mPosition;
};

extern "C" {
void* unitGetWeapons(cUnit* unit);
cPlayerController* unitFindLocalPlayer(void* unit);
void* unitGetMovement(cOrderUnit* unit);
void unitTryBanter(cOrderUnit* unit);
void unitClearTargetTables(cOrderUnit* unit);
int unitHeadForPosition(void* block, const sVector4* position, f32 reach, f32 speed, cReflect* object);
int unitTurnToPosition(void* block, const sVector4* position, f32 angle);
int unitStopMovement(void* block, int reset);
sControlOrder* moveGetCurrentOrder(void* controller);
sPathPoint* weaponTableFindFirstSlotTarget(void* block, s16* index);   // first weapon slot with a target (cWeaponTable)
void* weaponTableGetWeapon(void* block, int index);
int weaponCanTurnToTarget(void* a, void* b);
}

inline cEnterVehicleOrderMessage::cEnterVehicleOrderMessage() : mbSummoned(0), mTime(0.0f) {}

inline cEnterVehicleOrderMessage::cEnterVehicleOrderMessage(cOrderUnit* target) : mbSummoned(0), mTime(1.0f) {
    mpTarget = target;
}

inline cFollowObjectOrderMessage::cFollowObjectOrderMessage(cOrderUnit* target) : mTime(-1.0f) {
    mpTarget = target;
}

// what both orders store into their event after building it
static inline void setEventFlags(cOrderMessage& event, int kind) {
    event.mpOwner = 0;
    event.mFlag10 = 0;
    event.mFlag11 = kind == 4;
}

// the unit as net6_calls.h and the script glue declare it
static inline cNetObject* unitOf(cOrderUnit* object) {
    return static_cast<cNetObject*>(static_cast<cReflect*>(object));
}

static inline cUnit* scriptUnitOf(cOrderUnit* object) {
    return static_cast<cUnit*>(static_cast<cReflect*>(object));
}

// the unit's action list (net6_calls.h declares unitGetActions with another result type)
static inline cActionStack* actionsOf(cOrderUnit* unit) {
    return reinterpret_cast<cActionStack*>(unitGetActions(unitOf(unit)));
}

// the larger of a and b
static inline f32 maxf(f32 a, f32 b) {
    return (a - b >= 0.0f) ? a : b;
}

cEnterVehicleOrder::cEnterVehicleOrder(cOrderUnit* owner, int kind, cOrderUnit* target, f32 height)
    : cMoveToTargetOrder(owner, kind, 4, 0), mpTarget(target) {
    f32 size = target->getModel()->mBoundingRadius;
    f32 half = 0.5f;
    targetRefSetObject(&mTarget, target, half * size + height, &gOrigin);
    if (mpTarget->isKindOf(&cBuilding::sClass)) {
        cOrderUnit* building = mpTarget;
        if (building->getCount() && building->getSeat(0)->mSeatWeapon) {
            mMarkerState = 15;
        }
    }
}

bool cEnterVehicleOrder::update(f32) {
    cOrderUnit* target = mpTarget;
    mpOwner->getMoveController()->mpPassThrough = reinterpret_cast<cMovingUnit*>(target);
    bool valid = false;
    if (mTarget.mpObject && objectIsLive(reinterpret_cast<cObject*>(mTarget.mpObject))) {
        valid = true;
    }
    if (!valid) {
        targetRefClear(&mTarget);
        return true;
    }
    if (mTarget.mSet) {
        if (mpTarget->isFull()) {
            cActionStack* actions;
            cOrder* order = createOrder();
            actions = mpActions;
            actionStackPopAll(actions, actions);
            actionStackPushAction(actions, order);
            return false;
        }
        mpOwner->getMoveController()->mpDockUnit = reinterpret_cast<cMovingUnit*>(mpTarget);
    }
    cOrderUnit* unit = mpOwner;
    sVector4 toTarget = psSub3Pairs(*targetRefGetPosition(&mTarget), unit->mPosition);
    f32 distance = lengthSqXZ(toTarget);
    cAnimatedModel* model = mpOwner->getModel();
    f32 height = mTarget.mReachRadius;
    f32 ownerSize = mpOwner->getModel()->mBoundingRadius;
    f32 targetHeight = mTarget.mReachRadius;
    f32 reach = (targetHeight + ownerSize) * (height + model->mBoundingRadius);
    bool approach = true;
    bool moving = mpTarget->getUnitSensor();
    if (moving && distance > 225.0f) {
        if (psDot3(&toTarget, mpTarget->getVelocity()) > 0.0f) {
            if (psLengthSq3(mpTarget->getVelocity()) > 4.0f) {
                approach = false;
            }
        }
    }
    if (approach) {
        unitHeadForPosition(unitGetMovement(mpOwner), targetRefGetPosition(&mTarget), 0.0f, -1.0f, 0);
    } else {
        unitStopMovement(unitGetMovement(mpOwner), 0);
    }
    if (distance < reach) {
        return onReachedTarget();
    }
    return false;
}

bool cEnterVehicleOrder::onReachedTarget() {
    cActionStack* actions = mpActions;
    if (mTarget.mSet) {
        cOrder* order;
        if (!unitArmiesAreEqualOrArmy5(mpTarget, mpOwner, 1)) {
            cAttackOrder* attack = new cAttackOrder(mpOwner, mKind, mpTarget, 0);
            order = attack;
        } else if (mpTarget->isFull()) {
            order = createOrder();
        } else {
            if (mpOwner->isKindOf(&cCharacter::sClass)) {
                cOrderUnit* unit = mpOwner;
                if (!unit->getMoveController()->isSwimming()) {
                    sVector4 offset(0.0f, unit->getTypeData()->mJumpHeight, 0.0f, 1.0f);
                    cJumpOrder* boarding = new cJumpOrder(mpOwner, &offset.x, false, mpTarget, 0.0f, 0);
                    actionStackPushAction(actions, boarding);
                }
            } else {
                mpOwner->boardCarrier(mpTarget, -1);
            }
            return false;
        }
        actionStackPopAll(actions, actions);
        actionStackPushAction(actions, order);
        return false;
    }
    return true;
}

// the target read first, a default event filled field by field
int cEnterVehicleOrder::sendOrderTo(cWorldObject* receiver) const {
    cOrderUnit* target = static_cast<cOrderUnit*>(mTarget.mpObject);
    cEnterVehicleOrderMessage event;
    event.mpOwner = 0;
    event.mFlag11 = mKind == 4;
    event.mpTarget = target;
    event.mbSummoned = 0;
    event.mTime = 1.0f;
    msgQueueDispatch(&static_cast<cMsgQueue&>(*receiver), &event, getEventTypeId(gEnterVehicleOrderMessageTypeIdGuard, gEnterVehicleOrderMessageTypeId));
    return 1;
}

// the player's own unit
static inline cOrderUnit* ownUnitOf(cPlayerController* player) {
    return player->mpOwnUnit;
}
// the order's kind (a getter: read with the other call arguments)
static inline int kindOf(const cOrder* order) {
    return order->mKind;
}

// the order for the player's unit (follow it), or a plain 0x50-byte one when there is none
cOrder* cEnterVehicleOrder::createOrder() {
    cPlayerController* player = unitFindLocalPlayer(mpOwner);
    if (player) {
        cOrderUnit* leader = ownUnitOf(player);
        if (leader) {
            cFollowObjectOrder* follow = new cFollowObjectOrder(mpOwner, kindOf(this), leader, mpOwner->getFollowDistance());
            return follow;
        }
    }
    return new cWaitOrder(mpOwner, mKind, 0, 0.0f);
}

// the small slots cEnterVehicleOrder inherits
int cMoveToTargetOrder::getAreaFlag() {
    return 0;
}

void cMoveToTargetOrder::setLinkable(bool value) {
    mbLinkable = value;
}

bool cMoveToTargetOrder::isLinkable() {
    return mbLinkable;
}

int cMoveToTargetOrder::holdsPosition() {
    return 0;
}

int cMoveToTargetOrder::getMarkerState() const {
    return mMarkerState;
}

void cMoveToTargetOrder::onMoveUpdate() {}

int cEnterVehicleOrder::getOrderType() const {
    return 8;
}

cEnterVehicleOrder::~cEnterVehicleOrder() {}

cFollowObjectOrder::cFollowObjectOrder(cOrderUnit* owner, int kind, cReflect* target, f32 height) : cOrder(owner, kind, 0) {
    targetRefSetObject(&mTarget, target, height, &gOrigin);
    if (mpOwner->isKindOf(&cCharacter::sClass)) {
        reinterpret_cast<cCharacter*>(mpOwner)->mbGuardingCapturePoint = 0;
    }
    unitClearTargetTables(mpOwner);
}

bool cFollowObjectOrder::update(f32) {
    cReflect* target = mTarget.mpObject;
    if (!target) {
        mpOwner->mOrderLink.releaseFollowers(1);
        return true;
    }
    f32 low, d, radius;  // the max as a select
    radius = mTarget.mReachRadius;
    low = 8.0f;
    d = radius - low;
    f32 reach = d >= 0.0f ? radius : low;
    if (mpOwner->isKindOf(&cSurfaceVehicle::sClass)) {
        reach += mpOwner->getModel()->mBoundingRadius;
    }
    const sVector4* position = targetRefGetPosition(&mTarget);
    int result = unitHeadForPosition(unitGetMovement(mpOwner), position, reach, -1.0f, target);
    if (result == 1) {
        if (mpOwner->isKindOf(&cCharacter::sClass)) {
            unitTurnToPosition(unitGetMovement(mpOwner), targetRefGetPosition(&mTarget), 0.0f);
            if (target && target->isKindOf(&cCapturePoint::sClass)) {
                cOrderUnit* capturePoint = static_cast<cOrderUnit*>(target);
                if (capturePoint->chooseSeatForUnit(mpOwner, 0) != -1) {
                    if (mpOwner->mOrderLink.getLinkKind()) {
                        mpOwner->mOrderLink.disband();
                    }
                    cOrder* capture = new cEnterCapturePointOrder(mpOwner, mKind, capturePoint, 0.0f);
                    actionStackStopCurrent(actionsOf(mpOwner));
                    actionStackPushAction(actionsOf(mpOwner), capture);
                    return false;
                }
            }
        } else if (mpOwner->isKindOf(&cSurfaceVehicle::sClass)) {
            unitStopMovement(unitGetMovement(mpOwner), 0);
        }
    }
    sActionData* data = getActionData();
    int started = 0;
    sVector4 toUnit = psSub3Pairs(mpOwner->mPosition, *targetRefGetPosition(&mTarget));
    f32 distance = lengthSqXZ(toUnit);
    if (mpOwner->getInfo()->mUnitSubType == 4 && distance <= 10000.0f) {
        started = brainEngageThreat(mpOwner->mpAnim, gLevelSettings->getActionData(2, 0), &mTarget);
    }
    bool flying = mpOwner->isKindOf(&cAirVehicle::sClass) && distance < 10000.0f;
    if (!started) {
        if (distance <= reach * reach || flying) {
            started = brainReactToThreat(mpOwner->mpAnim);
        }
    }
    if (!started && result == 1 && mpOwner->isKindOf(&cSurfaceVehicle::sClass)) {
        s16 index = -1;
        sPathPoint* point = weaponTableFindFirstSlotTarget(unitGetWeapons(scriptUnitOf(mpOwner)), &index);
        if (point) {
            if (!weaponCanTurnToTarget(weaponTableGetWeapon(unitGetWeapons(scriptUnitOf(mpOwner)), index), point)) {
                unitTurnToPosition(unitGetMovement(mpOwner), &point->mPosition, 0.0f);
            }
        }
    }
    if (!started) {
        started = brainCheckPickupsAndMarkers(mpOwner->mpAnim, data);
    }
    if (!started && mTarget.mpObject) {
        unitChooseSubmarineDiveOrSurface(mpOwner->mpAnim, mTarget.mpObject);
    }
    unitTryBanter(mpOwner);
    return false;
}

sActionData* cFollowObjectOrder::getActionData() const {
    sVector4 toUnit = psSub3Pairs(mpOwner->mPosition, *targetRefGetPosition(&mTarget));
    if (lengthSqXZ(toUnit) > 4096.0f) {
        return gLevelSettings->getActionData(9, 1);
    }
    return gLevelSettings->getActionData(9, 0);
}

int cFollowObjectOrder::getMarkerState() const {
    return 2;
}

int cFollowObjectOrder::getOrderType() const {
    return 9;
}

int cFollowObjectOrder::isDefensive() const {
    return 1;
}

int cFollowObjectOrder::sendOrderTo(cWorldObject* receiver) const {
    cReflect* target = mTarget.mpObject;
    if (!target) {
        cWaitOrderMessage event;
        msgQueueDispatch(&static_cast<cMsgQueue&>(*receiver), &event, getEventTypeId(gWaitOrderMessageTypeIdGuard, gWaitOrderMessageTypeId));
    } else {
        cFollowObjectOrderMessage event(static_cast<cOrderUnit*>(target));
        event.mTime = static_cast<cOrderUnit*>(static_cast<cReflect*>(receiver))->getFollowDistance();
        setEventFlags(event, mKind);
        msgQueueDispatch(&static_cast<cMsgQueue&>(*receiver), &event, getEventTypeId(gFollowObjectOrderMessageTypeIdGuard, gFollowObjectOrderMessageTypeId));
    }
    return 1;
}

void cFollowObjectOrder::onTargetSwapped(cReflect* object, cReflect* other, bool set) {
    if (mTarget.mpObject != object) {
        return;
    }
    if (set) {
        targetRefSetObjectKeepRadius(&mTarget, other);
    } else {
        targetRefClear(&mTarget);
    }
}

bool cFollowObjectOrder::isPlayerCommanded() {
    bool result = false;
    cReflect* target = mTarget.mpObject;
    if (target && target->isKindOf(&cUnit::sClass)) {
        if (static_cast<cUnit*>(target)->mpPlayer) {
            result = true;
        }
    }
    return result;
}

int cFollowObjectOrder::getLinkGroup() {
    return 4;
}

cFollowObjectOrder::~cFollowObjectOrder() {}
