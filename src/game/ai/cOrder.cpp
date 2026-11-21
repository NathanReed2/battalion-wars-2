// The order behaviours' base with its message handlers, the Action Heap and the handler
// nodes.
#include "game/net/cMsgNode.h"
// the node constructor that takes the type id from the message class, defined before cOrder.h names the nodes
template <class M> s32 msgTypeId();
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

#include "game/cMovingUnit.h"
#include "game/cReflectionManager.h"
#include "game/net/cGame.h"
#include "game/cAnimatedModel.h"
#include "game/frame_time.h"
#include "game/cWeapon.h"
#include "game/cWaterVehicleBase.h"
#include "game/cWaterVehicle.h"
#include "game/cWaterVehicleNetState.h"
#include "game/net/cNetProjectileShotMessage.h"
#include "game/net/cNetWaterVehicleStateMessage.h"
#include "game/net/cNetObjectTable.h"
#include "game/net/cOrder.h"
#include "game/cWeaponTable.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cNetDamageMessage.h"
#include "game/net/cEnemyNotificationMessage.h"
#include "game/cUnitMsgQueueVisitor.h"
#include "game/cBoardRequestMessage.h"
#include "game/net/cAerialManoeuvreOrderMessage.h"
#include "game/net/cProjectileDodgeEvent.h"
#include "game/net/cObjectInReachMessage.h"
#include "game/cRunOverWarningMessage.h"
#include "game/net/cPlayerJumpOrder.h"
#include "game/net/cHillSlideOrder.h"
#include "game/net/cAvoidRunOverOrder.h"
#include "game/net/cAttackOrder.h"
#include "game/net/cAerialManoeuvreOrder.h"
#include "game/cAirVehicle.h"
#include "game/sLuaHeap.h"
#include "game/cLog.h"
#include "game/cDamagedMessage.h"
#include "game/net/cMissionEndMessage.h"
#include "game/cTroop.h"
#include "game/cCapturePoint.h"
#include "game/cUnitObjectTable.h"
#include "game/net/relation_calls.h"
#include "game/net/cFollowLeaderOrderMessage.h"
#include "game/net/cIncomingProjectileMessage.h"
#include "game/net/cPushMessage.h"
#include "game/net/cDeathOrder.h"
#include "game/net/cHealthInterface.h"
#include "game/net/sUnitProfile.h"
#include "game/net/cGoToAreaOrder.h"
#include "game/net/cSwimOrder.h"
#include "game/net/cSubmarineDiveMessage.h"
#include "game/net/cSubmarineDiveOrder.h"
#include "game/net/cStopAndGuardOrder.h"
#include "game/net/cAttackTargetOrderMessage.h"
#include "game/net/cPassengerEnteredMessage.h"
#include "game/net/cControlTransferMessage.h"
#include "game/net/cOccupyCapturePointOrder.h"
#include "game/net/cOccupyCarrierOrder.h"
#include "game/net/cSurfaceVehicleControlOrder.h"
#include "game/net/cAirVehicleControlOrder.h"
#include "game/net/cBuildingControlOrder.h"
#include "game/net/cTroopControlOrder.h"
#include "game/net/cDefeatLamentOrderMessage.h"
#include "game/net/cVictoryDanceOrderMessage.h"
#include "game/cUnitGroupSelector.h"
#include "game/cBuilding.h"
#include "game/cMsgQueueVisitor.h"
#include "game/net/cObjectPoolList.h"
#include "game/vec_ops.h"
#include "game/scriptBindings.h"
#include "game/cCubicCurve.h"
#include "game/net/cPlayerController.h"
#include "game/net/cActionStack.h"
#include "game/cUnit.h"

// is its out-of-line copy; the Action Heap's sLuaHeap inlines it, as the other heap owners do
inline cFxMemoryHeapDougLea::~cFxMemoryHeapDougLea() {}

extern u8 gMissionComplete;
extern cLog* gActiveLog;
extern f32 gJumpHeightScale;                        // 0.05 (a variable of another unit)

extern "C" {
int unitIsInvulnerable(cMovingUnit* unit);
int unitIsCommandedByLocalPlayer(void* world, cOrderUnit* object);
int unitHasLocalPlayer(cUnit* unit);
int unitIsCommandable(cUnit* unit);
int unitCanDetectInvisOf(cOrderUnit* unit, cOrderUnit* other);
int carrierAskDriverToBoard(cOrderUnit* carrier, int arg);
void pickupCollect(cMovingUnit* unit, cOrderUnit* owner);
int unitGetAttackStyle(cOrderUnit* unit);
int unitHeadForPosition(void* block, const sVector4* position, f32 reach, f32 other, cReflect* object);
void* unitGetMovement(cOrderUnit* unit);
int unitIsActive(cOrderUnit* unit);
bool unitQueryBottomAction(cOrderUnit* unit);
void unitStopMovement(void* block, int value);
void unitFindPlaceAtZoneEdge(cOrderUnit* unit, sVector4* out, f32 height, f32 other);
int weaponIsEffectiveAgainstTarget(cAttachedWeapon* weapon, cReflect* object);
cPlayerController* unitFindLocalPlayer(cOrderUnit* unit);
u32 unitGetAllegianceKinds(cOrderUnit* unit, int flag);
int objectTableAddForTenSeconds(void* table, cReflect* object, u32 flags);
void orderSendMessageToNearbyUnits(cOrder* order, int object);
void controllerStartInvulnerable(cPlayerController* controller);
void unitBindController(cOrderUnit* unit, cPlayerController* controller);
void unitReleaseController(cOrderUnit* unit);
void unitSetActive(cUnit* unit, bool on, bool b, int c);
int unitTransferPlayerById(cOrderUnit* unit, const cObjectId* id, int a, int b, int c);
int unitTransferPlayer(cNetObject* self, cNetObject* object, int a, int b, int c);
}

// the weapon table and the order code type the unit as cOrderUnit, the extern "C" callees below as cUnit / cObject
static inline cUnit* unitOf(cOrderUnit* unit) {
    return reinterpret_cast<cUnit*>(unit);
}
static inline cObject* objectOf(cOrderUnit* object) {
    return reinterpret_cast<cObject*>(object);
}

// the messages the base hands to its shared body
bool cOrder::onMessage(cFollowObjectOrderMessage* msg) {
    return orderReplaceActionsFromMessage(this, msg, 0);
}

bool cOrder::onMessage(cGoToAreaOrderMessage* msg) {
    return orderReplaceActionsFromMessage(this, msg, 0);
}

bool cOrder::onMessage(cFollowWaypointOrderMessage* msg) {
    return orderReplaceActionsFromMessage(this, msg, 0);
}

bool cOrder::onMessage(cEnterVehicleOrderMessage* msg) {
    return orderReplaceActionsFromMessage(this, msg, 0);
}

bool cOrder::onMessage(cUnusedOrderMessageA* msg) {
    return orderReplaceActionsFromMessage(this, msg, 0);
}

bool cOrder::onMessage(cUnloadPassengersOrderMessage* msg) {
    return orderReplaceActionsFromMessage(this, msg, 0);
}

bool cOrder::onMessage(cUnusedOrderMessageB* msg) {
    return orderReplaceActionsFromMessage(this, msg, 0);
}

bool cOrder::onMessage(cGuardPositionOrderMessage* msg) {
    return orderReplaceActionsFromMessage(this, msg, 0);
}

bool cOrder::onMessage(cWaitOrderMessage* msg) {
    return orderReplaceActionsFromMessage(this, msg, 0);
}

bool cOrder::onMessage(cVictoryDanceOrderMessage* msg) {
    return orderReplaceActionsFromMessage(this, msg, 0);
}

bool cOrder::onMessage(cBraceOrderMessage* msg) {
    return orderReplaceActionsFromMessage(this, msg, 0);
}

bool cOrder::onMessage(cCowerOrderMessage* msg) {
    return orderReplaceActionsFromMessage(this, msg, 0);
}

