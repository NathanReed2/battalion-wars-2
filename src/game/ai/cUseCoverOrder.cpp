// cUseCoverOrder: the order that keeps a cover slot reserved.
#include "game/cObject.h"
#include "game/net/cUseCoverOrder.h"
#include "game/cTimedUnitList.h"
#include "game/net/cWaitOrder.h"
#include "game/cAnimatedModel.h"
#include "game/net/cMsgNode.h"
#include "game/msgQueue.h"
#include "game/net/cNetObject.h"
#include "game/net/cActionStack.h"
#include "game/net/cCoverObject.h"
#include "game/cDestroyableObject.h"
#include "game/sDestroyBase.h"
#include "game/cCoverPointBase.h"
#include "game/cCapturePoint.h"
#include "game/pathTileGrid.h"
#include "game/script_calls.h"                // unitQueryBottomAction, capturePointGetFlagHeightPercent
#include "game/net/relation_calls.h"          // unitOwnersAreHostile
#include "game/net/cAttachedWeapon.h"
#include "game/net/cIncomingProjectileMessage.h"
#include "game/net/cSwimOrder.h"
#include "game/cWeaponTable.h"
#include "game/gNoObject.h"
#include "game/cCharacterMovementController.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/cUnit.h"
#include "game/cMovingUnit.h"
#include "game/findObject.h"
#include "game/kuju_ps.h"
#include "game/fastSqrt.h"
#include "game/cUnitBase.h"
#include "game/cUnitObjectTable.h"
#include "game/vec_inlines.h"
#include "game/vec_ops.h"

extern "C" {
void* unitGetAnimation(cOrderUnit* unit);
int unitGetAnimationState(void* block);
int unitPlayAnimation(void* block, u32 state);

void* unitGetMovement(cOrderUnit* unit);
void unitStopMovement(void* block, int value);
void unitTurnToPosition(void* block, f32 value, const sVector4* position);
int unitHeadForPosition(void* block, const sVector4* position, f32 reach, f32 other, int c);   // heads for the position; 1 when there
void unitSteerAlongDirection(void* block, const sVector4* direction, int a, f32 b);
cMovementController* characterGetMoveController(void* block);

int unitHasLocalPlayer(cUnit* unit);
int unitCanDetectInvisOf(cOrderUnit* unit, cUnit* other);
int weaponTableFindFirstSlotTarget(cWeaponTable* weapons, s16* index);     // the seat's object (cWeaponTable)
}

extern s8 gIncomingProjectileMessageTypeIdGuard;                                 // guard of the type id of cIncomingProjectileMessage
extern s32 gIncomingProjectileMessageTypeId;

// the unit leaves the take-cover pose (animation states 0x1C / 0x1D)
static inline void leaveCoverPose(cUseCoverOrder* self) {
    int state = unitGetAnimationState(unitGetAnimation(self->mpOwner));
    if (state == 0x1C || state == 0x1D) {
        unitPlayAnimation(unitGetAnimation(self->mpOwner), 0x1B);
    }
}

// the cover point of the reserved slot
static inline cCoverPointBase* coverPointOf(cDestroyableObject* cover, u8 slot) {
    return cover->mpShape->mCoverPointBase[slot];
}

// the body reach of the cover object: the position behind a slot is the slot's position pulled back along its
// direction by a reach
static inline f32 bodyReach(cDestroyableObject* object) {
    return object->getModel()->mBoundingRadius;
}

cUseCoverOrder::cUseCoverOrder(cOrderUnit* owner, int kind, cDestroyableObject* cover, u8 slot, cReflect* target) : cOrder(owner, kind, 0) {
    mpCover = cover;
    mSlot = slot;
    mReactPending = 0;
    mbCanReact = 1;
    mFlags = 1;
    if (target) {
        targetRefSetObject(&mTarget, target, 0.0f, &gOrigin);
    } else {
        targetRefClear(&mTarget);
    }
}

cUseCoverOrder::~cUseCoverOrder() {
    int state = unitGetAnimationState(unitGetAnimation(mpOwner));
    if (state == 0x1C || state == 0x1D) {
        unitPlayAnimation(unitGetAnimation(mpOwner), 0x1B);
    }
    if (mpCover) {
        destroyableObjectVacateCoverSlot(reinterpret_cast<cCoverObject*>(mpCover), mSlot, reinterpret_cast<cNetObject*>(mpOwner));
        mpCover = 0;
    }
}

