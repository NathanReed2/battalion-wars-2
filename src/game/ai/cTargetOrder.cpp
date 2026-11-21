// The target order base cTargetOrder: its constructor, target search and range checks.
#include "game/net/cAttackOrder.h"
#include "game/net/cMoveFailedMessage.h"
#include "game/net/cAttachedWeapon.h"
#include "game/net/cAttackTargetOrderMessage.h"
#include "game/net/cPlayerController.h"
#include "game/net/cMsgNode.h"
#include "game/net/cMsgQueue.h"
#include "game/net/event_ids.h"
#include "game/net/cPlayerJumpOrder.h"
#include "game/cWeaponTable.h"
#include "game/cUnit.h"
#include "game/cBuilding.h"
#include "game/cWaterVehicle.h"
#include "game/cSurfaceVehicle.h"
#include "game/cAnimatedModel.h"
#include "game/cMovementController.h"
#include "game/cCharacterMovementController.h"
#include "game/sControlOrder.h"
#include "game/sActionData.h"
#include "game/net/cActionStack.h"
#include "game/cDodgeOrder.h"
#include "game/cCharacter.h"
#include "game/cObject.h"
#include "game/cLevelSettings.h"
#include "game/cWorldObject.h"
#include "game/cCapturePoint.h"
#include "game/cUnitCarrier.h"
#include "game/cAirVehicle.h"
#include "game/cUnitBase.h"
#include "game/sUnitScanQuery.h"
#include "game/net/cFollowObjectOrder.h"
#include "game/net/cNetObject.h"
#include "game/net/cUseCoverOrder.h"
#include "game/cDestroyableObject.h"
#include "game/sSegment.h"
#include "game/cWorld.h"
#include "game/net/cSaveData.h"
#include "game/findObject.h"
#include "game/fastSqrt.h"
#include "game/camera_fade_calls.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/sPlainVec4.h"
#include "game/cUnitObjectTable.h"
#include "game/net/cOrder.h"
#include "game/pathSearchKeys.h"
#include "game/cWorldQuadtree.h"
#include "game/cPlayerSettings.h"

#define NET_OBJECT(unit) static_cast<cNetObject*>(static_cast<cReflect*>(unit))

// functions of units not written yet
extern "C" {
cWeaponTable* unitGetWeapons(cOrderUnit* unit);
int objectTableAddForTenSeconds(void* table, cReflect* object, u32 flags);              // adds the object to the list for ten seconds
void* unitGetMovement(cOrderUnit* unit);
cWorldObject* unitFindCoverAgainst(cUnit* unit, const sVector4* position);   // an object
sControlOrder* moveGetCurrentOrder(cMovementController* controller);
}

extern const f32 gCapturePointReachDistSq[2];                                               // compares the squared distance to a capture point with it

// the type id of the message class cMoveFailedMessage (the statics live with the sender)
extern s8 gMoveFailedMessageTypeIdGuard;
extern s32 gMoveFailedMessageTypeId;

template <class M> s32 msgTypeId();
template <> inline s32 msgTypeId<cMoveFailedMessage>() { return getEventTypeId(gMoveFailedMessageTypeIdGuard, gMoveFailedMessageTypeId); }

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

inline cTargetOrder::~cTargetOrder() {}

static inline bool isLive(cReflect* object) {
    bool live = false;
    if (object) {
        if (objectIsLive(reinterpret_cast<cObject*>(object))) {
            live = true;
        }
    }
    return live;
}

// the reference's object is there and live
static inline bool hasLiveObject(const sTargetRef& target) {
    bool live = false;
    if (target.mpObject) {
        if (objectIsLive(reinterpret_cast<cObject*>(target.mpObject))) {
            live = true;
        }
    }
    return live;
}

// the phase of the order ends after the delay
static inline void setPhaseEnd(cTargetOrder* order, f32 delay) {
    order->mfPhaseEnd = delay + orderGetTime(order);
}

// the order has a second target: a radius or an object
enum eSecondTarget { SECOND_TARGET_NONE, SECOND_TARGET_SET };
static inline eSecondTarget hasSecondTarget(const cTargetOrder* order) {
    eSecondTarget has = SECOND_TARGET_SET;
    if (!(order->mTarget50.mReachRadius > 0.0f) && !order->mTarget50.mpObject) {
        has = SECOND_TARGET_NONE;
    }
    return has;
}

static inline cOrderUnit* asUnit(cReflect* object) {
    return static_cast<cOrderUnit*>(object);
}

// the weapons aim at the target
static inline void aimWeapons(cOrderUnit* owner, cReflect* target, bool flag1C) {
    cWeaponTable* weapons = unitGetWeapons(owner);
    weapons->mpTarget = target;
    weapons->mbAnyTargetClass = flag1C;
}