bool cOrder::onMessage(cIdleOrderMessage* msg) {
    return orderReplaceActionsFromMessage(this, msg, 0);
}

bool cOrder::onMessage(cFollowLeaderOrderMessage* msg) {
    return orderReplaceActionsFromMessageKeepLink(this, msg);
}

extern "C" sTargetRef* targetRefInit(sTargetRef* target) {
    targetRefClear(target);
    return target;
}

extern "C" void targetRefSetObject(sTargetRef* target, cReflect* object, f32 radius, const sVector4* offset) {
    target->mpObject = object;
    target->mRadius = radius;
    target->mReachRadius = radius;
    psCopyVec4(&target->mOffset, offset);
    // x and y are compared as one 64-bit word, z as a float
    bool hasOffset;
    if (*reinterpret_cast<const u64*>(offset) == *reinterpret_cast<const u64*>(&gOrigin) && offset->z == gOrigin.z) {
        hasOffset = false;
    } else {
        hasOffset = true;
    }
    target->mHasOffset = hasOffset;
    cAnimatedModel* model = static_cast<cOrderUnit*>(target->mpObject)->getModel();
    if (model) {
        target->mReachRadius = target->mRadius + model->mBoundingRadius;
    }
    target->mSet = 1;
}

extern "C" void targetRefSetPosition(sTargetRef* target, const sVector4* position, f32 radius) {
    target->mpObject = 0;
    target->mRadius = radius;
    target->mReachRadius = radius;
    psCopyVec4(&target->mOffset, position);
    target->mHasOffset = 0;
    target->mSet = 1;
}

extern "C" void targetRefClear(sTargetRef* target) {
    target->mpObject = 0;
    psCopyVec4(&target->mOffset, &gOrigin);
    target->mRadius = 0.0f;
    target->mReachRadius = 0.0f;
    target->mHasOffset = 0;
    target->mSet = 0;
}

extern "C" void targetRefSetObjectKeepRadius(sTargetRef* target, cReflect* object) {
    targetRefSetObject(target, object, target->mRadius, &target->mOffset);
}

extern "C" void targetRefSetPositionKeepRadius(sTargetRef* target, const sVector4* position) {
    targetRefSetPosition(target, position, target->mRadius);
}

extern "C" void targetRefSetPositionToObject(sTargetRef* target) {
    targetRefSetPositionKeepRadius(target, &static_cast<cOrderUnit*>(target->mpObject)->mPosition);
}

extern "C" const sVector4* targetRefGetPosition(const sTargetRef* target) {
    if (target->mpObject) {
        return &static_cast<cOrderUnit*>(target->mpObject)->mPosition;
    }
    return &target->mOffset;
}

// the position of the target into out (the object's placement applied to the offset); 0 when the object is gone
extern "C" int targetRefResolvePosition(const sTargetRef* target, sVector4* out) {
    if (!target->mpObject) {
        psCopyVec4(out, &target->mOffset);
        return 1;
    }
    if (!objectIsLive(objectOf(static_cast<cOrderUnit*>(target->mpObject)))) {
        return 0;
    }
    if (target->mHasOffset) {
        sVector4 offset = target->mOffset;  // unused
        psXformPointXyFirstChain(out, &target->mOffset, &static_cast<cOrderUnit*>(target->mpObject)->mRight);
    } else {
        psCopyVec4(out, &static_cast<cOrderUnit*>(target->mpObject)->mPosition);
    }
    return 1;
}

// the two targets are closer than 5
extern "C" int targetRefsAreClose(sTargetRef* a, const sTargetRef* b) {
    sVector4 positionA;
    sVector4 positionB;
    if (targetRefResolvePosition(a, &positionA) && targetRefResolvePosition(b, &positionB)) {
        sVector4 difference = psSub3Pairs(positionB, positionA);
        if (psLengthSq3(&difference) < 25.0f) {
            return 1;
        }
    }
    return 0;
}

// a unit of the move query's list
static inline cMovingUnit* touchedUnit(const cMovementController* controller, u32 i) {
    return controller->mpTouchedUnits[i];
}

// counts the units with a target close to this one; *blocked counts those whose controller's hasReachedGoal holds
extern "C" int targetRefCountUnitsWithCloseTarget(sTargetRef* target, cMovementController* controller, u32* count, u32* blocked) {
    cMovingUnit* unit;
    if (controller->mTouchedCount > 1) {
        for (u32 i = 0; i < controller->mTouchedCount; i++) {
            unit = touchedUnit(controller, i);
            if (unit) {
                if (targetRefsAreClose(target, unitGetCurrentActionTarget(unit))) {
                    (*count)++;
                    if (reinterpret_cast<cMovementController*>(unit->getMoveController())->hasReachedGoal()) {
                        (*blocked)++;
                    }
                }
            }
        }
    }
    return *count;
}

cOrder::cOrder(cOrderUnit* owner, int kind, s16 flags) {
    mActionMode = 0;
    targetRefInit(&mTarget);
    mFlags = flags;
    mpOwner = owner;
    mfPhaseEnd = 0.0f;
    mpAbove = 0;
    mpBelow = 0;
    mpActions = 0;
    mbFinished = 0;
    mKind = kind;
    targetRefSetPosition(&mTarget, &owner->mPosition, 0.0f);
}

extern sLuaHeap gActionHeap;                   // the Action Heap (defined with the nodes below)
s32 gActionHeapSize = -1;                          // its size, -1 while it does not exist
f32 gNetworkPushIgnoreLength = 3.0f;                        // a network game ignores a push not longer than this
extern const f32 gCapturePointReachDistSq[2];
const f32 gCapturePointReachDistSq[2] = {1600.0f, 0.0f};    // [0]: the squared distance (40) compares with

extern "C" void actionHeapShutdown() {
    actionStackDeleteFinished();
    gActionHeap.shutdown();
    gActionHeapSize = -1;
}

extern "C" void actionHeapInit(u32 bytes) {
    if (gActionHeapSize == -1) {
        gActionHeapSize = bytes;
        gActionHeap.init("Action Heap", bytes);
    }
}

cOrder::~cOrder() {
}

// builds the order the message asks for (force: without the owner checks) and replaces the actions with it
extern "C" bool orderReplaceActionsFromMessage(cOrder* order, void* message, int force) {
    cOrderMessage* msg = static_cast<cOrderMessage*>(message);
    if (!force) {
        if (order->ignoresOrders() || actionStackFindBottomAction(order->mpActions)->ignoresOrders()) {
            return false;
        }
        if (unitHasLocalPlayer(unitOf(order->mpOwner)) && msg->mFlag12 && unitIsActive(order->mpOwner)) {
            unitIsCommandable(unitOf(order->mpOwner));        // result unused
        }
        if (msg->isOwnerActive()) {
            if (!unitIsActive(order->mpOwner) || !unitIsCommandable(unitOf(order->mpOwner))) {
                return false;
            }
        }
    }
    void* next;
    if (msg->mFlag11 || msg->isOwnerActive()) {
        next = msg->create(order->mpOwner, reinterpret_cast<void*>(4));
    } else {
        next = msg->create(order->mpOwner, reinterpret_cast<void*>(orderGetTargetOrderKind(order)));
    }
    if (!next) {
        return true;
    }
    order->mpOwner->mOrderLink.leave();
    order->onReplaced();
    orderReplaceActions(order, static_cast<cOrder*>(next));
    return true;
}

void cOrder::onReplaced() {
}

extern "C" bool orderReplaceActionsFromMessageKeepLink(cOrder* order, cFollowLeaderOrderMessage* message) {
    if (order->ignoresOrders() || actionStackFindBottomAction(order->mpActions)->ignoresOrders()) {
        return false;
    }
    void* next;
    if (unitHasLocalPlayer(unitOf(order->mpOwner))) {
        next = message->create(order->mpOwner, reinterpret_cast<void*>(4));
    } else {
        next = message->create(order->mpOwner, reinterpret_cast<void*>(orderGetTargetOrderKind(order)));
    }
    if (!next) {
        return true;
    }
    order->onReplaced();
    orderReplaceActions(order, static_cast<cOrder*>(next));
    return true;
}