// the update; keeps the cover slot reserved, walks to it, steps in and stays while the target is in range
bool cUseCoverOrder::update(f32) {
    cAttachedWeapon* weapon;
    mpOwner->getCharacterMovementController();
    cReflect* target = mTarget.mpObject;
    if (target) {
        if (!objectIsLive(reinterpret_cast<cObject*>(target)) || !reinterpret_cast<cUnit*>(target)->State) {
            return true;
        }
        f32 distanceSq = lengthSqXZ(psSub3Pairs(*targetRefGetPosition(&mTarget), mpOwner->mPosition));
        sWeaponInfo* info = unitSelectWeapon(mpOwner, 1)->mpInfo;
        f32 range = unitSelectWeapon(mpOwner, 1)->mpInfo->mMaxRange;   // named: a call's operand would go right
        if (distanceSq > range * info->mMaxRange) {
            return true;
        }
    }
    if (mFlags == 2 || mFlags == 0) {
        if (!target) {
            s16 index = 0;
            cReflect* seat = reinterpret_cast<cReflect*>(weaponTableFindFirstSlotTarget(static_cast<cWeaponTable*>(unitGetWeapons(reinterpret_cast<cUnit*>(mpOwner))), &index));
            if (seat && seat->isKindOf(&cUnit::sClass)) {
                target = seat;
            }
        }
        if (target) {
            cOrderUnit* object = static_cast<cOrderUnit*>(target);
            f32 distanceSq = lengthSqXZ(psSub3Pairs(object->mPosition, mpOwner->mPosition));
            f32 radius = object->getModel()->mBoundingRadius;
            cAnimatedModel* model = mpOwner->getModel();
            f32 ownRadius = mpOwner->getModel()->mBoundingRadius;
            if (distanceSq < (2.0f + (radius + ownRadius)) * (2.0f + (radius + model->mBoundingRadius))) {
                return true;
            }
        }
    }
    if (mpCover) {
        if (mpCover->isCoverSlotTaken(mSlot)) {
            if (!mpCover->isCoverSlotOccupiedBy(mSlot, reinterpret_cast<cNetObject*>(mpOwner))) {
                mpCover = 0;
                return true;
            }
        }
        if (!objectIsLive(reinterpret_cast<cObject*>(mpCover))) {
            destroyableObjectVacateCoverSlot(reinterpret_cast<cCoverObject*>(mpCover), mSlot, reinterpret_cast<cNetObject*>(mpOwner));
            mpCover = 0;
            if (!mTarget.mpObject) {
                return true;
            }
        }
    }
    if (!mpCover) {
        if (reserveCover()) {
            mFlags = 1;
            return false;
        }
        return true;
    }
    switch (mFlags) {
    case 0: {
        weapon = unitSelectWeapon(mpOwner, 1);
        if (!weaponTableCanWeaponHitTarget(static_cast<cWeaponTable*>(unitGetWeapons(reinterpret_cast<cUnit*>(mpOwner))), weapon, 0)) {
            sVector4 spot = psAdd3XyStoredPairs(mpOwner->mPosition, mpCover->mCoverSlots[mSlot].mDirection);
            unitTurnToPosition(unitGetMovement(mpOwner), 0.0f, &spot);
            cTroopAnimationStateMachine* animation = mpOwner->getAnimationStateMachine();
            if (coverPointOf(mpCover, mSlot)->mHighCover != 0) {
                animation->changeOverlay(10);
            } else {
                animation->changeOverlay(1);
            }
        }
        int state = coverOrderEvaluateSlot(this);
        if (state != 0) {
            if (state == 2) {
                mFlags = 1;
            } else {
                leaveCoverPose(this);
                if (mTarget.mpObject && reserveCover()) {
                    mFlags = 1;
                } else {
                    mFlags = 3;
                }
            }
        }
        if (coverOrderHasPendingOrderAbove(this)) {
            mFlags = 3;
        }
        break;
    }
    case 1: {
        leaveCoverPose(this);
        sCoverSlot* slot = &mpCover->mCoverSlots[mSlot];
        sVector4 goal = psSub3Pairs(slot->mPosition, psScale4XyFirst(slot->mDirection, bodyReach(mpCover)));   // the cover object's reach, not the owner's
        int arrived = unitHeadForPosition(unitGetMovement(mpOwner), &goal, 0.0f, -1.0f, 0);
        f32 distanceSq = lengthSqXZ(psSub3Pairs(goal, mpOwner->mPosition));
        if (arrived == 1 || distanceSq < 4.0f) {
            unitStopMovement(unitGetMovement(mpOwner), 0);
            mFlags = 2;
        } else if (arrived == 2) {
            mpCover = 0;
            return true;
        }
        break;
    }
    case 2:
        if (!coverOrderApproachAndTakeSlot(this)) {
            return true;
        }
        break;
    case 3:
        leaveCoverPose(this);
        if (coverOrderWalkToStandPosition(this)) {
            return true;
        }
        break;
    }
    return false;
}