// the weapon block of the owner answers for the target
static inline int weaponReaches(const cTargetOrder* order, cReflect* target) {
    cWeaponTable* weapons = unitGetWeapons(order->mpOwner);
    return weaponTableCanWeaponHitTarget(unitGetWeapons(order->mpOwner), weapons->mpWeapon, target);
}

// the xyz dot by pointer
static inline f32 dotOf(const sVector4* a, const sVector4* b) {
    return psDot3(a, b);
}

static inline f32 dotXYZ(const sVector4& a, const sVector4& b) {
    return dotOf(&a, &b);
}

static inline void addInto(sVector4* destination, const sVector4* addend) {
    psAddVec3(destination, destination, addend);
}

static inline void addXyz(sVector4& destination, const sVector4& addend) {
    addInto(&destination, &addend);
}

cTargetOrder::cTargetOrder(cOrderUnit* owner, int kind, cReflect* target) : cOrder(owner, kind, 0) {
    targetRefInit(&mTarget50);
    mbRetargeted = 0;
    mpCapturePoint = 0;
    mbCommanded = 0;
    mbGuardResponse = 0;
    mCarrier = 0;
    mpCommander = 0;
    mFutileTime = 0.0f;
    psCopyVec4(&mTargetStartPosition, &asUnit(target)->mPosition);
    if (target->isKindOf(&cCapturePoint::sClass)) {
        mpCapturePoint = static_cast<cCapturePoint*>(target);
    }
    if (target != owner) {
        if (target->isKindOf(&cUnitCarrier::sClass)) {
            if (asUnit(target)->isEmpty()) {
                mCarrier = 1;
            }
        }
        cAttachedWeapon* weapon = unitSelectWeapon(mpOwner, 1);
        unitGetWeapons(mpOwner)->mpWeapon = weapon;
        weapon = unitSelectWeapon(mpOwner, 1);
        cReflect* found = chooseTarget(0, target, weapon, 2);
        if (found) {
            targetRefSetObject(&mTarget, found, 0.0f, &gOrigin);
            int ground = mKind == 0 || mKind == 3;
            cWeaponTable* weapons = unitGetWeapons(mpOwner);
            weapons->mpTarget = found;
            weapons->mbAnyTargetClass = !ground;
        }
    } else {
        targetRefClear(&mTarget);
    }
    setPhaseEnd(this, 0.0f);
}

// the weapons forget their target
static inline void clearTarget(cWeaponTable* weapons) {
    weapons->mTargetBits = 0;
    weapons->mbAnyTargetClass = 0;
}

void cTargetOrder::onReplaced() {
    if (unitGetWeapons(mpOwner)) {
        clearTarget(unitGetWeapons(mpOwner));
    }
}

// the target the order uses: the one given if it is usable, else one the unit's weapons find (search != 0)
cReflect* cTargetOrder::chooseTarget(int search, cReflect* target, cAttachedWeapon* weapon, int mode) {
    cOrderUnit* found = 0;
    if (target && mode != 2) {
        if (!objectIsLive(reinterpret_cast<cObject*>(target)) || unitArmiesAreEqualOrArmy5(mpOwner, asUnit(target), 0)) {
            target = 0;
        }
    }
    if (target && mode) {
        objectTableAddForTenSeconds(unitGetObjectTable(mpOwner), target, 1);
        return target;
    }
    if (search) {
        sActionData* action = actionStackGetActionData(mpActions);
        if (weapon) {
            found = weaponTableFindBestTarget(unitGetWeapons(mpOwner), unitGetObjectTable(mpOwner), action, &weapon, &mTarget50, mode != 0, 1, reinterpret_cast<const sPlainVec4&>(mTargetStartPosition));
        } else {
            found = weaponTableFindBestTarget(unitGetWeapons(mpOwner), unitGetObjectTable(mpOwner), action, &weapon, &mTarget50, mode != 0, 1, reinterpret_cast<const sPlainVec4&>(mTargetStartPosition));
            if (weapon) {
                unitGetWeapons(mpOwner)->mpWeapon = weapon;
            }
        }
    }
    if (found && target != found) {
        mbRetargeted = 1;
        target = found;
        if (mpOwner->isKindOf(&cAirVehicle::sClass)) {
            if (mpBelow) {
                if (mpBelow->getOrderType() == 4) {
                    static_cast<cTargetOrder*>(mpBelow)->mbRetargeted = 1;
                }
            }
        }
        mFutileTime = 0.0f;
    }
    return target;
}