// the base does not handle the message
extern "C" bool orderIgnoreMessage(void*, void*) {
    return false;
}

extern "C" void orderReplaceActions(cOrder* order, cOrder* action) {
    return actionStackReplaceWith(order->mpActions, action);
}

// starts the order (noteEnemy) the message names
bool cOrder::onMessage(cEnemyNotificationMessage* msg) {
    if (!unitIsActive(mpOwner)) {
        return false;
    }
    noteEnemy(msg->mpEnemy, 4, msg->mpTarget, 0);
    return true;
}

// the object behind a reflection header that sits 8 bytes into its class; its data holds a chance in percent
struct sOrderTargetData {
  u8 pad_00[0x80];
  f32 mChance;
};
struct sOrderTarget {
  u8 pad_00[0x98];
  sOrderTargetData* mpData;
};

// an enemy that hit the unit is attacked (and remembered); the object named by the message's first id may start an order by chance
bool cOrder::onMessage(cIncomingProjectileMessage* msg) {
    cObjectHeader* header = cReflectionManager::get().findObject(msg->mObjectId);
    cOrderUnit* sender = header ? static_cast<cOrderUnit*>(header) : 0;
    if (!sender) {
        return false;
    }
    if (!unitIsActive(mpOwner)) {
        return false;
    }
    if (unitOwnersAreHostile(reinterpret_cast<cNetObject*>(sender), reinterpret_cast<cNetObject*>(mpOwner))) {
        if (!sender->mbInvisible || unitCanDetectInvisOf(mpOwner, sender)) {
            noteEnemy(reinterpret_cast<int>(sender), 2, 0, 0);
            timedUnitTableAddUnit(&mpOwner->mAttackers, unitOf(sender), 1.0f);
        }
        if (!unitIsCommandedByLocalPlayer(gPlayerControllers, mpOwner)) {
            mpOwner->queueVoice(3);
        }
    }
    if ((u32)isFlanking() == 1) {
        sVector4 toOwner = psSub3Pairs(mpOwner->mPosition, *targetRefGetPosition(&mTarget));
        if (lengthSqXZ(toOwner) <= gCapturePointReachDistSq[0]) {
            return false;
        }
    }
    if (!unitIsCommandedByLocalPlayer(gPlayerControllers, mpOwner)) {
        cObjectHeader* targetHeader = cReflectionManager::get().findObject(reinterpret_cast<const cObjectId&>(msg->mProjectileId));
        cReflect* reflect = targetHeader ? static_cast<cReflect*>(targetHeader) : 0;
        sOrderTarget* target = reinterpret_cast<sOrderTarget*>(reflect);
        if (reflect) {
            target = reinterpret_cast<sOrderTarget*>(reinterpret_cast<u8*>(reflect) - 8);
        }
        u32 roll = randomU32Below(100);
        if (target) {
            if ((f32)roll < target->mpData->mChance && mKind != 5 && mpOwner->canDodge(target)) {
                cOrder* order = mpOwner->createDodgeOrder(target);
                if (order) {
                    actionStackPushAction(mpActions, order);
                }
            }
        }
    }
    return true;
}

int cOrder::isFlanking() {
    return 0;
}

// the object a damage message came
static inline cOrderUnit* sourceOf(cDamagedMessage* msg) {
    return reinterpret_cast<cOrderUnit*>(msg->mpSource);
}

// damage to the unit: with the unit's health at 0 or below (and a flag bit clear) the actions give way to a cDeathOrder (the kill
// behaviour, attacker: the source when it is a world object); else the unit turns on a hostile source unit
bool cOrder::onMessage(cDamagedMessage* msg) {
    cGame* game = &gGame;
    if (game->mIsNetworkGame && !msg->mFlag15) {
        return true;
    }
    if (mpOwner->isKindOf(&cBuildingImp::sClass)) {
        if (reinterpret_cast<cBuildingImp*>(mpOwner)->getBase()->mIndestructible) {
            return true;
        }
    }
    if (msg->mFlag14) {
        mpOwner->getMaterial()->setHealthPercent(0);
    }
    if (mpOwner->getMaterial()->getHealth() <= 0.0f) {
        if (!(mpOwner->mFlags14 & 0x100000)) {
            cReflect* attacker = 0;
            if (sourceOf(msg)) {
                if (sourceOf(msg)->isKindOf(&cWorldObject::sClass)) {
                    attacker = sourceOf(msg);
                }
            }
            cOrder* order;
            if (mpOwner->isKindOf(&cCharacter::sClass)) {
                cOrderUnit* character = mpOwner;
                order = new cDeathOrder(mpOwner, attacker, character->mFlags2E8 & 1, msg->mFlag16);
            } else {
                order = new cDeathOrder(mpOwner, attacker, false, msg->mFlag16);
            }
            mpOwner->mOrderLink.leave();
            actionStackPopAll(mpActions, mpActions);
            actionStackPushAction(mpActions, order);
        }
    } else {
        int local = unitIsCommandedByLocalPlayer(gPlayerControllers, sourceOf(msg));
        if (msg->mAmount > 0.0f || local || (0.0f == msg->mAmount && unitIsInvulnerable(reinterpret_cast<cMovingUnit*>(mpOwner)))) {
            mpOwner->queueVoice(7);
            if (sourceOf(msg)) {
                if (sourceOf(msg)->isKindOf(&cUnit::sClass)) {
                    cOrderUnit* unit = reinterpret_cast<cOrderUnit*>(msg->mpSource);   // sourceOf's cast written out
                    if (unit) {
                        if (unitOwnersAreHostile(reinterpret_cast<cNetObject*>(unit), reinterpret_cast<cNetObject*>(mpOwner))) {
                            if (!unit->mbInvisible || unitCanDetectInvisOf(mpOwner, unit)) {
                                noteEnemy(reinterpret_cast<int>(unit), 2, 0, 0);
                            }
                        } else if (local) {
                            if (unit->mId != mpOwner->mId) {
                                mpOwner->queueVoice(5);
                            }
                        }
                    }
                }
            }
        }
    }
    return true;
}

// x clamped to lo .. hi
static inline f32 clampBetween(f32 x, f32 lo, f32 hi) {
    return clampByOd(x, lo, hi);
}

// the level part of a push message's direction, scaled, into out's x / z (both products before the stores)
static inline void pushScaleLevelPart(sNetVec3* out, const cPushMessage* msg, f32 scale) {
    f32 x = msg->mDirX * scale;
    f32 z = msg->mDirZ * scale;
    out->x = x;
    out->z = z;
}

// a push on a character whose controller's slot 9 is clear: a cJumpOrder sends it off along the impulse (in a network game only
// one longer than gNetworkPushIgnoreLength, which is also sent to the others)
bool cOrder::onMessage(cPushMessage* msg) {
    if (mpOwner->getMaterial()->getHealth() > 0.0f) {
        if (mKind == 5) {
            actionStackStopCurrentOfKind5(mpActions);
        }
        if (mpOwner->isKindOf(&cCharacter::sClass)) {
            if (!mpOwner->getMoveController()->isJumping()) {
                f32 scale = msg->mStrength;
                scale /= static_cast<cMassInterface&>(*unitOf(mpOwner)).getMass();
                sNetVec3 impulse;
                f32 y = clampBetween(scale * msg->mDirY, msg->mMinY, msg->mMaxY);
                pushScaleLevelPart(&impulse, msg, scale);
                impulse.y = y;
                f32 length = fastSqrtAssigned(psLengthSq3(&impulse));
                if (!gGame.mIsNetworkGame || length > gNetworkPushIgnoreLength) {
                    cOrder* order = new cJumpOrder(mpOwner, &impulse.x, true, 0, 0.0f, 0);
                    actionStackPushAction(mpActions, order);
                    if (gGame.mIsNetworkGame) {
                        gGame.mpSession->mpMessages->sendThrowUnit(reinterpret_cast<cNetObject*>(mpOwner), &impulse);
                    }
                }
            }
        }
    }
    return true;
}