bool coverOrderApproachAndTakeSlot(cUseCoverOrder* self) {
    const sVector4& spot = self->mpCover->mCoverSlots[self->mSlot].mPosition;
    sVector4 toSpot = psSub3AzPtr(spot, self->mpOwner->mPosition);
    f32 distanceSq = lengthSqXZ(toSpot);
    if (distanceSq > 0.2f * 0.2f) {
        if (distanceSq > 9.0f) {
            f32 speed = self->mpOwner->getAnimationStateMachine()->mRunSpeed[0];
            setLengthIpa(toSpot, speed);
        } else {
            f32 speed = self->mpOwner->getAnimationStateMachine()->mWalkSpeed[0];
            setLengthIpa(toSpot, speed);
        }
        f32 turn = unitSignedAngleTo(reinterpret_cast<cMovingUnit*>(self->mpOwner), &toSpot);
        turn = characterGetMoveController(unitGetMovement(self->mpOwner))->stepTurnRate(turn);
        unitSteerAlongDirection(unitGetMovement(self->mpOwner), &toSpot, 0, turn);
    } else {
        unitStopMovement(unitGetMovement(self->mpOwner), 0);
        destroyableObjectOccupyCoverSlot(reinterpret_cast<cCoverObject*>(self->mpCover), self->mSlot, reinterpret_cast<cNetObject*>(self->mpOwner));
        if (!self->isInHighCover()) {
            unitPlayAnimation(unitGetAnimation(self->mpOwner), 0x1C);
        }
        self->mFlags = 0;
    }
    return true;
}

// the action above this one is an order (kind 2) for an object that is still worth going to
extern "C" bool coverOrderHasPendingOrderAbove(cUseCoverOrder* self) {
    if (actionStackFindBottomAction(self->mpActions) != self) {
        if (actionStackFindBottomAction(self->mpActions)->getOrderType() == 2) {
            cReflect* object = actionStackFindBottomAction(self->mpActions)->mTarget.mpObject;
            if (object) {
                if (object->isKindOf(&cCapturePoint::sClass)) {
                    cOrderUnit* point = static_cast<cOrderUnit*>(object);
                    if (capturePointCanBeCaptured(reinterpret_cast<cCapturePoint*>(point))) {
                        int army = self->mpOwner->mArmy;
                        int holder = capturePointGetHolderArmy(static_cast<cCapturePoint*>(object));
                        if (holder != army || capturePointGetFlagHeightPercent(static_cast<cCapturePoint*>(object)) < 100) {
                            return true;
                        }
                    }
                } else if (!objectIsLive(reinterpret_cast<cObject*>(object))) {
                    return true;
                }
            }
        }
    }
    return false;
}

// 1 once after a unit came near (mReactPending), 2 while the unit is still far from its stand position, 3 when the target is
// in front of the slot's direction or close; else 0
int coverOrderEvaluateSlot(cUseCoverOrder* self) {
    if (self->mReactPending) {
        self->mReactPending = 0;
        return 1;
    }
    sCoverSlot* slot = &self->mpCover->mCoverSlots[self->mSlot];
    sVector4 spot = psSub3Pairs(slot->mPosition, scaled(slot->mDirection, self->mpOwner->getModel()->mBoundingRadius));
    sVector4 flat = psSub3Pairs(spot, self->mpOwner->mPosition);
    flat.y = 0.0f;
    f32 near = 2.0f;
    if (psLengthSq3(&flat) > near * near) {
        return 2;
    }
    bool targetAlive = false;
    if (self->mTarget.mpObject && objectIsLive(reinterpret_cast<cObject*>(self->mTarget.mpObject))) {
        targetAlive = true;
    }
    if (targetAlive) {
        sVector4 toTarget = psSub3(*targetRefGetPosition(&self->mTarget), self->mpOwner->mPosition);
        f32 distSq = psLengthSq3(&toTarget);
        f32 side = psDot3(&toTarget, &slot->mDirection);
        f32 flankingRadius = coverPointOf(self->mpCover, self->mSlot)->mFlankingRadius;
        if (side < 0.0f || distSq < flankingRadius * flankingRadius) {
            return 3;
        }
    }
    return 0;
}

