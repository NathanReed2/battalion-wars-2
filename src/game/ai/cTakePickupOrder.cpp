// cTakePickupOrder (signs up with an object, a cPickup) and the static initialiser that registers its two message handlers.
#include "game/cObject.h"
#include "game/cUnitBrain.h"
#include "game/net/cEnterVehicleOrder.h"
#include "game/cFollowLink.h"
#include "game/net/cFollowObjectOrder.h"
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
void* unitGetMovement(cOrderUnit* unit);
int unitHeadForPosition(void* block, const sVector4* position, f32 reach, f32 speed, cReflect* object);
int unitStopMovement(void* block, int reset);
void* unitGetMoveController(void* block);
sControlOrder* moveGetCurrentOrder(void* controller);
void holderSetUnitForArmy(cOrderUnit* holder, cOrderUnit* unit);
void pickupClearSignUp(cOrderUnit* holder, cOrderUnit* unit);
void pickupCollect(cOrderUnit* holder, cOrderUnit* unit);
sPathPoint* weaponTableFindFirstSlotTarget(void* block, s16* index);   // first weapon slot with a target (cWeaponTable)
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

cTakePickupOrder::cTakePickupOrder(cOrderUnit* owner, cOrderUnit* target, f32 height) : cOrder(owner, 0, 0) {
    targetRefSetObject(&mTarget, target, height, &gOrigin);
    holderSetUnitForArmy(target, mpOwner);
}

bool cTakePickupOrder::update(f32) {
    cReflect* target = mTarget.mpObject;
    cOrderUnit* object;
    bool done = false;
    if (target) {
        if (!target->isKindOf(&cPickup::sClass)) {
            done = true;
        } else if (static_cast<cOrderUnit*>(target)->getLifeState() != 1) {
            done = true;
        }
        int result = unitHeadForPosition(unitGetMovement(mpOwner), targetRefGetPosition(&mTarget), 0.5f, -1.0f, 0);
        if (result == 1 || result == 2) {
            done = true;
            pickupCollect(static_cast<cOrderUnit*>(target), mpOwner);
        }
        sControlOrder* order = moveGetCurrentOrder(unitGetMoveController(unitGetMovement(mpOwner)));
        if (order && order->mKind == 2) {
            sOrderPath* path = &order->mPath;
            int count = path->mCount;
            sPathItem* last;
            if (count == 0) {
                last = 0;
            } else {
                last = &path->mItems[count - 1];
            }
            if (last) {
                sVector4 point;
                pathItemGetPosition(last, &point, 0);
                sVector4 toPoint = psSub3Pairs(point, mpOwner->mPosition);
                f32 distance = lengthSqXZ(toPoint);
                if (distance < 16.0f || (order->mbShortened && distance < 144.0f)) {
                    done = true;
                    pickupCollect(static_cast<cOrderUnit*>(target), mpOwner);
                }
            }
        }
    } else {
        done = true;
    }
    if (done) {
        unitStopMovement(unitGetMovement(mpOwner), 0);
        return true;
    }
    object = static_cast<cOrderUnit*>(mTarget.mpObject);
    mpOwner->getMoveController()->mpPassThrough = reinterpret_cast<cMovingUnit*>(object);
    return false;
}

bool cTakePickupOrder::onMessage(cPickupClaimLostMessage* __restrict message) {
    if (message->mpHolder == static_cast<cOrderUnit*>(mTarget.mpObject)) {
        targetRefClear(&mTarget);
    }
    return true;
}

bool cTakePickupOrder::onMessage(cObjectInReachMessage* __restrict message) {
    if (message->mpUnit == reinterpret_cast<cMovingUnit*>(mTarget.mpObject)) {
        pickupCollect(static_cast<cOrderUnit*>(mTarget.mpObject), mpOwner);
        targetRefClear(&mTarget);
    }
    return true;
}

void cTakePickupOrder::onReplaced() {
    cPickup* holder = reinterpret_cast<cPickup*>(mTarget.mpObject);
    if (!holder) {
        return;
    }
    if (holder->mpSignedUp[mpOwner->mArmy] != mpOwner) {
        return;
    }
    pickupClearSignUp(reinterpret_cast<cOrderUnit*>(holder), mpOwner);
}

void* cTakePickupOrder::getClassId() {
    return &gTakePickupOrderMsgClassId;
}

int cTakePickupOrder::getLinkGroup() {
    return 0;
}

int cTakePickupOrder::getOrderType() const {
    return 0x2D;
}

cTakePickupOrder::~cTakePickupOrder() {}

// The type id of message class M (a specialisation per class, below).
template <class M>
s32 msgTypeId();

// The node form that takes its type id from M itself (as cDefeatLamentOrder's nodes).
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

template <> inline s32 msgTypeId<cPickupClaimLostMessage>() { return cPickupClaimLostMessage::typeId(); }
template <> inline s32 msgTypeId<cObjectInReachMessage>() { return cObjectInReachMessage::typeId(); }

// the handler list and the two message nodes
cMsgClassId gTakePickupOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cTakePickupOrder, cPickupClaimLostMessage> sPickupClaimLostMessageNode(gTakePickupOrderMsgClassId, &cTakePickupOrder::onMessage);
static cMsgNode<cTakePickupOrder, cObjectInReachMessage> sObjectInReachMessageNode(gTakePickupOrderMsgClassId, &cTakePickupOrder::onMessage);