bool cOrder::onMessage(cUnusedUnitEvent* msg) {
    return true;
}

// the order's actions, read again where the message handler keeps them
static inline cActionStack* actionsOf(const cOrder* order) {
    return order->mpActions;
}

// The kind of the order a unit takes against a target (requestOrder's fourth argument, orderGetTargetOrderKind's result): 4 when
// the message's owner is active, the message forces it (mFlag11) or the current action is of kind 3; else 2.
enum eTargetOrderKind {
    TARGET_ORDER_DEFAULT = 2,
    TARGET_ORDER_DIRECTED = 4
};

// the order of the message (kind 4 when the message's owner is active or mFlag11 is set) replaces the current actions; not when the
// local player commands the unit, nor when the actions already attack that target with that kind
bool cOrder::onMessage(const cAttackTargetOrderMessage* msg) {
    if (unitIsCommandedByLocalPlayer(gPlayerControllers, mpOwner)) {
        return false;
    }
    eTargetOrderKind kind = static_cast<eTargetOrderKind>(orderGetTargetOrderKind(this));
    if (msg->isOwnerActive()) {
        kind = TARGET_ORDER_DIRECTED;
    }
    int attackKind = 0;
    cObjectId attackTarget;
    actionStackGetAttackTarget(&attackTarget, mpActions, &attackKind);
    if (msg->mpTarget && (s32)attackTarget.mValue == msg->mpTarget->mId && kind == attackKind && !msg->isOwnerActive()) {
        return false;
    }
    bool character = false;
    if (mpOwner->isKindOf(&cCharacter::sClass)) {
        if (mpOwner->getTypeData()->mMeleeWeapon) {
            character = true;
        }
    }
    int hasOwner = 0;
    if (msg->mpOwner || msg->mFlag12) {
        hasOwner = 1;
    }
    cTargetOrder* order = static_cast<cTargetOrder*>(requestOrder(msg->mpTarget, hasOwner, 0, msg->mFlag11 ? TARGET_ORDER_DIRECTED : kind, 0));
    if (msg->isOwnerActive()) {
        order->mbCommanded = true;
        order->mpCommander = reinterpret_cast<cOrderUnit*>(msg->mpOwner);
    }
    if (msg->mFlag10) {
        cAttachedWeapon* weapon = unitSelectWeapon(mpOwner, 1);
        if (weapon) {
            if (weaponIsEffectiveAgainstTarget(weapon, msg->mpTarget)) {
                mpOwner->queueVoice(2);
            } else {
                mpOwner->queueVoice(0x2D);
            }
        }
    }
    cActionStack* actions = actionsOf(this);
    onReplaced();
    bool ownerAction = false;
    if (msg->isOwnerActive()) {
        if (actionStackFindBottomAction(actions)->getOrderType() == 2) {
            static_cast<cStopAndGuardOrder*>(actionStackFindBottomAction(actions))->resetAnimation();
            if (!msg->mpTarget || !msg->mpTarget->isKindOf(&cCapturePoint::sClass)) {
                ownerAction = true;
                if (!character) {
                    order->mbGuardResponse = 1;
                }
            }
        }
    }
    unitStopMovement(unitGetMovement(mpOwner), 0);
    if (actions->mpCurrent->mKind == 5) {
        if (ownerAction) {
            if (mpOwner->mOrderLink.getLinkKind()) {
                mpOwner->mOrderLink.disband();
            }
            actionStackPopToBottomAction(actions);
        } else {
            mpOwner->mOrderLink.leave();
            actionStackClearUnderCurrent(actions);
        }
        actionStackInsertUnderCurrent(actions, order);
    } else {
        if (ownerAction) {
            if (mpOwner->mOrderLink.getLinkKind()) {
                mpOwner->mOrderLink.disband();
            }
            actionStackPopToBottomAction(actions);
        } else {
            mpOwner->mOrderLink.leave();
            actionStackPopAll(actions, actions);
        }
        actionStackPushAction(actions, order);
    }
    return true;
}

// an air vehicle's orders take it
bool cOrder::onMessage(cLandOrderMessage* msg) {
    if (mpOwner->isKindOf(&cAirVehicle::sClass)) {
        return orderReplaceActionsFromMessage(this, msg, 0);
    }
    return false;
}

// and a water vehicle's
bool cOrder::onMessage(cBeachOrderMessage* msg) {
    if (mpOwner->isKindOf(&cWaterVehicle::sClass)) {
        return orderReplaceActionsFromMessage(this, msg, 0);
    }
    return false;
}

bool cOrder::onMessage(cEnterCapturePointOrderMessage* msg) {
    return orderReplaceActionsFromMessage(this, msg, 0);
}

bool cOrder::onMessage(cAerialManoeuvreOrderMessage* msg) {
    if (mKind != 5 && msg->mTimeLimit < 4.0f) {
        cActionStack* actions = mpActions;
        cOrder* order = new cAerialManoeuvreOrder(mpOwner, 5, msg->mManoeuvre, &msg->mPosition, msg->mManoeuvreId, msg->mTimeLimit);
        actionStackPushAction(actions, order);
    }
    return false;
}

bool cOrder::onMessage(cObjectInReachMessage* msg) {
    if (unitIsCommandedByLocalPlayer(gPlayerControllers, mpOwner)) {
        pickupCollect(msg->mpUnit, mpOwner);
    }
    return true;
}

extern "C" int orderHeadForTarget(cOrder* order, f32 a, f32 b) {
    sVector4 target;
    if (order->mTarget.mHasOffset) {
        targetRefResolvePosition(&order->mTarget, &target);
    } else {
        psCopyVec4(&target, targetRefGetPosition(&order->mTarget));
    }
    if (a < 0.0f) {
        a = order->mpOwner->getGroupSpeed();
    }
    if (b < 0.0f) {
        order->mpOwner->getMaxTurnRate();  // result unused
    }
    b = order->mTarget.mReachRadius;
    unitHeadForPosition(unitGetMovement(order->mpOwner), &target, b, a, 0);
    return 1;
}

extern "C" void orderRaiseKindToLink(cOrder* order) {
    if (order->mpBelow) {
        if (order->mpBelow->mKind > order->mKind) {
            order->mKind = order->mpBelow->mKind;
        }
    }
}

extern "C" int orderGetTargetOrderKind(cOrder* order) {
    cOrder* current = order->mpActions->mpCurrent;
    if (current && current->mKind == 5) {
        current = current->mpBelow;
    }
    if (current && current->mKind == 3) {
        return 4;
    }
    return 2;
}

void cOrder::noteEnemy(int object, int kind, cOrderUnit* sender, int) {
    if (!sender || unitOwnersAreHostile(reinterpret_cast<cNetObject*>(sender), reinterpret_cast<cNetObject*>(mpOwner))) {
        orderSendMessageToNearbyUnits(this, object);
    } else if (kind == 4u) {
        sVector4 diff = psSub3Pairs(mpOwner->mPosition, sender->mPosition);
        f32 distanceSq = diff.x * diff.x + diff.z * diff.z;
        if (distanceSq > mpOwner->getInfo()->mIgnoreNotificationRange * mpOwner->getInfo()->mIgnoreNotificationRange) {
            return;
        }
    }
    if (!unitIsCommandedByLocalPlayer(gPlayerControllers, mpOwner)) {
        objectTableAddForTenSeconds(unitGetObjectTable(mpOwner), reinterpret_cast<cReflect*>(object), kind);
    }
}

cOrder* cOrder::requestOrder(cOrderUnit* unit, int flag, cUnit* target, int kind, int arg) {
    cOrder* order = mpOwner->createAttackOrder(unit, kind, arg);
    if (!order) {
        return 0;
    }
    if (usesDefensiveRadius(unit, flag, target)) {
        if (target) {
            orderSetSecondTarget(static_cast<cTargetOrder*>(order), target, mpOwner->getInfo()->mDefensiveRadius);
        } else {
            targetRefSetPosition(&static_cast<cAttackOrder*>(order)->mTarget50, &mpOwner->mPosition, mpOwner->getInfo()->mDefensiveRadius);
        }
    }
    return order;
}