static inline f32 inverseRootStep(f32 estimate, f32 x) {
    f32 square;
    f32 half = 0.5f;
    f32 three = 3.0f;
    square = estimate * estimate;
    estimate = estimate * half;
    square = three - square * x;
    estimate = square * estimate;
    return estimate >= 0.0f ? estimate : x;
}

static inline void setLengthStepped(sVector4& v, f32 length) {
    f32 lengthSq = psLengthSq3(&v);
    if (lengthSq > 1e-7f) {
        f32 scale = length * inverseRootStep(rsqrtEstimate(lengthSq), lengthSq);
        const f32& z = v.z;
        v.x *= scale;
        v.y *= scale;
        v.z = z * scale;
    } else {
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
    }
}

bool coverOrderWalkToStandPosition(cUseCoverOrder* self) {
    cCharacterMovementController* controller = self->mpOwner->getCharacterMovementController();
    if (!self->mpCover) {
        controller->stop();
        return true;
    }
    cTroopAnimationStateMachine* animation = self->mpOwner->getAnimationStateMachine();
    if ((u32)(animation->mState - 0x1C) <= 1) {
        animEnterState(animation, 0x1B, 1.0f);
    }
    sCoverSlot* slot = &self->mpCover->mCoverSlots[self->mSlot];
    sVector4 spot = psSub3Pairs(slot->mPosition, psScale4Pairs(slot->mDirection, self->mpOwner->getModel()->mBoundingRadius));
    sVector4 flat = psSub3Pairs(spot, self->mpOwner->mPosition);
    flat.y = 0.0f;
    if (psLengthSq3(&flat) > 1.0f) {
        f32 speed = animation->mWalkSpeed[0];
        setLengthStepped(flat, speed);
        f32 turn = unitSignedAngleTo(reinterpret_cast<cMovingUnit*>(self->mpOwner), &flat);
        turn = characterGetMoveController(unitGetMovement(self->mpOwner))->stepTurnRate(turn);
        characterControllerSetVelocityAndTurn(controller, &flat, turn);
    } else {
        if (self->mpCover) {
            destroyableObjectVacateCoverSlot(reinterpret_cast<cCoverObject*>(self->mpCover), self->mSlot, reinterpret_cast<cNetObject*>(self->mpOwner));
            self->mpCover = 0;
        }
        controller->stop();
        return true;
    }
    return false;
}

// a unit announced itself near the owner: may make the order step into its slot and tells the owner to react
bool cUseCoverOrder::onIncomingProjectileMessage(cIncomingProjectileMessage* msg) {
    cReflect* found = findObject(msg->mObjectId);
    if (found && found->isKindOf(&cUnit::sClass) && unitOwnersAreHostile(reinterpret_cast<cNetObject*>(found), reinterpret_cast<cNetObject*>(mpOwner))) {
        cUnit* unit = static_cast<cUnit*>(found);
        sVector4 toUnit = psSub3Pairs(mpOwner->mPosition, unit->mPosition);
        if (mpCover) {
            if (psDot3(&mpCover->mCoverSlots[mSlot].mDirection, &toUnit) > 0.0f) {
                mReactPending = 1;
            }
        }
        cReflect* target = mTarget.mpObject;
        if ((target && target == found) || (!target && !unitHasLocalPlayer(reinterpret_cast<cUnit*>(mpOwner)))) {
            if (unitSelectWeapon(mpOwner, 1)) {
                f32 distanceSq = psLengthSq3(&toUnit);
                f32 range = unitSelectWeapon(mpOwner, 1)->mpInfo->mMaxRange;
                if (distanceSq > range * range && mFlags == 0) {
                    mReactPending = 1;
                }
            }
        }
        if (!unit->mbInvisible || unitCanDetectInvisOf(mpOwner, unit)) {
            noteEnemy(reinterpret_cast<int>(found), 2, 0, 0);
            timedUnitTableAddUnit(&reinterpret_cast<cUnit*>(mpOwner)->mAttackers, unit, 1.0f);  // the owner's table of near units
        }
    }
    return false;
}

int cUseCoverOrder::getMarkerState() const {
    int result = 0;
    if (mpBelow == 0) {
        if (unitQueryBottomAction(reinterpret_cast<cUnit*>(mpOwner))) {
            result = 2;
        } else {
            switch (mFlags) {
            case 1:
            case 2:
                result = 4;
                break;
            case 0:
                result = 0xB;
                break;
            default:
                result = 0;
                break;
            }
        }
    } else {
        cOrder* current = actionStackGetBottomAction(mpActions);
        if (current) {
            result = current->getMarkerState();
        }
    }
    return result;
}

