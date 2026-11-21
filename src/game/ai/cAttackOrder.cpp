// The attack order cAttackOrder (an attack on an object with a second target), its update and the static
// initialiser that registers its one message handler, and the helpers that take a cover object, find a spot beside the
// object towards the target, and test for a clear line to a spot. cTargetOrder is game/ai/cTargetOrder.cpp.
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
#include "game/net/cTargetOrder.h"
#include "game/pathSearchKeys.h"
#include "game/cWorldQuadtree.h"
#include "game/net/cGameLoop.h"
#include "game/cCubicCurve.h"

#define NET_OBJECT(unit) static_cast<cNetObject*>(static_cast<cReflect*>(unit))

// functions of units not written yet
extern "C" {
cWeaponTable* unitGetWeapons(cOrderUnit* unit);
void* unitGetMovement(cOrderUnit* unit);
int unitIsTargetableBy(cOrderUnit* target, int flag, cOrderUnit* owner, cOrderUnit* other);
cWorldObject* unitFindCoverAgainst(cUnit* unit, const sVector4* position);   // an object
int weaponIsBulletBallistic(cAttachedWeapon* weapon);
int weaponIsEffectiveAgainstTarget(cAttachedWeapon* attached, cReflect* object);
int unitIsSwimming(void* block);
void unitStopMovement(void* block, int value);
cMovementController* unitGetMoveController(void* block);                                 // the block's movement controller
sControlOrder* moveGetCurrentOrder(cMovementController* controller);
u32 unitGetAllegianceKinds(cOrderUnit* unit, int flag);
int moveIsObjectPickable(cMovementController* controller);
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

cAttackOrder::cAttackOrder(cOrderUnit* owner, int kind, cReflect* target, const sVector4* aim) : cTargetOrder(owner, kind, target) {
    mCoverBits = 0;
    mbAimPositionSet = 0;
    mbCoverReached = 0;
    mbFlankingCover = 0;
    mLastReachTime = orderGetTime(this);
    orderSelectWeapon(this);
    cReflect* found = chooseTarget(0, target, 0, 2);
    if (found) {
        targetRefSetObject(&mTarget, found, 0.0f, &gOrigin);
        int ground = mKind == 0 || mKind == 3;
        cWeaponTable* weapons = unitGetWeapons(mpOwner);
        weapons->mpTarget = found;
        weapons->mbAnyTargetClass = !ground;
    }
    setPhaseEnd(this, 0.0f);
    f32 now = gGameTime;
    mNextCoverTime = 0.25f + now;
    if (aim) {
        psCopyVec4(&mAimPosition, aim);
        mbAimPositionSet = 1;
    }
    unitGetWeapons(owner);  // result unused
}

cAttackOrder::~cAttackOrder() {}

// the weapon the order fires with
extern "C" void orderSelectWeapon(cTargetOrder* order) {
    if (order->mpOwner->isKindOf(&cCharacter::sClass)) {
        cAttachedWeapon* weapon = unitSelectWeapon(order->mpOwner, 1);
        unitGetWeapons(order->mpOwner)->mpWeapon = weapon;
    } else {
        cReflect* target = order->mTarget.mpObject;
        if (target) {
            cAttachedWeapon* weapon = weaponTableSelectWeaponForTarget(unitGetWeapons(order->mpOwner), target);
            unitGetWeapons(order->mpOwner)->mpWeapon = weapon;
            if (!unitGetWeapons(order->mpOwner)->mpWeapon) {
                weapon = unitSelectWeapon(order->mpOwner, 1);
                unitGetWeapons(order->mpOwner)->mpWeapon = weapon;
            }
        }
    }
}

bool cAttackOrder::onMessage(cMoveFailedMessage*) {
    if (mKind != 5 && (u16)mFlags <= 2) {
        cOrderUnit* target = static_cast<cOrderUnit*>(mTarget.mpObject);
        cWeaponTable* weapons = unitGetWeapons(mpOwner);
        if (!mpOwner->canWeaponHitTarget(weapons->mpWeapon, target, 0, 0)) {
            endWithReason("Path Failed, no LOS");
        }
    }
    return false;
}

// the update: keeps the target and the unit's way to it, one state per mFlags (0 / 1 closing in, 2 firing, 4 outside the
// second target's area, 5 after backing off); aim is the position the unit's controller moves to
bool cAttackOrder::update(f32 deltaTime) {
    cOrderUnit* unit;
    cReflect* previous = mTarget.mpObject;
    cReflect* target;
    cReflect* object;
    cReflect* reached;
    refreshTarget(unitGetObjectTable(mpOwner), 0);
    if (mbFlankingCover == 1 && previous != mTarget.mpObject) {
        mbFlankingCover = 0;
        mbAimPositionSet = 0;
    }
    if (!isLive(mTarget.mpObject) && mpCapturePoint) {
        if (lengthSqXZ(psSub3Pairs(mpOwner->mPosition, mpCapturePoint->mPosition)) > gCapturePointReachDistSq[0]) {
            targetRefSetObject(&mTarget, mpCapturePoint, 0.0f, &gOrigin);
            aimWeapons(mpOwner, mpCapturePoint, true);
            mbRetargeted = 0;
        }
    }
    if (!isLive(mTarget.mpObject)) {
        return endWithReason("Target Dead");
    }
    if (mTarget.mpObject && mTarget.mpObject->isKindOf(&cUnit::sClass)) {
        cOrderUnit* unit = asUnit(mTarget.mpObject);
        int allowed = 0;
        u8 listed = mKind == 1 || mKind == 2 || mKind == 4;
        if (listed == 1 && mbRetargeted == 0) {
            allowed = 1;
        }
        if (!unitIsTargetableBy(unit, allowed, mpOwner, unit)) {
            return endWithReason("Target Invalid");
        }
        if (mpOwner->isKindOf(&cCharacter::sClass)) {
            if (unitSelectWeapon(mpOwner, 1)) {
                if (!weaponIsBulletBallistic(unitSelectWeapon(mpOwner, 1))) {
                    cWorldObject* blocker = unitFindCoverAgainst(reinterpret_cast<cUnit*>(unit), &mpOwner->mPosition);
                    if (blocker) {
                        if (!mbAimPositionSet) {
                            sVector4 spot;
                            if (orderFindSpotBesideObject(this, blocker, targetRefGetPosition(&mTarget), &spot)) {
                                mbFlankingCover = 1;
                                mbAimPositionSet = 1;
                                psCopyVec4(&mAimPosition, &spot);
                                mpOwner->queueVoice(0x2B);
                            }
                        }
                    } else if (mbFlankingCover == 1) {
                        int state = unit->getActionState();
                        if (state != 0xC && state != 0xD) {
                            mbAimPositionSet = 0;
                            mbFlankingCover = 0;
                        }
                    }
                }
            }
        }
    }
    sActionData* action = actionStackGetActionData(mpActions);
    sVector4 aim = *targetRefGetPosition(&mTarget);
    f32 stopRange = 0.0f;
    if (unitGetMoveController(unitGetMovement(mpOwner))) {
        if (unitIsSwimming(unitGetMovement(mpOwner))) {
            mFlags = 0;
        } else {
            u8 waterVehicle = 0;                // a water vehicle whose weapon lacks flag 0x2000
            if (mpOwner->isKindOf(&cWaterVehicle::sClass)) {
                if (unitGetWeapons(mpOwner)->mpWeapon) {
                    if (!(unitGetWeapons(mpOwner)->mpWeapon->mpInfo->mpBulletType->mFlags84 & 0x2000)) {
                        waterVehicle = 1;
                    }
                }
            }
            if (waterVehicle == 0 && (mpOwner->getInfo()->mInvisType != -1 ? 1 : 0) && !mpOwner->mbInvisible) {
                f32 distanceSq = lengthSqXZ(psSub3Pairs(mpOwner->mPosition, *targetRefGetPosition(&mTarget)));
                f32 limit = mpOwner->getInfo()->mAttackInvisDistance;
                if (mpOwner->mAttackers.mCount != 0 || distanceSq < limit * limit) {
                    if (mpOwner->goInvisible()) {
                        return false;
                    }
                }
            } else if (waterVehicle == 1 && mpOwner->mbInvisible && mpOwner->goVisible()) {
                return false;
            }
            if (mbAimPositionSet) {
                psCopyVec4(&aim, &mAimPosition);
                stopRange = mTarget.mReachRadius;
                f32 aimDistanceSq = lengthSqXZ(psSub3Pairs(mpOwner->mPosition, aim));
                f32 targetDistanceSq = lengthSqXZ(psSub3Pairs(mpOwner->mPosition, *targetRefGetPosition(&mTarget)));
                f32 range = unitGetWeapons(mpOwner)->mpWeapon->mpInfo->mMaxRange;
                bool inRange = targetDistanceSq < range * range;
                cOrderUnit* owner = mpOwner;
                f32 dot = dotXYZ(psSub3Pairs(aim, owner->mPosition), psSub3Pairs(*targetRefGetPosition(&mTarget), owner->mPosition));
                if (mbFlankingCover == 1) {
                    if (aimDistanceSq < stopRange * stopRange) {
                        mbAimPositionSet = 0;
                        mbFlankingCover = 0;
                    } else {
                        mFlags = 0;
                    }
                } else {
                    if (aimDistanceSq < stopRange * stopRange || (!inRange && dot < 0.0f)) {
                        return endWithReason("Gone Past Target");
                    }
                    if (inRange) {
                        mFlags = 1;
                        sVector4 spot = *targetRefGetPosition(&mTarget);
                        cMovementController* controller = unitGetMoveController(unitGetMovement(mpOwner));
                        psCopyVec4(&controller->mGoal.mFacePosition, &spot);
                        controller->mGoal.mbFacePending = 1;
                    } else {
                        mFlags = 0;
                    }
                }
            } else {
                psCopyVec4(&aim, targetRefGetPosition(&mTarget));
                f32 targetSize = 0.0f;
                if (mTarget.mpObject) {
                    targetSize = boundsComputeXZHalfDiagonalScaled(reinterpret_cast<const sBounds*>(&asUnit(mTarget.mpObject)->getModel()->mpResource->mMin));
                }
                s16 state;
                cAttachedWeapon* weapon;
                weapon = unitGetWeapons(mpOwner)->mpWeapon;
                state = mFlags;
                if (state != 5) {
                    stopRange = updateRangeState(weapon, &aim, targetSize);
                }
                if (state == 4) {
                    if ((u16)(int)mFlags <= 1) {  // the phase read as an int, then its low half
                        mFlags = 5;
                    }
                }
                if (hasSecondTarget(this)) {
                    f32 distanceSq = lengthSqXZ(psSub3Pairs(*targetRefGetPosition(&mTarget50), aim));
                    f32 limit = mTarget50.mReachRadius;
                    if (weapon) {
                        limit += weapon->mpInfo->mMaxRange;
                    }
                    if (distanceSq > limit * limit) {
                        return endWithReason("Target gone beyond defensive range");
                    }
                } else if (mbRetargeted == 1) {
                    f32 distanceSq = lengthSqXZ(psSub3Pairs(mTargetStartPosition, aim));
                    f32 limit = mpOwner->getInfo()->mRetargetRange;
                    if (weapon) {
                        limit += weapon->mpInfo->mMaxRange;
                    }
                    if (distanceSq > limit * limit) {
                        targetRefClear(&mTarget);
                        return false;
                    }
                }
            }
        }
    } else {
        psCopyVec4(&aim, targetRefGetPosition(&mTarget));
        mFlags = 2;
    }
    int moving = 0;
    cReflect* chased;
    sWeaponInfo* info;
    int avoid = 0;
    if (mFlags != 4) {
        mLastReachTime = orderGetTime(this);
    }
    switch (mFlags) {
    case 5:
        moving = 0;
        if (targetOrderCanWeaponHitTarget(this, unitGetWeapons(mpOwner)->mpWeapon)) {
            mFlags = 2;
            return false;
        }
        break;
    case 4: {
        moving = 1;
        psCopyVec4(&aim, targetRefGetPosition(&mTarget50));
        object = mTarget.mpObject;
        if (!weaponReaches(this, object)) {
            if (orderGetTime(this) - mLastReachTime > 5.0f) {
                return endWithReason("Out of defensive area, and lost LOS to target");
            }
        } else {
            mLastReachTime = orderGetTime(this);
        }
        break;
    }
    case 0:
    case 1: {
        sControlOrder* order = moveGetCurrentOrder(mpOwner->getMoveController());
        if (order && order->mbShortened) {
            sOrderPath* path = &order->mPath;
            int count = path->mCount;
            sPathItem* last;
            if (count == 0) {
                last = 0;
            } else {
                last = &path->mItems[count - 1];
            }
            sVector4 point;
            pathItemGetPosition(last, &point, 0);
            cAnimatedModel* firstModel = mpOwner->getModel();
            cAnimatedModel* secondModel = mpOwner->getModel();
            f32 nearSq = (8.0f + secondModel->mBoundingRadius) * (8.0f + firstModel->mBoundingRadius);
            if (lengthSqXZ(psSub3Pairs(point, mpOwner->mPosition)) < nearSq) {
                f32 distanceSq = lengthSqXZ(psSub3Pairs(point, *targetRefGetPosition(&mTarget)));
                info = unitGetWeapons(mpOwner)->mpWeapon->mpInfo;
                f32 range = unitGetWeapons(mpOwner)->mpWeapon->mpInfo->mMaxRange;
                f32 rangeSq = range * info->mMaxRange;
                if (distanceSq > rangeSq || (mTarget.mpObject && mTarget.mpObject->isKindOf(&cCapturePoint::sClass))) {
                    mFutileTime += deltaTime;
                    if (mFutileTime > 2.0f) {
                        mpOwner->queueVoice(0x2C);
                        return endWithReason("Cannot reach target, aborting.");
                    }
                }
            }
        }
        moving = 1;
        break;
    }
    case 2: {
        unit = 0;
        if (mTarget.mpObject) {
            if (mTarget.mpObject->isKindOf(&cUnit::sClass)) {
                unit = asUnit(mTarget.mpObject);
            }
        }
        if (unit) {
            if (unit->isKindOf(&cCapturePoint::sClass)) {
                targetRefClear(&mTarget);
                return false;
            }
            cAttachedWeapon* attached = unitGetWeapons(mpOwner)->mpWeapon;
            cAttachedWeapon* primary = unitSelectWeapon(mpOwner, 1);
            if (!hasSecondTarget(this)) {
                if (!weaponIsEffectiveAgainstTarget(attached, unit) || (attached != primary && !weaponIsEffectiveAgainstTarget(primary, unit))) {
                    mFutileTime += deltaTime;
                    if (mFutileTime > 5.0f) {
                        mpOwner->queueVoice(0x2D);
                        return endWithReason("Attacked Ineffective Target for too long, aborting.");
                    }
                }
            }
        }
        target = mTarget.mpObject;
        f32 targetRadius = asUnit(target)->getModel()->mBoundingRadius;
        f32 distanceSq = lengthSqXZ(psSub3Pairs(mpOwner->mPosition, aim));
        if (mpOwner->isKindOf(&cCharacter::sClass)) {
            if (target->isKindOf(&cCharacter::sClass)) {
                cAnimatedModel* firstModel = mpOwner->getModel();
                cAnimatedModel* secondModel = mpOwner->getModel();
                if (distanceSq < (1.0f + (targetRadius + secondModel->mBoundingRadius)) * (1.0f + (targetRadius + firstModel->mBoundingRadius))) {
                    actionStackPushAction(mpActions, new cDodgeOrder(mpOwner, asUnit(target)));
                    return false;
                }
            }
        } else if (mpOwner->isKindOf(&cSurfaceVehicle::sClass)) {
            if (target->isKindOf(&cCharacter::sClass)) {
                cAnimatedModel* firstModel = mpOwner->getModel();
                cAnimatedModel* secondModel = mpOwner->getModel();
                if (distanceSq < (targetRadius + (4.0f + secondModel->mBoundingRadius)) * (targetRadius + (4.0f + firstModel->mBoundingRadius))) {
                    avoid = 1;
                } else {
                    firstModel = mpOwner->getModel();
                    secondModel = mpOwner->getModel();
                    if (distanceSq < (targetRadius + (20.0f + secondModel->mBoundingRadius)) * (targetRadius + (20.0f + firstModel->mBoundingRadius))) {
                        if (!weaponsCanAnyTurnToTarget(unitGetWeapons(mpOwner), target)) {
                            avoid = 1;
                        }
                    }
                }
            }
        }
        if (avoid) {
            moving = 1;
            sVector4 away = psSub3Pairs(aim, mpOwner->mPosition);
            stopRange = 0.0f;
            f32 length = psSqrtNewton(psLengthSq3(&away));
            if (length > 1.0e-6f) {
                f32 inverse = 1.0f / length;
                away.x *= inverse;
                away.y *= inverse;
                away.z *= inverse;
            } else {
                away.z = 0.0f;
                away.y = 0.0f;
                away.x = 0.0f;
            }
            addXyz(aim, psScale4(away, 8.0f));
        } else {
            reached = mTarget.mpObject;
            if (weaponReaches(this, reached)) {
                unitStopMovement(unitGetMovement(mpOwner), 0);
            } else {
                moving = 1;
                stopRange = unitGetWeapons(mpOwner)->mpWeapon->mpInfo->mMinRange;
            }
        }
        break;
    }
    case 3:
        break;
    }
    cMovementController* controller = unitGetMoveController(unitGetMovement(mpOwner));
    if (controller) {
        if (mpOwner->isKindOf(&cCharacter::sClass) && (action->mFlags & 0x200)) {
            if (moving || unitGetWeapons(mpOwner)->mpWeapon->isReloading()) {
                if (orderTakeCover(this, unitGetObjectTable(mpOwner))) {
                    controller->stop();
                    return false;
                }
            }
        }
        if (moving) {
            chased = mTarget.mpObject;
            f32 targetSize = 0.0f;
            cAnimatedModel* model = asUnit(chased)->getModel();
            if ((model->mShapeFlags & 0x400000) || chased->isKindOf(&cBuilding::sClass)) {
                targetSize = model->mBoundingRadius;
                targetSize += 4.0f;
            }
            controller->goToPosition(&aim, 1, 0, 0, 0, stopRange, mpOwner->getGroupSpeed(), mpOwner->getMaxTurnRate(), targetSize);
            sControlOrder* order = moveGetCurrentOrder(controller);
            if (order) {
                int failed = order->mKind == 2 && order->mPath.mType == 3;
                if (failed) {
                    endWithReason("Attack Path Failed");
                    mpOwner->queueVoice(0x2C);
                    mbFlankingCover = 0;
                    mbAimPositionSet = 0;
                }
            }
        } else {
            int turn = 1;
            if (unitGetWeapons(mpOwner)->mpWeapon) {
                sWeaponInfo* info = unitGetWeapons(mpOwner)->mpWeapon->mpInfo;
                if (info->mMinFireAngle < 3.1415927f) {
                    if (unitGetWeapons(mpOwner)->mpWeapon->mpTurretNode) {
                        if (!(info->mMinTurretAngle <= -3.1241393f && info->mMaxTurretAngle >= 3.1241393f)) {
                            sVector4 toAim = psSub3Pairs(aim, mpOwner->mPosition);
                            if (psDot3(&mpOwner->mForward, &toAim) > 0.0f) {
                                turn = 0;
                            }
                        } else {
                            turn = 0;
                        }
                    }
                } else {
                    turn = 0;
                }
            }
            if (turn && controller) {
                if (mTarget.mpObject && mTarget.mpObject->isKindOf(&cUnit::sClass)) {
                    cOrderUnit* unit = static_cast<cOrderUnit*>(mTarget.mpObject);
                    sVector4 spot;
                    unit->getAimPoint(&spot, unitGetWeapons(mpOwner)->mpWeapon, 1);
                    controller->turnTowardsPosition(&spot);
                } else {
                    controller->turnTowardsPosition(&aim);
                }
            }
        }
    }
    return false;
}

sActionData* cAttackOrder::getActionData() const {
    if (actionStackGetBottomAction(mpActions) != this) {
        int kind = actionStackGetBottomAction(mpActions)->getOrderType();
        if (kind == 1 || kind == 2 || kind == 9 || kind == 0x2B) {
            return 0;
        }
    }
    if (mFlags == 0 || mFlags == 4 || mFlags == 1) {
        return gLevelSettings->getActionData(4, 1);
    }
    return gLevelSettings->getActionData(4, 0);
}

// the owner takes a cover object it can reach: reserves its slot and queues the order that goes there (false: none, or too early)
extern "C" int orderTakeCover(cAttackOrder* order, cUnitObjectTable* objects) {
    if (gGameTime < order->mNextCoverTime || order->mbAimPositionSet) {
        return 0;
    }
    cReflect* object;
    cOrderUnit* owner = order->mpOwner;
    u8 slot = 0;
    cDestroyableObject* found = 0;
    f32 distance = 3.402823466e+38f;
    int hasOrder = moveIsObjectPickable(order->mpOwner->getMoveController());
    f32 range = unitSelectWeapon(owner, 1)->mpInfo->mMaxRange;
    sVector4 targetPosition = asUnit(order->mTarget.mpObject)->mPosition;
    sUnitObjectSearch entries(objects, 0, 8, 1, -1.0f);
    for (objectTableSearchFirst(&entries); entries.mIndex != -1; objectTableSearchNext(&entries)) {
        sUnitObjectEntry* entry = entries.current();
        if (entry) {
            object = entry->mpObject;
        } else {
            object = 0;
        }
        if (!hasOrder || __fabsf(asUnit(object)->mPosition.y - asUnit(order->mpOwner)->mPosition.y) <= 5.0f) {
            if (object->isKindOf(&cDestroyableObject::sClass)) {
                cDestroyableObject* cover = static_cast<cDestroyableObject*>(object);
                if (!cover->isCoverUsedBy(NET_OBJECT(order->mpOwner))) {
                    if (cover->findCoverFacing(range, &owner->mPosition, &targetPosition, &slot, &distance)) {
                        found = cover;
                    }
                }
            }
        }
    }
    if (found) {
        found->reserveCoverSlot(slot, order->mpOwner);
        int kind = orderSubOrderKind(order->mKind);
        actionStackPushAction(order->mpActions, new cUseCoverOrder(order->mpOwner, kind, found, slot, order->mTarget.mpObject));
        order->mpCover = found;
        f32 now = gGameTime;
        order->mNextCoverTime = 1.0f + now;
        order->mpOwner->queueVoice(0x14);
    }
    return found != 0;
}

inline sVector4 sideStep(const sVector4& side) {
    return psScale4(side, 16.0f);
}

// 8 units from the object towards the target (flat), 16 to either side; the order of the two spots chosen by chance.
extern "C" int orderFindSpotBesideObject(cAttackOrder* order, cWorldObject* object, const sVector4*, sVector4* out) {
    if (!order->mpOwner->isKindOf(&cCharacter::sClass)) {
        return 0;
    }
    sVector4 direction = psSub3Pairs(object->mPosition, *targetRefGetPosition(&order->mTarget));
    direction.y = 0.0f;
    divideByLength(direction, psSqrtNewton(psLengthSq3(&direction)));
    psCopyVec4Ref(out, psSub3(object->mPosition, psScale4(direction, 8.0f)));
    f32 oldX = (direction.x = direction.x);
    direction.x = -direction.z;
    direction.y = 0.0f;
    direction.z = oldX;
    sVector4 spotA = psSub3(*out, sideStep(direction));
    sVector4 spotB = psAdd3(*out, psScale4(direction, 16.0f));
    if (randomFloatBelow(1.0f) < 0.5f) {
        if (orderHasClearLineToObject(order, &spotA, static_cast<cWorldObject*>(order->mTarget.mpObject))) {
            psCopyVec4(out, &spotA);
            return 1;
        }
        if (orderHasClearLineToObject(order, &spotB, static_cast<cWorldObject*>(order->mTarget.mpObject))) {
            psCopyVec4(out, &spotB);
            return 1;
        }
    } else {
        if (orderHasClearLineToObject(order, &spotB, static_cast<cWorldObject*>(order->mTarget.mpObject))) {
            psCopyVec4(out, &spotB);
            return 1;
        }
        if (orderHasClearLineToObject(order, &spotA, static_cast<cWorldObject*>(order->mTarget.mpObject))) {
            psCopyVec4(out, &spotA);
            return 1;
        }
    }
    return 0;
}

// The query block of the world callback worldQueryKeepNearestByEntryDistance (the record of cWorldObject, which keeps its own copy)
struct sWorldEntry;
struct sObstructionQuery {
    sObstructionQuery()
        : mpHit(0), mpIgnoreA(0), mpIgnoreB(0), mpIgnoreC(0), mBestDistance(1000000.0f), mpSegment(0), mpContact(0),
          mHitPoint(gOrigin), mFlag(0) {}

  cWorldObject* mpHit;
  cWorldObject* mpIgnoreA;
  cWorldObject* mpIgnoreB;
  u32 mpIgnoreC;
  f32 mBestDistance;
  const sSegment* mpSegment;
  void* mpContact;
  u32 mHitEntry;
  sVector4 mHitPoint;
  bool mFlag;
};

extern "C" int worldQueryKeepNearestByEntryDistance(sWorldEntry* entry, sObstructionQuery* query, f32 distance);

// a world query from the spot with the owner's collision groups
extern "C" int orderHasClearLineToObject(cAttackOrder* order, sVector4* spot, cWorldObject* object) {
    sObstructionQuery query;
    sSegment segment;
    u8 scratch[0x40];
    query.mpHit = object;
    sVector4 toObject = psSub3Pairs(*spot, object->mPosition);
    query.mBestDistance = lengthSqXZ(toObject);
    psCopyVec4Pairs(segment.mStart, spot);
    psCopyVec4(&segment.mEnd, &object->mPosition);
    query.mpSegment = &segment;
    query.mpIgnoreA = static_cast<cWorldObject*>(static_cast<cReflect*>(order->mpOwner));
    query.mpIgnoreB = static_cast<cWorldObject*>(static_cast<cReflect*>(order->mpOwner));
    query.mpContact = scratch;
    u32 mask = unitGetAllegianceKinds(order->mpOwner, 1);
    if (unitGetWeapons(order->mpOwner)->mpWeapon->mpInfo->mpBulletType) {
        mask |= unitGetWeapons(order->mpOwner)->mpWeapon->mpInfo->mpBulletType->mFlags7C;
    } else {
        mask |= 0x400008;
    }
    worldQueryTreesSegment(gWorld, &query.mpSegment->mStart, mask, (int (*)(void*, void*))worldQueryKeepNearestByEntryDistance, &query, 3);
    if (query.mpHit && query.mpHit != object) {
        return 0;
    }
    return 1;
}

int cAttackOrder::isFlanking() {
    return mbFlankingCover;
}

void cAttackOrder::setCoverValue(int value) {
    mCoverBits = value;
}

f32 cAttackOrder::getActionWeight() {
    return 3.0f;
}

int cAttackOrder::getLinkGroup() {
    return 0;
}

void* cAttackOrder::getClassId() {
    return &gAttackOrderMsgClassId;
}

// the order's handler list and its message node
cMsgClassId gAttackOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cAttackOrder, cMoveFailedMessage> sMoveFailedMessageNode(gAttackOrderMsgClassId, &cAttackOrder::onMessage);