bool cOrder::usesDefensiveRadius(cOrderUnit*, int flag, cUnit*) {
    bool result = false;
    if (!unitGetAttackStyle(mpOwner) && !flag) {
        result = true;
    }
    return result;
}

// the message (the owner, an object) goes to every listed unit that has an action (only for an owner with a local player) and to the units
// within the owner's enemy-notification range
extern "C" void orderSendMessageToNearbyUnits(cOrder* order, int object) {
    cUnitBase* info = order->mpOwner->getInfo();
    cEnemyNotificationMessage message(order->mpOwner, object);
    if (unitFindLocalPlayer(order->mpOwner)) {
        cUnitMsgQueueVisitor visitor;
        visitor.mpNext = reinterpret_cast<cPoolVisitor*>(&message);
        visitListedObjects(&visitor);
    }
    cOrderUnit* unit = order->mpOwner;
    u32 flags = unitGetAllegianceKinds(unit, 1);
    msgQueueVisitObjectsInRadius(reinterpret_cast<cMsgQueueVisitor*>(&message), &unit->mPosition, info->mEnemyNotificationRange, order->mpOwner, flags, true);
}

// the unit and the object it touched: the unit takes a cOccupyCapturePointOrder (a capture point) or cOccupyCarrierOrder order towards it, the
// network told in a network game; the object itself, when the touching unit is commanded by the local player, takes a cSurfaceVehicleControlOrder
// (surface vehicle) or cAirVehicleControlOrder (air vehicle) order, else, when it has no passengers, its default order (createDefaultOrder)
bool cOrder::onMessage(cPassengerEnteredMessage* __restrict msg) {
    cOrderUnit* unit = msg->mpUnit;
    cOrder* order = 0;
    if (unit == mpOwner) {
        if (msg->mpObject->isKindOf(&cCapturePoint::sClass)) {
            order = new cOccupyCapturePointOrder(mpOwner, msg->mpObject);
        } else {
            order = new cOccupyCarrierOrder(mpOwner, msg->mpObject);
        }
        if (gGame.mIsNetworkGame) {
            bool fixed = false;
            if (msg->mpObject->isKindOf(&cBuilding::sClass)) {
                fixed = true;
            } else if (msg->mpObject->mRemote) {
                fixed = true;
            }
            if (fixed) {
                gGame.mpSession->mpMessages->sendSlotRequestForUnit(reinterpret_cast<cNetObject*>(mpOwner), reinterpret_cast<cNetObject*>(msg->mpObject), mpOwner->mSeatIndex);
            } else {
                gGame.mpSession->mpMessages->sendSlotOccupant(reinterpret_cast<cNetObject*>(mpOwner), msg->mpObject->mUnitNumber, mpOwner->mSeatIndex, 1);
            }
        }
    } else if (msg->mpObject == mpOwner) {
        if (unitIsCommandedByLocalPlayer(gPlayerControllers, msg->mpUnit)) {
            if (mpOwner->isKindOf(&cSurfaceVehicle::sClass)) {
                order = new cSurfaceVehicleControlOrder(mpOwner, 1);
            } else if (mpOwner->isKindOf(&cAirVehicle::sClass)) {
                order = new cAirVehicleControlOrder(mpOwner);
            }
        } else if (!mpOwner->getSeats()->getPassengerCount()) {
            order = mpOwner->createDefaultOrder(0);
        }
    }
    if (order) {
        actionStackPopAll(mpActions, mpActions);
        actionStackPushAction(mpActions, order);
    }
    return true;
}

// a character that is not in a seat starts the order of the unit
bool cOrder::onMessage(cPassengerLeftMessage* msg) {
    cSeatList* seats = mpOwner->getSeats();
    if (seats && !seats->isManned()) {
        cOrder* order = mpOwner->createDefaultOrder(0);
        actionStackPopAll(mpActions, mpActions);
        actionStackPushAction(mpActions, order);
    }
    return true;
}

// a player's controller takes the unit (or leaves it): the unit gives up its order link; for a taken unit the controller is
// bound to it and the unit takes the order of its kind
bool cOrder::onMessage(cControlTransferMessage* __restrict msg) {
    cOrderUnit* unit = msg->mpUnit;
    cOrder* order = 0;
    if (mpOwner == unit) {
        mpOwner->mOrderLink.leave();
        unitSetActive(reinterpret_cast<cUnit*>(mpOwner), true, true, 1);
        controllerResetForNewUnit(msg->mpController);
        unitBindController(msg->mpUnit, msg->mpController);
        int mode = msg->mMode;
        cPlayerController* controller = msg->mpController;
        controller->mTransferMode = mode;
        controller->mInvulnerableUntil = 0.0f;
        if ((u32)(mode - 1) <= 1) {
            hudPlayEventSound(&controller->self200(), 8);
            if (mpOwner->isKindOf(&cCharacter::sClass)) {
                mpOwner->queueVoice(0x15);
            } else if (mpOwner->isKindOf(&cSurfaceVehicle::sClass)) {
                mpOwner->queueVoice(0x16);
            } else if (mpOwner->isKindOf(&cSurfaceVehicle::sClass)) {  // tested twice: 0x18 is never sent
                mpOwner->queueVoice(0x18);
            } else if (mpOwner->isKindOf(&cAirVehicle::sClass)) {
                mpOwner->queueVoice(0x17);
            }
        } else if (mode == 3) {
            controllerStartInvulnerable(controller);
        }
        if (mpOwner->isKindOf(&cTroop::sClass)) {
            if (!mpOwner->getTypeData()->mPlayerMeleeWeapon) {
                order = new cTroopControlOrder(mpOwner);
            }
            orderReplaceActions(this, order);
        }
        if (mpOwner->isKindOf(&cSurfaceVehicle::sClass)) {
            orderReplaceActions(this, new cSurfaceVehicleControlOrder(mpOwner, 1));
        }
        if (mpOwner->isKindOf(&cBuildingImp::sClass)) {
            orderReplaceActions(this, new cBuildingControlOrder(mpOwner, 0));
        }
        if (mpOwner->isKindOf(&cAirVehicle::sClass)) {
            orderReplaceActions(this, new cAirVehicleControlOrder(mpOwner));
        }
    } else if (mpOwner == msg->mpReleased) {
        mpOwner->mOrderLink.leave();
        unitReleaseController(msg->mpReleased);
        orderReplaceActions(this, mpOwner->createDefaultOrder(0));
    }
    return true;
}

bool cOrder::onMessage(cBoardRequestMessage* msg) {
    if (mpOwner->isKindOf(&cUnitCarrier::sClass)) {
        *msg->mpResult = carrierAskDriverToBoard(mpOwner, msg->mpPlayerController);
    }
    return true;
}

extern "C" int orderSubOrderKind(int kind) {
    if ((u32)(kind - 1) <= 1) {
        kind = 3;
    }
    return kind;
}

bool cOrder::onMessage(cSteepSlopeMessage* msg) {
    if (mKind != 5) {
        cOrder* order = new cHillSlideOrder(mpOwner);
        if (order) {
            if (mpOwner->mOrderLink.getLinkKind()) {
                mpOwner->mOrderLink.disband();
            }
            actionStackPushAction(mpActions, order);
        }
    }
    return false;
}

bool cOrder::onMessage(cMoveFailedMessage* msg) {
    return false;
}

bool cOrder::onMessage(cUnitRevivedMessage* msg) {
    return true;
}

bool cOrder::onMessage(cPlacedOnGroundMessage* msg) {
    return true;
}

template <class M> s32 msgTypeId();
extern s32 gMoveFailedMessageTypeId;                        // cMovementController.cpp's
extern s8 gMoveFailedMessageTypeIdGuard;