int cUseCoverOrder::getOrderType() const {
    int result = 0xD;
    if (mFlags == 0) {
        result = 0xC;
    }
    return result;
}

int cUseCoverOrder::sendOrderTo(cWorldObject*) const {
    return 0;
}

int cUseCoverOrder::isInHighCover() {
    if (mpCover) {
        return mpCover->mpShape->mCoverPointBase[mSlot]->mHighCover != 0;
    }
    return 0;
}

// the cover object when the position is shielded by the reserved slot (the order has not started yet), else 0
void* cUseCoverOrder::findCoverAgainst(const sVector4* from) const {
    if (mFlags == 0) {
        if (from) {
            sCoverSlot* slot = &mpCover->mCoverSlots[mSlot];
            sVector4 toUnit = psSub3Pairs(*from, mpCover->mPosition);
            f32 length = psSqrtNewton(psLengthSq3(&toUnit));
            if (length > 1.0e-6f) {
                f32 inverse = 1.0f / length;
                toUnit.x *= inverse;
                toUnit.y *= inverse;
                toUnit.z *= inverse;
            } else {
                toUnit.z = 0.0f;
                toUnit.y = 0.0f;
                toUnit.x = 0.0f;
            }
            f32 arc = coverPointOf(mpCover, mSlot)->mArcOfProtection;
            if (psDot3(&slot->mDirection, &toUnit) < arc) {
                return 0;
            }
        }
        return mpCover;
    }
    return 0;
}

// reserves the cover slot coverOrderFindCover found and gives up the one held before
bool cUseCoverOrder::reserveCover() {
    u8 slot = 0;
    cDestroyableObject* cover = coverOrderFindCover(this, &slot);
    if (cover) {
        if (mpCover) {
            destroyableObjectVacateCoverSlot(reinterpret_cast<cCoverObject*>(mpCover), mSlot, reinterpret_cast<cNetObject*>(mpOwner));
        }
        mSlot = slot;
        mpCover = cover;
        destroyableObjectOccupyCoverSlot(reinterpret_cast<cCoverObject*>(mpCover), mSlot, reinterpret_cast<cNetObject*>(mpOwner));
        return true;
    }
    return false;
}

// the cover object a unit near the target could use, and its slot
cDestroyableObject* coverOrderFindCover(cUseCoverOrder* self, u8* slotOut) {
    sUnitObjectSearch entries(unitGetObjectTable(self->mpOwner), 0, 8, 1, -1.0f);
    if (entries.mIndex != -1) {
        cOrderUnit* owner = self->mpOwner;
        cDestroyableObject* found = 0;
        u8 slot = 0;
        f32 distance = 3.402823466e+38f;
        f32 range = unitSelectWeapon(owner, 1)->mpInfo->mMaxRange;
        sVector4 from;
        if (self->mTarget.mpObject) {
            psCopyVec4(&from, &static_cast<cOrderUnit*>(self->mTarget.mpObject)->mPosition);
        } else {
            psCopyVec4(&from, &self->mpOwner->mPosition);
        }
        for (objectTableSearchFirst(&entries); entries.mIndex != -1; objectTableSearchNext(&entries)) {
            sUnitObjectEntry* entry = entries.current();
            cDestroyableObject* cover = entry ? static_cast<cDestroyableObject*>(entry->mpObject) : 0;
            if (cover != self->mpCover && objectIsLive(reinterpret_cast<cObject*>(cover)) && cover->isKindOf(&cDestroyableObject::sClass)
                && !cover->isCoverUsedBy(reinterpret_cast<cNetObject*>(self->mpOwner))) {
                if (cover->findCoverFacing(range, &owner->mPosition, &from, &slot, &distance)) {
                    found = cover;
                }
            }
        }
        if (found) {
            *slotOut = slot;
            return found;
        }
    }
    return 0;
}

// the node takes its type id from the message class inside its constructor
template <class M> s32 msgTypeId();

template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

template <> inline s32 msgTypeId<cIncomingProjectileMessage>() { return getMsgTypeId(gIncomingProjectileMessageTypeIdGuard, gIncomingProjectileMessageTypeId); }

// the static initialiser
cMsgClassId gUseCoverOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cUseCoverOrder, cIncomingProjectileMessage> sIncomingProjectileMessageNode(gUseCoverOrderMsgClassId, &cUseCoverOrder::onIncomingProjectileMessage);