void cTargetOrder::filterTargetsByRange(sUnitScanQuery* query, cOrderUnit** target, cAttachedWeapon* weapon) {
    f32 reach = 0.0f;
    if (weapon) {
        reach = weapon->mpInfo->mMaxRange;
    }
    f32 range = reach + mTarget50.mReachRadius;
    f32 rangeSq = range * range;
    if (target) {
        cOrderUnit* unit = *target;
        if (unit) {
            sVector4 toUnit = psSub3Pairs(*targetRefGetPosition(&mTarget50), unit->mPosition);
            if (lengthSqXZ(toUnit) > rangeSq) {
                *target = 0;
            }
        }
    }
    int i = 0;
    while (i < query->mCountA) {
        cOrderUnit* unit = asUnit(reinterpret_cast<cReflect*>(query->mpListA[i]));
        sVector4 toUnit = psSub3Pairs(*targetRefGetPosition(&mTarget50), unit->mPosition);
        if (lengthSqXZ(toUnit) <= rangeSq) {
            i++;
        } else {
            int last = query->mCountA - 1;
            if (i == last) {
                query->mpListA[i] = 0;
            } else {
                query->mpListA[i] = query->mpListA[last];
                query->mpListA[last] = 0;
            }
            query->mCountA = last;
        }
    }
}

bool cTargetOrder::refreshTarget(void*, cAttachedWeapon* weapon) {
    cOrderUnit* target = asUnit(mTarget.mpObject);
    if (target && (target->mFlags2E8 & 3) == 1) {
        if (mKind == 0 || mKind == 3) {
            targetRefClear(&mTarget);
            target = 0;
        } else {
            cObjectId id;
            id.mValue = target->mContainerId;
            cObjectHeader* header = cReflectionManager::get().findObject(id);
            cReflect* carrier;
            if (header) {
                carrier = static_cast<cReflect*>(header);
            } else {
                carrier = 0;
            }
            targetRefSetObjectKeepRadius(&mTarget, carrier);
            int ground = mKind == 0 || mKind == 3;
            cWeaponTable* weapons = unitGetWeapons(mpOwner);
            weapons->mpTarget = carrier;
            weapons->mbAnyTargetClass = !ground;
        }
    }
    if (target && !mCarrier) {
        if (target->isKindOf(&cUnitCarrier::sClass)) {
            if (!target->isKindOf(&cCapturePoint::sClass)) {
                if (target->isEmpty()) {
                    targetRefClear(&mTarget);
                    target = 0;
                }
            }
        }
    }
    if (target && target->getGroupType() == 8) {
        if (mpOwner->getGroupType() != 7 && mpOwner->getGroupType() != 8 && reinterpret_cast<cWaterVehicle*>(target)->mSubmerged > 0.9f) {
            bool near = false;
            if (mpCommander) {
                if (objectIsLive(reinterpret_cast<cObject*>(mpCommander))) {
                    if (mpCommander->getGroupType() == 7 || mpCommander->getGroupType() == 8) {
                        sVector4 toUnit = psSub3Pairs(mpCommander->mPosition, target->mPosition);
                        f32 distanceSq = lengthSqXZ(toUnit);
                        if (distanceSq < mpCommander->getInfo()->mSightRange * mpCommander->getInfo()->mSightRange) {
                            near = true;
                        }
                    }
                }
            }
            if (!near) {
                targetRefClear(&mTarget);
                target = 0;
            }
        }
    }
    bool expired = mfPhaseEnd <= orderGetTime(this);
    if (expired || !isLive(mTarget.mpObject) || (target && !target->State)) {
        f32 duration = mpOwner->getRetargetTime();
        mfPhaseEnd = duration + orderGetTime(this);
        bool wide = true;
        if (mKind == 0 || mKind == 3) {
            wide = false;
        }
        if (target) {
            if (target->isKindOf(&cCapturePoint::sClass)) {
                wide = false;
            }
        }
        cOrderUnit* picked = static_cast<cOrderUnit*>(chooseTarget(1, target, weapon, wide));
        if (picked && objectIsLive(reinterpret_cast<cObject*>(picked)) && picked->State) {
            if (mTarget.mSet) {
                targetRefSetObjectKeepRadius(&mTarget, picked);
                cWeaponTable* weapons = unitGetWeapons(mpOwner);
                weapons->mpTarget = picked;
                weapons->mbAnyTargetClass = wide != 0;
            } else {
                targetRefSetObject(&mTarget, picked, 0.0f, &gOrigin);
                cWeaponTable* weapons = unitGetWeapons(mpOwner);
                weapons->mpTarget = picked;
                weapons->mbAnyTargetClass = wide != 0;
            }
        } else {
            targetRefClear(&mTarget);
        }
        return hasLiveObject(mTarget);
    }
    return false;
}

extern "C" int targetOrderCanWeaponHitTarget(cTargetOrder* order, cAttachedWeapon* weapon) {
    return order->mpOwner->canWeaponHitTarget(weapon, static_cast<cOrderUnit*>(order->mTarget.mpObject), 0, 0);
}