// the other event type ids
s32 gUnusedOrderMessageATypeId;
s8 gUnusedOrderMessageATypeIdGuard;
s32 gUnusedOrderMessageBTypeId;
s8 gUnusedOrderMessageBTypeIdGuard;
s32 gUnusedOrderMessageCTypeId;
s8 gUnusedOrderMessageCTypeIdGuard;
s32 gFollowLeaderOrderMessageTypeId;
s8 gFollowLeaderOrderMessageTypeIdGuard;
s32 gVictoryDanceOrderMessageTypeId;
s8 gVictoryDanceOrderMessageTypeIdGuard;
s32 gUnusedUnitEventTypeId;
s8 gUnusedUnitEventTypeIdGuard;
s32 gEnemyNotificationMessageTypeId;
s8 gEnemyNotificationMessageTypeIdGuard;
extern s8 gAerialManoeuvreOrderMessageTypeIdGuard;
extern s32 gAerialManoeuvreOrderMessageTypeId;
extern s8 gSteepSlopeMessageTypeIdGuard;
extern s32 gSteepSlopeMessageTypeId;
extern s8 gPlacedOnGroundMessageTypeIdGuard;
extern s32 gPlacedOnGroundMessageTypeId;
extern s8 gDrowningMessageTypeIdGuard;
extern s32 gDrowningMessageTypeId;
extern s8 gOutOfBoundsMessageTypeIdGuard;
extern s32 gOutOfBoundsMessageTypeId;
extern s8 gRunOverWarningMessageTypeIdGuard;
extern s32 gRunOverWarningMessageTypeId;
extern s8 gSubmarineDiveMessageTypeIdGuard;
extern s32 gSubmarineDiveMessageTypeId;
extern s8 gProjectileDodgeMessageTypeIdGuard;
extern s32 gProjectileDodgeMessageTypeId;

template <> inline s32 msgTypeId<cFallingMessage>() { return getEventTypeId(gFallingMessageTypeIdGuard, gFallingMessageTypeId); }
template <> inline s32 msgTypeId<cIncomingProjectileMessage>() { return getEventTypeId(gIncomingProjectileMessageTypeIdGuard, gIncomingProjectileMessageTypeId); }
template <> inline s32 msgTypeId<cDamagedMessage>() { return cDamagedMessage::typeId(); }
template <> inline s32 msgTypeId<cPushMessage>() { return getEventTypeId(gPushMessageTypeIdGuard, gPushMessageTypeId); }
template <> inline s32 msgTypeId<cUnusedUnitEvent>() { return getEventTypeId(gUnusedUnitEventTypeIdGuard, gUnusedUnitEventTypeId); }
template <> inline s32 msgTypeId<const cAttackTargetOrderMessage>() { return getEventTypeId(gAttackTargetOrderMessageTypeIdGuard, gAttackTargetOrderMessageTypeId); }
template <> inline s32 msgTypeId<cEnemyNotificationMessage>() { return getEventTypeId(gEnemyNotificationMessageTypeIdGuard, gEnemyNotificationMessageTypeId); }
template <> inline s32 msgTypeId<cPassengerEnteredMessage>() { return getEventTypeId(gPassengerEnteredMessageTypeIdGuard, gPassengerEnteredMessageTypeId); }
template <> inline s32 msgTypeId<cPassengerLeftMessage>() { return getEventTypeId(gPassengerLeftMessageTypeIdGuard, gPassengerLeftMessageTypeId); }
template <> inline s32 msgTypeId<cControlTransferMessage>() { return getEventTypeId(gControlTransferMessageTypeIdGuard, gControlTransferMessageTypeId); }
template <> inline s32 msgTypeId<cBoardRequestMessage>() { return getEventTypeId(gBoardRequestMessageTypeIdGuard, gBoardRequestMessageTypeId); }
template <> inline s32 msgTypeId<cObjectInReachMessage>() { return cObjectInReachMessage::typeId(); }
template <> inline s32 msgTypeId<cLandOrderMessage>() { return getEventTypeId(gLandOrderMessageTypeIdGuard, gLandOrderMessageTypeId); }
template <> inline s32 msgTypeId<cBeachOrderMessage>() { return getEventTypeId(gBeachOrderMessageTypeIdGuard, gBeachOrderMessageTypeId); }
template <> inline s32 msgTypeId<cAerialManoeuvreOrderMessage>() { return getEventTypeId(gAerialManoeuvreOrderMessageTypeIdGuard, gAerialManoeuvreOrderMessageTypeId); }
template <> inline s32 msgTypeId<cUnitRevivedMessage>() { return getEventTypeId(gUnitRevivedMessageTypeIdGuard, gUnitRevivedMessageTypeId); }
template <> inline s32 msgTypeId<cSteepSlopeMessage>() { return getEventTypeId(gSteepSlopeMessageTypeIdGuard, gSteepSlopeMessageTypeId); }
template <> inline s32 msgTypeId<cMoveFailedMessage>() { return getEventTypeId(gMoveFailedMessageTypeIdGuard, gMoveFailedMessageTypeId); }
template <> inline s32 msgTypeId<cPlacedOnGroundMessage>() { return getEventTypeId(gPlacedOnGroundMessageTypeIdGuard, gPlacedOnGroundMessageTypeId); }
template <> inline s32 msgTypeId<cEnterCapturePointOrderMessage>() { return getEventTypeId(gEnterCapturePointOrderMessageTypeIdGuard, gEnterCapturePointOrderMessageTypeId); }
template <> inline s32 msgTypeId<cDrowningMessage>() { return getEventTypeId(gDrowningMessageTypeIdGuard, gDrowningMessageTypeId); }
template <> inline s32 msgTypeId<cOutOfBoundsMessage>() { return getEventTypeId(gOutOfBoundsMessageTypeIdGuard, gOutOfBoundsMessageTypeId); }
template <> inline s32 msgTypeId<cRunOverWarningMessage>() { return getEventTypeId(gRunOverWarningMessageTypeIdGuard, gRunOverWarningMessageTypeId); }
template <> inline s32 msgTypeId<cUnusedOrderMessageC>() { return getEventTypeId(gUnusedOrderMessageCTypeIdGuard, gUnusedOrderMessageCTypeId); }
template <> inline s32 msgTypeId<cStopAndGuardOrderMessage>() { return getEventTypeId(gStopAndGuardOrderMessageTypeIdGuard, gStopAndGuardOrderMessageTypeId); }
template <> inline s32 msgTypeId<cMissionEndMessage>() { return cMissionEndMessage::typeId(); }
template <> inline s32 msgTypeId<cSubmarineDiveMessage>() { return getEventTypeId(gSubmarineDiveMessageTypeIdGuard, gSubmarineDiveMessageTypeId); }
template <> inline s32 msgTypeId<cProjectileDodgeEvent>() { return getEventTypeId(gProjectileDodgeMessageTypeIdGuard, gProjectileDodgeMessageTypeId); }
template <> inline s32 msgTypeId<cFollowObjectOrderMessage>() { return getEventTypeId(gFollowObjectOrderMessageTypeIdGuard, gFollowObjectOrderMessageTypeId); }
template <> inline s32 msgTypeId<cGoToAreaOrderMessage>() { return getEventTypeId(gGoToAreaOrderMessageTypeIdGuard, gGoToAreaOrderMessageTypeId); }
template <> inline s32 msgTypeId<cFollowWaypointOrderMessage>() { return getEventTypeId(gFollowWaypointOrderMessageTypeIdGuard, gFollowWaypointOrderMessageTypeId); }
template <> inline s32 msgTypeId<cEnterVehicleOrderMessage>() { return getEventTypeId(gEnterVehicleOrderMessageTypeIdGuard, gEnterVehicleOrderMessageTypeId); }
template <> inline s32 msgTypeId<cUnusedOrderMessageA>() { return getEventTypeId(gUnusedOrderMessageATypeIdGuard, gUnusedOrderMessageATypeId); }
template <> inline s32 msgTypeId<cUnloadPassengersOrderMessage>() { return getEventTypeId(gUnloadPassengersOrderMessageTypeIdGuard, gUnloadPassengersOrderMessageTypeId); }
template <> inline s32 msgTypeId<cUnusedOrderMessageB>() { return getEventTypeId(gUnusedOrderMessageBTypeIdGuard, gUnusedOrderMessageBTypeId); }
template <> inline s32 msgTypeId<cGuardPositionOrderMessage>() { return getEventTypeId(gGuardPositionOrderMessageTypeIdGuard, gGuardPositionOrderMessageTypeId); }
template <> inline s32 msgTypeId<cWaitOrderMessage>() { return getEventTypeId(gWaitOrderMessageTypeIdGuard, gWaitOrderMessageTypeId); }
template <> inline s32 msgTypeId<cVictoryDanceOrderMessage>() { return getEventTypeId(gVictoryDanceOrderMessageTypeIdGuard, gVictoryDanceOrderMessageTypeId); }
template <> inline s32 msgTypeId<cBraceOrderMessage>() { return getEventTypeId(gBraceOrderMessageTypeIdGuard, gBraceOrderMessageTypeId); }
template <> inline s32 msgTypeId<cCowerOrderMessage>() { return getEventTypeId(gCowerOrderMessageTypeIdGuard, gCowerOrderMessageTypeId); }
template <> inline s32 msgTypeId<cIdleOrderMessage>() { return getEventTypeId(gIdleOrderMessageTypeIdGuard, gIdleOrderMessageTypeId); }
template <> inline s32 msgTypeId<cFollowLeaderOrderMessage>() { return getEventTypeId(gFollowLeaderOrderMessageTypeIdGuard, gFollowLeaderOrderMessageTypeId); }