// how the order stands to its target (mFlags: 0 out of reach, 1 in reach of the weapon's longer range, 2 in firing range,
// 4 the second target out of reach)
f32 cTargetOrder::updateRangeState(cAttachedWeapon* weapon, const sVector4* position, f32 extra) {
    if (mTarget.mpObject && mTarget.mpObject->isKindOf(&cCapturePoint::sClass)) {
        sVector4 toOwner = psSub3Pairs(mpOwner->mPosition, *targetRefGetPosition(&mTarget));
        if (lengthSqXZ(toOwner) > gCapturePointReachDistSq[0]) {
            mFlags = 0;
        } else {
            mFlags = 2;
        }
        return 0.0f;
    }
    if (hasSecondTarget(this)) {
        if (mTarget50.mpObject) {
            if (!isLive(mTarget50.mpObject)) {
                targetRefSetPositionToObject(&mTarget50);
            }
        }
        cOrderUnit* owner = mpOwner;
        sVector4 toSecond = psSub3Pairs(*targetRefGetPosition(&mTarget50), owner->mPosition);
        f32 secondRadius = mTarget50.mReachRadius;
        f32 radius = 2.0f + secondRadius;
        if (lengthSqXZ(toSecond) > radius * radius) {
            mFlags = 4;
            return 0.9f * secondRadius;
        }
    }
    if (!weapon) {
        mFlags = 0;
        return 10.0f;
    }
    sVector4 toOwner = psSub3Pairs(mpOwner->mPosition, *position);
    sWeaponInfo* info = weapon->mpInfo;
    f32 distanceSq = lengthSqXZ(toOwner);
    f32 sq58 = (info->mMaxRange + extra) * (info->mMaxRange + extra);
    f32 sq5C = (info->mOptimumRange + extra) * (info->mOptimumRange + extra);
    bool in58 = distanceSq < sq58;
    bool in5C = distanceSq < sq5C;
    if (in58) {
        bool beyond = false;
        if (hasSecondTarget(this)) {
            sVector4 toPosition = psSub3Pairs(*targetRefGetPosition(&mTarget50), *position);
            f32 distance = squareRoot(lengthSqXZ(toPosition));
            f32 reach = mTarget50.mReachRadius;
            if (distance - info->mOptimumRange > reach) {
                beyond = true;
            }
        }
        if ((in5C || beyond) && targetOrderCanWeaponHitTarget(this, weapon)) {
            mFlags = 2;
        } else {
            mFlags = 1;
        }
    } else {
        mFlags = 0;
    }
    return 0.0f;
}

int cTargetOrder::getMarkerState() const {
    if (!mpBelow) {
        return 9;
    }
    int result = 0;
    if (mbGuardResponse == 1) {
        result = 9;
    }
    return result;
}

extern "C" void orderSetSecondTarget(cTargetOrder* order, cReflect* target, f32 radius) {
    targetRefSetObject(&order->mTarget50, target, radius, &gOrigin);
}

void cTargetOrder::onTargetSwapped(cReflect*, cReflect*, bool set) {
    if (mbCommanded) {
        mbCommanded = set;
    }
}

// the owner set again after the default event
// the order as a message to the receiver
int cTargetOrder::sendOrderTo(cWorldObject* receiver) const {
    cReflect* target = mTarget.mpObject;
    cAttackTargetOrderMessage order;
    order.mpOwner = 0;
    order.mFlag11 = (mKind == 4);
    order.mpTarget = static_cast<cOrderUnit*>(target);
    if (mbCommanded) {
        cPlayerController* player = unitFindLocalPlayer(mpOwner);
        if (player) {
            order.mpOwner = reinterpret_cast<cOrderOwner*>(player->mpOwnUnit);
        }
    }
    msgQueueDispatch(&static_cast<cMsgQueue&>(*receiver), &order, getEventTypeId(gAttackTargetOrderMessageTypeIdGuard, gAttackTargetOrderMessageTypeId));
    return 1;
}

// an inline read of the kind is evaluated with the calls, before getFollowDistance (a plain member read comes after it)
static inline int orderKind(const cTargetOrder* order) { return order->mKind; }

// ends the order (the argument is the reason, only logged); the unit goes on with a follow order of the local player's unit
bool cTargetOrder::endWithReason(const char*) {
    cFollowObjectOrder* follow = 0;
    if (mbCommanded == 1 && mbGuardResponse == 0 && !gSaveData.mOptions.mBits.mbNoAutoFollow) {
        cPlayerController* player = unitFindLocalPlayer(mpOwner);
        if (player) {
            cOrderUnit* unit = player->mpOwnUnit;
            if (unit) {
                follow = new cFollowObjectOrder(mpOwner, orderKind(this), unit, mpOwner->getFollowDistance());
            }
        }
    }
    clearTarget(unitGetWeapons(mpOwner));
    actionStackStopCurrent(mpActions);
    if (follow) {
        actionStackPushAction(mpActions, follow);
    }
    return false;
}