// unless the order is of kind 5: a character takes a cSwimOrder order; a submerged water vehicle (cWaterVehicle::mSubmerged over 0.9)
// gets the surface message (cSubmarineDiveMessage with 0)
bool cOrder::onMessage(cDrowningMessage* msg) {
    if (mKind != 5) {
        if (mpOwner->isKindOf(&cCharacter::sClass)) {
            cOrder* order = new cSwimOrder(mpOwner, 4, 5.0f, true);
            actionStackReplaceWith(mpActions, order);
        }
        if (mpOwner->isKindOf(&cWaterVehicle::sClass)) {
            cOrderUnit* vehicle = mpOwner;
            if (reinterpret_cast<cWaterVehicle*>(vehicle)->mSubmerged > 0.9f) {
                cSubmarineDiveMessage message(0);
                msgQueueDispatch(vehicle->mMessages, &message, msgTypeId<cSubmarineDiveMessage>());
            }
        }
    }
    return true;
}

// a unit with a controller handles it as; else it starts a cGoToAreaOrder order towards a point above itself
bool cOrder::onMessage(cOutOfBoundsMessage* msg) {
    bool moving = mpOwner->getUnitSensor();
    if (!moving) {
        return false;
    }
    if (mpOwner->mpController) {
        onMsgA(msg);
    } else {
        if (unitIsActive(mpOwner)) {
            mpOwner->mbOutOfBoundsReturning = 1;
        }
        if (mKind == 5) {
            return true;
        }
        cAnimatedModel* model = mpOwner->getModel();
        sVector4 position;
        unitFindPlaceAtZoneEdge(mpOwner, &position, 1.0f + (model->mBoundingRadius + mpOwner->getFollowDistance()), 0.0f);
        cOrder* order = new cGoToAreaOrder(mpOwner, 4, &position, 0, 0, mpOwner->getFollowDistance(), 0);
        actionStackPushAction(mpActions, order);
    }
    return true;
}

// the controller's out-of-bounds message time, read through the inline
static inline f32 messageTimeOf(const cPlayerController* controller) { return controller->mOutOfBoundsTime; }

// the player's controller asks to show the out-of-bounds message once
bool cOrder::onMsgA(void*) {
    cPlayerController* controller = mpOwner->mpController;
    if (controller && controller->mFlags178C == 0 && !gMissionComplete && messageTimeOf(controller) == 0.0f && controller->mOutOfBoundsState == 0) {
        showOutOfBoundsMessage(controller->mPlayerIndex);
        controller->mOutOfBoundsTime = orderGetTime(this) + 2.0f;
        controllerDisableHoldItems(controller);
    }
    return false;
}

bool cOrder::onMessage(cRunOverWarningMessage* msg) {
    if (mpOwner->isKindOf(&cCharacter::sClass)) {
        mpOwner->getCharacterMovementController()->avoidUnit(static_cast<cMovingUnit*>(msg->mSender));
    }
    return true;
}

extern "C" void orderPushActionForOwner(cOrder* order) {
    cAvoidRunOverOrder* action = new cAvoidRunOverOrder(order->mpOwner);
    actionStackPushAction(order->mpActions, action);
}

bool cOrder::onMessage(cUnusedOrderMessageC* msg) {
    return orderReplaceActionsFromMessage(this, msg, 0);
}

bool cOrder::onMessage(cStopAndGuardOrderMessage* msg) {
    return orderReplaceActionsFromMessage(this, msg, 0);
}

// the end-of-mission message: with mVictory (VictoryDance) a unit of that army takes the cVictoryDanceOrderMessage event as its orders, with
// mDefeat (DefeatLament) the cDefeatLamentOrderMessage event; with neither (DeclareVictory) a unit hostile to the army takes cDefeatLamentOrderMessage, any other
// cVictoryDanceOrderMessage; then the weapons of its seats 1-9 get a flag set
bool cOrder::onMessage(cMissionEndMessage* msg) {
    if (!(mpOwner->mFlags2E8 & 1) && !mpOwner->isKindOf(&cCapturePoint::sClass)) {
        bool replaced = false;
        if (msg->mVictory) {
            if (msg->mArmy == mpOwner->getArmy()) {
                cVictoryDanceOrderMessage event;
                orderReplaceActionsFromMessage(this, &event, 1);
                replaced = true;
            }
        } else if (msg->mDefeat) {
            if (msg->mArmy == mpOwner->getArmy()) {
                cDefeatLamentOrderMessage event;
                orderReplaceActionsFromMessage(this, &event, 1);
                replaced = true;
            }
        } else {
            if (armyIsHostile(mpOwner->mArmy, msg->mArmy)) {
                cDefeatLamentOrderMessage event;
                orderReplaceActionsFromMessage(this, &event, 1);
            } else {
                cVictoryDanceOrderMessage event;
                orderReplaceActionsFromMessage(this, &event, 1);
            }
            replaced = true;
        }
        if (replaced) {
            if (mpOwner->getSeats()) {
                for (u32 i = 1; i < 10; i++) {
                    cWeapon* data = mpOwner->getSeats()->getSeat(i)->mpData;
                    if (data) {
                        data->mbFiringBlocked = 1;
                    }
                }
            }
        }
    }
    return true;
}

static inline cUnitGroupSelector* cursorOf(cPlayerController* controller) {
    return reinterpret_cast<cUnitGroupSelector*>(controller->mpCursorState);
}

bool cOrder::tryTransferPlayer(cPlayerController* controller) {
    if (controller->mTransferState) {
        return false;
    }
    if (!canTransferPlayer()) {
        return false;
    }
    if (controllerWantsCursorTransfer(controller)) {
        if (mpOwner->mbTransferReady) {
            u32 target = gNoObject[0];
            if (cursorOf(controller)->getTargetFlag()) {
                cObjectIdRef selected = cursorOf(controller)->getSelectedId();
                target = selected.mValue;
            } else {
                cUnit* found = cursorOf(controller)->queryTarget(&mpOwner->mPosition);
                if (found) {
                    target = found->mId;
                }
            }
            cObjectId id;
            id.mValue = target;
            if (unitTransferPlayerById(mpOwner, &id, 0, 2, 1)) {
                controllerResetTransferTimers(controller);
                return true;
            }
        }
    } else if (controllerWantsAimedTransfer(controller)) {
        if (mpOwner->mbTransferReady) {
            cOrderUnit* object = controller->mpPicked;
            if (controller->interaction().mbCanUseCursor && !object) {
                object = controller->mTimer.mpTarget;
            }
            if (unitTransferPlayer(reinterpret_cast<cNetObject*>(mpOwner), reinterpret_cast<cNetObject*>(object), 0, 1, 1)) {
                controllerResetTransferTimers(controller);
                return true;
            }
        }
    } else {
        mpOwner->mbTransferReady = 1;
    }
    return false;
}

int cOrder::canTransferPlayer() {
    return 1;
}

// the game time
extern "C" f32 orderGetTime(cOrder*) {
    return gGameTime;
}

// the owner's player ignores the script
bool cOrder::ignoresOrders() {
    cPlayerController* controller = mpOwner->mpController;
    if (controller) {
        return controller->mIgnoreScript;
    }
    return false;
}

extern "C" void* actionHeapAlloc(u32 size) {
    void* block = gActionHeap.mHeap.alloc(size);
    if (!block) {
        gActiveLog->print("Action heap: out of memory");
    }
    return block;
}

extern "C" void actionHeapFree(void* block) {
    gActionHeap.mHeap.free(block, 0);
}

// a character calls its weapon's slot 12 and takes a cJumpOrder order with its mRect as the direction, y set to
// 0.05 times a value of its profile
bool cOrder::onMessage(cFallingMessage* msg) {
    if (mpOwner->isKindOf(&cCharacter::sClass)) {
        cActionStack* actions = mpActions;
        cAttachedWeapon* attached = unitSelectWeapon(mpOwner, 1);
        if (attached) {
            attached->stopFiring();
        }
        f32 rect[4];
        const f32* ownerRect = &mpOwner->mRect.x;
        rect[0] = ownerRect[0];
        rect[1] = ownerRect[1];
        rect[2] = ownerRect[2];
        rect[3] = ownerRect[3];
        rect[1] = gJumpHeightScale * mpOwner->getTypeData()->mJumpHeight;
        cOrder* action = new cJumpOrder(mpOwner, rect, false, 0, 0.0f, 0);
        if (action) {
            if (mKind == 5) {
                actionStackStopCurrentOfKind5(actions);
            }
            actionStackPushAction(actions, action);
        }
    }
    return true;
}

// a submarine (base flag bit 0) that is submerged (mSubmerged over 0.9) surfaces when the message asks it (mDive 0) and allows
// it; one that is not dives when asked (mDive 1) and allows it
bool cOrder::onMessage(cSubmarineDiveMessage* msg) {
    cWaterVehicle* submarine = static_cast<cWaterVehicle*>(static_cast<cReflect*>(mpOwner));
    if (submarine->mBase->mWaterVehicleFlags & 1) {
        cOrder* order = 0;
        if (submarine->mSubmerged > 0.9f) {
            if (msg->mDive == 0 && waterVehicleCanSurface(submarine)) {
                order = new cSubmarineDiveOrder(mpOwner, 0);
            }
        } else if (msg->mDive == 1 && waterVehicleCanDive(submarine)) {
            order = new cSubmarineDiveOrder(mpOwner, 1);
        }
        if (order) {
            if (mpOwner->mOrderLink.getLinkKind()) {
                mpOwner->mOrderLink.disband();
            }
            actionStackPushAction(mpActions, order);
        }
    }
    return true;
}

// a rolling air vehicle that no player drives
bool cOrder::onMessage(cProjectileDodgeEvent* __restrict msg) {
    if (msg->mKind == 0) {
        if (mpOwner->isKindOf(&cAirVehicle::sClass)) {
            cOrderUnit* vehicle = mpOwner;
            if (!gGame.mIsNetworkGame || !vehicle->mRemote) {
                if (!vehicle->mpController) {
                    airVehicleStartRandomRoll(reinterpret_cast<cAirVehicle*>(vehicle));
                }
            }
        }
    }
    return true;
}

void cUnitMsgQueueVisitor::visit(void* part) {
    cOrderUnit* unit = static_cast<cOrderUnit*>(part);
    if (unitQueryBottomAction(unit)) {
        mpNext->visitItem(unit->mMessages);
    }
}

void cEnemyNotificationMessage::dispatch(void* queue) {
    msgQueueDispatch(queue, this, getEventTypeId(gEnemyNotificationMessageTypeIdGuard, gEnemyNotificationMessageTypeId));
}

sActionData* cOrder::getActionData() const {
    return 0;
}

void* cOrder::getClassId() {
    return &gOrderMsgClassId;
}

int cOrder::allowsFollowerUpdate() {
    return 1;
}

bool cOrder::isLinkable() {
    return true;
}

void cOrder::requestJump(const sVector4*) {
}

void cOrder::setCoverValue(int) {
}

f32 cOrder::getPriority() {
    return 0.0f;
}

int cOrder::getLinkGroup() {
    return 1;
}

int cOrder::getMarkerState() const {
    return 0;
}

int cOrder::isFollowingWaypoints() {
    return 0;
}

int cOrder::allowsPassingAttacks() {
    return 0;
}

bool cOrder::isPlayerCommanded() {
    return false;
}

void cOrder::onTargetSwapped(cReflect*, cReflect*, bool) {
}

// The Action Heap, the base's handler list and the 42 nodes of its handlers

sLuaHeap gActionHeap;
cMsgClassId gOrderMsgClassId(&gMsgQueueMsgClassId);
static cMsgNode<cOrder, cFallingMessage> sFallingMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cIncomingProjectileMessage> sIncomingProjectileMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cDamagedMessage> sDamagedMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cPushMessage> sPushMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cUnusedUnitEvent> sUnusedUnitEventNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, const cAttackTargetOrderMessage> sAttackTargetOrderMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cEnemyNotificationMessage> sEnemyNotificationMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cPassengerEnteredMessage> sPassengerEnteredMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cPassengerLeftMessage> sPassengerLeftMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cControlTransferMessage> sControlTransferMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cBoardRequestMessage> sBoardRequestMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cObjectInReachMessage> sObjectInReachMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cLandOrderMessage> sLandOrderMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cBeachOrderMessage> sBeachOrderMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cAerialManoeuvreOrderMessage> sAerialManoeuvreOrderMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cUnitRevivedMessage> sUnitRevivedMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cSteepSlopeMessage> sSteepSlopeMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cMoveFailedMessage> sMoveFailedMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cPlacedOnGroundMessage> sPlacedOnGroundMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cEnterCapturePointOrderMessage> sEnterCapturePointOrderMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cDrowningMessage> sDrowningMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cOutOfBoundsMessage> sOutOfBoundsMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cRunOverWarningMessage> sRunOverWarningMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cUnusedOrderMessageC> sUnusedOrderMessageCNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cStopAndGuardOrderMessage> sStopAndGuardOrderMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cMissionEndMessage> sMissionEndMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cSubmarineDiveMessage> sSubmarineDiveMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cProjectileDodgeEvent> sProjectileDodgeEventNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cFollowObjectOrderMessage> sFollowObjectOrderMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cGoToAreaOrderMessage> sGoToAreaOrderMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cFollowWaypointOrderMessage> sFollowWaypointOrderMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cEnterVehicleOrderMessage> sEnterVehicleOrderMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cUnusedOrderMessageA> sUnusedOrderMessageANode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cUnloadPassengersOrderMessage> sUnloadPassengersOrderMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cUnusedOrderMessageB> sUnusedOrderMessageBNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cGuardPositionOrderMessage> sGuardPositionOrderMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cWaitOrderMessage> sWaitOrderMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cVictoryDanceOrderMessage> sVictoryDanceOrderMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cBraceOrderMessage> sBraceOrderMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cCowerOrderMessage> sCowerOrderMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cIdleOrderMessage> sIdleOrderMessageNode(gOrderMsgClassId, &cOrder::onMessage);
static cMsgNode<cOrder, cFollowLeaderOrderMessage> sFollowLeaderOrderMessageNode(gOrderMsgClassId, &cOrder::onMessage);
