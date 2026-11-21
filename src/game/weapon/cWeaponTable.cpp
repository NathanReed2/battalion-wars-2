// the unit weapon table
#include "game/net/cGame.h"
#include "game/cAnimatedModel.h"
#include "game/frame_time.h"
#include "game/cWaterVehicleBase.h"
#include "game/cWaterVehicle.h"
#include "game/cWaterVehicleNetState.h"
#include "game/net/cNetProjectileShotMessage.h"
#include "game/net/cNetWaterVehicleStateMessage.h"
#include "game/net/cNetObjectTable.h"
#include "game/cWeaponTable.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cNetDamageMessage.h"
#include "game/net/cPlayerController.h"
#include "game/net/cObjectInReachMessage.h"
#include "game/net/cPlayerJumpOrder.h"
#include "game/net/cAttackOrder.h"
#include "game/cAirVehicle.h"
#include "game/cDamagedMessage.h"
#include "game/net/cMissionEndMessage.h"
#include "game/cTroop.h"
#include "game/cCapturePoint.h"
#include "game/cUnitObjectTable.h"
#include "game/sActionData.h"
#include "game/net/relation_calls.h"
#include "game/sProjectileBase.h"
#include "game/scalar_ops.h"
#include "game/vec_ops.h"
#include "game/cCubicCurve.h"
#include "game/cUnitNetSender.h"

extern cMemTag gLevelTag;                    // the level tag

extern "C" {
void* unitGetWeapons(cUnit* unit);
int seatIsOccupied(sWeaponSlotMount* mount);
int seatHasMaster(sWeaponSlotMount* mount);
int unitIsCommandedByLocalPlayer(void* world, cOrderUnit* object);
int unitHasLocalPlayer(cUnit* unit);
cActionStack* unitGetActions(cUnit* unit);
u32 weaponCanTurnToTarget(void* a, void* b);
cAttachedWeapon* unitSelectWeaponForTarget(cOrderUnit* unit, int a, void* b);
int weaponGetEffectivenessAgainstTarget(cAttachedWeapon* a, void* b);
int unitIsTargetableBy(cOrderUnit* target, int flag, cOrderUnit* owner, cReflect* other);
int unitNoticeInvisUnit(cOrderUnit* unit, cOrderUnit* target, f32 distanceSq);
int unitIsWithinPersonalSpace(cOrderUnit* unit, cOrderUnit* other);
f32 weaponScoreTarget(cAttachedWeapon* weapon, cOrderUnit* unit, cOrderUnit* target, char* text, f32 distanceSq);
bool weaponTurnTowardObjectId(cAttachedWeapon* weapon, const cObjectId& target);
bool weaponIsFirstResultFresh(cAttachedWeapon* weapon, cReflect* target);
bool weaponIsSecondResultFresh(cAttachedWeapon* weapon, cReflect* target);
bool weaponCopyNodeMatrix(cAttachedWeapon* weapon, sMatrix* out);
int weaponCanHitTarget(cAttachedWeapon* weapon, cReflect* target, const sMatrix* muzzle, int useMuzzle);
bool weaponIsBulletBallistic(cAttachedWeapon* weapon);
void characterGetAimPosition(cOrderUnit* unit, sVector4* position);
}

static inline cUnit* unitOf(cOrderUnit* unit) {
    return reinterpret_cast<cUnit*>(unit);
}
static inline cObject* objectOf(cOrderUnit* object) {
    return reinterpret_cast<cObject*>(object);
}

static inline cObjectIdRef idRefOf(const cReflect* object) {
    cObjectIdRef ref;
    ref.mValue = object->mId;
    return ref;
}

// scales xyz to length 1 (to 0 when shorter than 1e-6); w is kept
static inline void normalize3(sVector4& v) {
    f32 length = psSqrtNewton(psLengthSq3(&v));
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
        v.z *= scale;
    } else {
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
    }
}

static inline void normalize3LengthSqLevel(sVector4& v) {
    f32 length = fastSqrtAssigned(vecLengthSq(&v));
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
        v.z *= scale;
    } else {
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
    }
}

// out = a x b over xyz; w is a's
static inline void cross3(sVector4& out, const sVector4& a, const sVector4& b) {
    out.x = a.y * b.z - a.z * b.y;
    out.y = a.z * b.x - a.x * b.z;
    out.z = a.x * b.y - a.y * b.x;
    out.w = a.w;
}
extern const f32 kLowestScore;
extern const f32 kHighestScore;
extern sVector4 gZeroVector4;

// the larger of a and b
static inline f32 maxf(f32 a, f32 b) {
    if (a - b < 0.0f) {
        a = b;
    }
    return a;
}

// value limited to [low, high]
static inline s32 clampInt(s32 value, s32 low, s32 high) {
    s32 limited = value < high ? value : high;
    return limited > low ? limited : low;
}

// list[index] = value, the index limited to [0, 8]; the count grows to cover it
static inline void netByteListSet(sNetByteList* list, s32 index, u8 value) {
    index = clampInt(index, 0, 8);
    if (index >= (s32)list->mCount) {
        list->mCount = index + 1;
    }
    list->mTargetIds[index] = value;
}

// list[index] = the net id of the unit, 0xFF for none
static inline void netByteListSetId(sNetByteList* list, s32 index, const cOrderUnit* object) {
    if (object) {
        netByteListSet(list, index, object->mUnitNumber);
    } else {
        netByteListSet(list, index, 0xFF);
    }
}

// the weapon target scan's mask and the targeting tuning
u32 gWeaponTargetScanMask = 0xF;                         // the mask weaponTableScanForTargets passes to the object table search
f32 gTargetScanIntervalNear = 1.5f;
f32 gTargetScanNearDistance = 30.0f;
f32 gTargetScanIntervalMid = 3.0f;
f32 gTargetScanFarDistance = 75.0f;
f32 gTargetScanIntervalFar = 5.0f;

extern "C" bool weaponSlotIsWaiting(sWeaponSlot* slot) {
    return gGameTime < slot->mWaitUntil;
}

cWeaponTable::cWeaponTable(cOrderUnit* owner, int count) {
    mpOwner = owner;
    mCount = count;
    mScanTimer = 0.0f;
    mWeaponBits = 0;
    mTargetBits = 0;
    mbAnyTargetClass = 0;
    mUsed = 0;
    mbFiringAllowed = 1;
    mbAimedThisFrame = 0;
    mpSlots = new (gLevelTag, 0) sWeaponSlot[count];
}

sWeaponSlot::sWeaponSlot() {
    mpWeapon = 0;
    mpMount = 0;
    mTargetBits = 0;
    mTargetScore = 0.0f;
    mShotCount = 0;
    mHitCount = 0;
    mWaitUntil = 0.0f;
    mbOpenForTarget = 0;
    mpLinked = 0;
    mbReloadOverlayStarted = 0;
}

static inline cAttachedWeapon* slotWeapon(const cWeaponTable* weapons, u32 i) { return weapons->mpSlots[i].mpWeapon; }
static inline cAttachedWeapon* weaponOf(const sWeaponSlot* slot) { return slot->mpWeapon; }
static inline sWeaponSlotMount* mountOf(const sWeaponSlot* slot) { return slot->mpMount; }

// a table slot taken by a weapon, everything else cleared
static inline void slotTakeWeapon(sWeaponSlot* slots, int i, cAttachedWeapon* weapon) {
    sWeaponSlot* slot = &slots[i];
    slot->mpWeapon = weapon;
    slot->mTargetBits = 0;
    slot->mTargetScore = 0.0f;
    slot->mpMount = 0;
    slot->mShotCount = 0;
    slot->mHitCount = 0;
    slot->mWaitUntil = 0.0f;
    slot->mbOpenForTarget = 0;
    slot->mbReloadOverlayStarted = 0;
}

// puts the weapon into the first free slot (or finds its slot); -1 when full
extern "C" int weaponTableAddWeapon(cWeaponTable* weapons, cAttachedWeapon* weapon, sWeaponSlotMount* mount) {
    sWeaponSlot* slots = weapons->mpSlots;
    int i;
    for (i = 0; slots[i].mpWeapon && i < weapons->mCount; i++) {
        if (weapons->mpSlots[i].mpWeapon == weapon) {
            return i;
        }
    }
    if (i < weapons->mCount) {
        slotTakeWeapon(slots, i, weapon);
        weapons->mpSlots[i].mpMount = mount;
        weapons->mUsed++;
        return i;
    }
    return -1;
}

// links each slot to the slot of the weapon in its mount's seat
extern "C" void weaponTableLinkSlotsToSeats(cWeaponTable* weapons) {
    for (u32 i = 0; i < (u32)weapons->mCount; i++) {
        sWeaponSlot* slot = &weapons->mpSlots[i];
        sWeaponSlotMount* mount = mountOf(slot);
        if (mount && seatHasMaster(mount)) {
            cAttachedWeapon* seatWeapon = reinterpret_cast<cAttachedWeapon*>(weapons->mpOwner->getSeats()->getSeat(mount->mSeat)->mpData);
            for (u32 j = 0; j < (u32)weapons->mCount; j++) {
                sWeaponSlot* other = &weapons->mpSlots[j];
                if (other->mpWeapon == seatWeapon) {
                    slot->mpLinked = other;
                    break;
                }
            }
        }
    }
}

// empties the slot of the weapon and mount
extern "C" void weaponTableRemoveWeapon(cWeaponTable* weapons, cAttachedWeapon* weapon, sWeaponSlotMount* mount) {
    if (!weapon) {
        return;
    }
    for (int i = 0; i < weapons->mCount; i++) {
        if (weapons->mpSlots[i].mpWeapon == weapon && weapons->mpSlots[i].mpMount == mount) {
            sWeaponSlot* slot = &weapons->mpSlots[i];
            slot->mpWeapon = 0;
            slot->mTargetBits = 0;
            slot->mTargetScore = 0.0f;
            slot->mpMount = 0;
            slot->mShotCount = 0;
            slot->mHitCount = 0;
            slot->mWaitUntil = 0.0f;
            slot->mbOpenForTarget = 0;
            slot->mpLinked = 0;
            slot->mbReloadOverlayStarted = 0;
            weapons->mUsed--;
            return;
        }
    }
}

// once the owner is allowed to act, starts the next target scan (weaponTableScanForTargets) and the firing pass after it (weaponTableFireAtTargets)
void cWeaponTable::updateTargeting() {
    mbAimedThisFrame = 0;
    if (!mbFiringAllowed || mCount <= 0) {
        return;
    }
    f32 weight;
    if (unitIsCommandedByLocalPlayer(gPlayerControllers, mpOwner)) {
        weight = 0.5f;
    } else if (mpOwner->mCameraDistance > gTargetScanFarDistance) {
        weight = gTargetScanIntervalFar;
    } else {
        weight = (gTargetScanNearDistance >= mpOwner->mCameraDistance) ? gTargetScanIntervalNear : gTargetScanIntervalMid;
    }
    if (mpOwner->mpController && (mpOwner->getGroupType() == 7 || mpOwner->getGroupType() == 0)) {
        return;
    }
    int state = mpOwner->getActionState();
    if (state != 0x1C && state != 0x1D && state != 0x16) {
        if (mpOwner->mRemote == 0) {
            weaponTableScanForTargets(this, weight);
        }
        weaponTableFireAtTargets(this);
    }
}

// the longest range of the weapons that are in use
extern "C" f32 weaponTableGetLongestRange(cWeaponTable* weapons) {
    cAttachedWeapon* weapon;
    f32 longest = 0.0f;
    for (u32 i = 0; i < (u32)weapons->mCount; i++) {
        sWeaponSlot* slot = &weapons->mpSlots[i];
        weapon = weaponOf(slot);
        sWeaponSlotMount* mount = slot->mpMount;
        if (mount && !seatIsOccupied(mount)) {
            continue;
        }
        if (weapon && !weaponTableIsWeaponSkippedForRange(weapons, weapon)) {
            if (weapon->mpInfo->mMaxRange > longest) {
                longest = weapon->mpInfo->mMaxRange;
            }
        }
    }
    return longest;
}

// The object of the search's current entry
static inline cOrderUnit* searchObject(sUnitObjectSearch& search) {
    sUnitObjectEntry* entry = search.current();
    cOrderUnit* object;
    if (entry && (entry->mFlagsA | 1)) {
        object = static_cast<cOrderUnit*>(entry->mpObject);
    } else {
        object = 0;
    }
    return object;
}

// The flags the search's current entry was registered with
static inline u32 searchMask(sUnitObjectSearch& search) {
    sUnitObjectEntry* entry = search.current();
    u32 mask;
    if (entry) {
        mask = entry->mFlagsB;
    } else {
        mask = 0;
    }
    return mask;
}

// Whether the action offers objects inside the owner's personal space (flag 8) and the object is in it
static inline bool weaponTableIsOfferedInPersonalSpace(const cWeaponTable* weapons, sActionData* action, cOrderUnit* object) {
    bool hostile = false;
    bool offered = action && (action->mFlags & 8);
    if (offered && unitIsWithinPersonalSpace(weapons->mpOwner, object)) {
        hostile = true;
    }
    return hostile;
}

// counts the scan timer down (re-armed with the weight, spread by chance); when it runs out, marks the slots whose
// weapon is usable, offers the registered objects in reach of the longest range to the slots, then drops the target of the
// slots that took none and stamps the unit with the game time
extern "C" void weaponTableScanForTargets(cWeaponTable* weapons, f32 weight) {
    cAttachedWeapon* weapon;
    if (weapons->mScanTimer > weight) {
        weapons->mScanTimer = weight;
    } else {
        f32 dt = gFrameTime;
        weapons->mScanTimer -= dt;
    }
    if (weapons->mScanTimer <= 0.0f) {
        weapons->mScanTimer = weight + randomFloatBelow(0.1f * weight) - 0.05f * weight;
        sVector4 sphere;
        psCopyVec4(&sphere, &weapons->mpOwner->mPosition);
        sphere.w = 0.0f;
        for (u32 i = 0; i < (u32)weapons->mCount; i++) {
            sWeaponSlot* slot = &weapons->mpSlots[i];
            weapon = slot->mpWeapon;
            if (unitHasLocalPlayer(unitOf(weapons->mpOwner)) && (!weapon || !weapon->mpInfo->mFreeAttackFlags) && !weapons->mbAnyTargetClass) {
                continue;
            }
            if (slot->mpMount && !seatIsOccupied(slot->mpMount)) {
                continue;
            }
            if (weapon && !weaponTableIsWeaponSkippedForRange(weapons, weapon)) {
                slot->mbOpenForTarget = 1;
                if (weapon->mpInfo->mMaxRange > sphere.w) {
                    sphere.w = weapon->mpInfo->mMaxRange;
                }
            }
        }
        if (sphere.w > 0.0f) {
            sUnitObjectSearch search(unitGetObjectTable(weapons->mpOwner), 0, 1, gWeaponTargetScanMask, -1.0f);
            sActionData* action = actionStackGetActionData(unitGetActions(unitOf(weapons->mpOwner)));
            for (; search.mIndex != -1; objectTableSearchNext(&search)) {
                cOrderUnit* object = searchObject(search);
                sVector4 offset = psSub3Pairs(object->mPosition, weapons->mpOwner->mPosition);
                f32 distanceSq = offset.x * offset.x + offset.z * offset.z;
                f32 reach = sphere.w + boundsComputeXZHalfDiagonalScaled(reinterpret_cast<const sBounds*>(&object->getModel()->mpResource->mMin));
                if (distanceSq > reach * reach) {
                    continue;
                }
                u32 mask = searchMask(search);
                bool hostile = weaponTableIsOfferedInPersonalSpace(weapons, action, object);
                if (object == weapons->mpTarget || hostile || weaponTableHasFlagInMask(weapons, action, mask)) {
                    unitAssignTargetToWeaponSlots(weapons->mpOwner, object, distanceSq);
                }
            }
        }
        for (u32 i = 0; i < (u32)weapons->mCount; i++) {
            sWeaponSlot* slot = &weapons->mpSlots[i];
            if (slot->mbOpenForTarget && slot->mpWeapon && slot->mpTarget) {
                slot->mpTarget = 0;
                slot->mTargetScore = 0.0f;
                slot->mShotCount = 0;
                slot->mHitCount = 0;
                slot->mWaitUntil = 0.0f;
                slot->mbOpenForTarget = 0;
            }
        }
        weapons->mpOwner->mLastDetectTime = gGameTime;
    }
}

// The weapon table's owner, read again for the controller test
static inline cOrderUnit* ownerOf(const cWeaponTable* weapons) { return weapons->mpOwner; }

static inline bool ownerHasModelFlags(const cWeaponTable* weapons) {
    bool flags = (weapons->mpOwner->getModel()->mFlags & 0x3C) != 0;
    return flags;
}

static inline cUnitNetSender* ownerStateRecord(const cWeaponTable* weapons) {
    cUnitNetSender* state = weapons->mpOwner->mpNetSender;
    return state;
}
static inline cUnitNetSender* ownerStateOf(const cWeaponTable* weapons) { return ownerStateRecord(weapons); }

static inline cAttachedWeapon* slotWeaponRecord(const sWeaponSlot* slot) {
    cAttachedWeapon* weapon = slot->mpWeapon;
    return weapon;
}
static inline cAttachedWeapon* slotWeaponOf(const sWeaponSlot* slot) { return slotWeaponRecord(slot); }

static inline sWeaponSlotMount* slotMountRecord(const sWeaponSlot* slot) {
    sWeaponSlotMount* mount = slot->mpMount;
    return mount;
}
static inline sWeaponSlotMount* slotMountOf(const sWeaponSlot* slot) { return slotMountRecord(slot); }

// The slot's target: for a slot linked to the weapon the controlled unit has selected, the controller's target (or its
// timer's object); for another linked slot, the linked slot's target
static inline cOrderUnit* slotTargetRecord(const cWeaponTable* weapons, const sWeaponSlot* slot, cAttachedWeapon*& selected) {
    cOrderUnit* target;
    sWeaponSlot* linked = slot->mpLinked;
    if (linked) {
        cOrderUnit* owner = weapons->mpOwner;
        if (owner->mpController && (selected = linked->mpWeapon, unitSelectWeapon(owner, 1) == selected)) {
            target = weapons->mpOwner->mpController->mpPicked;
            if (!target) {
                target = weapons->mpOwner->mpController->mTimer.mpTarget;
            }
        } else {
            target = slot->mpLinked->mpTarget;
        }
    } else {
        target = slot->mpTarget;
    }
    return target;
}
static inline cOrderUnit* slotTargetOf(const cWeaponTable* weapons, const sWeaponSlot* slot, cAttachedWeapon*& selected) {
    return slotTargetRecord(weapons, slot, selected);
}

// for each slot with a usable weapon, takes the target (the controlled unit's own for a slot linked to its main weapon);
// a target in range that the unit may shoot at is fired on, else the slot is cleared
extern "C" void weaponTableFireAtTargets(cWeaponTable* weapons) {
    cUnitNetSender* state = ownerStateOf(weapons);
    for (u32 i = 0; i < (u32)weapons->mCount; i++) {
        sWeaponSlot* slot = &weapons->mpSlots[i];
        cAttachedWeapon* weapon = slotWeaponOf(slot);
        if (!weapon || weaponTableIsWeaponSkippedForRange(weapons, weapon)) {
            continue;
        }
        if (state && i == 0) {
            stateSetNone(state);
        }
        bool clear = true;
        cAttachedWeapon* selected;
        bool charFlag;
        sWeaponSlotMount* mount = slotMountOf(slot);
        bool modelFlags = ownerHasModelFlags(weapons);
        charFlag = true;
        if (weapons->mpOwner->isKindOf(&cCharacter::sClass)) {
            charFlag = reinterpret_cast<cCharacter*>(weapons->mpOwner)->mCharacterFlags >> 31;
        }
        cOrderUnit* target = slotTargetOf(weapons, slot, selected);
        if (mount && !seatIsOccupied(mount)) {
            continue;
        }
        if (!target || target->isKindOf(&cCapturePoint::sClass)) {
            continue;
        }
        if (target->isKindOf(&cUnit::sClass) && !target->State) {
            continue;
        }
        if (objectIsLive(objectOf(target))) {
            sVector4 offset = psSub3Pairs(target->mPosition, weapons->mpOwner->mPosition);
            f32 distanceSq = offset.x * offset.x + offset.z * offset.z;
            f32 radius = boundsComputeXZHalfDiagonalScaled(reinterpret_cast<const sBounds*>(&target->getModel()->mpResource->mMin));
            f32 maxSq = (radius + weapon->mpInfo->mMaxRange) * (radius + weapon->mpInfo->mMaxRange);
            f32 minSq = (radius + weapon->mpInfo->mMinRange) * (radius + weapon->mpInfo->mMinRange);
            bool outsideMin = weaponIsBulletBallistic(weapon) ? distanceSq > minSq : true;
            if (distanceSq < maxSq && outsideMin) {
                int may;
                if (weapons->mpOwner->getMoveController() && weapons->mpOwner->getMoveController()->isSwimming()) {
                    may = 0;
                } else {
                    may = weapons->mpOwner->canWeaponHitTarget(weapon, target, 0, 0);
                }
                if (may) {
                    cObjectId shotAt;
                    shotAt.mValue = target->mId;
                    bool shootable = weaponTurnTowardObjectId(weapon, shotAt);
                    weapons->mbAimedThisFrame = 1;
                    if (state && i == 0) {
                        cObjectId stateTarget;
                        stateTarget.mValue = target->mId;
                        stateSetObject(state, &stateTarget);
                    }
                    s32 shot = gNoObject[0];
                    if (shootable && !weaponSlotIsWaiting(slot)) {
                        if (weapons->mpOwner->isKindOf(&cUnitCarrier::sClass)) {
                            if (slot->mpLinked) {
                                if (slot->mpLinked->mpWeapon->mFlags & 1) {
                                    shot = weapon->fireShot(idRefOf(target), &gZeroVector4).mValue;
                                }
                            } else {
                                shot = weapon->fireShot(idRefOf(target), &gZeroVector4).mValue;
                            }
                            if (shot != gNoObject[0] && weapons->mpOwner->isKindOf(&cSurfaceVehicle::sClass)) {
                                cSurfaceVehicle* vehicle = reinterpret_cast<cSurfaceVehicle*>(weapons->mpOwner);
                                if (i == vehicle->getSurfaceVehicleBase()->mFiringAnimWeapon) {
                                    vehicle->getPhysicsController()->setFlag64();
                                    vehicle->mFlags5F4 |= 0x200000;
                                }
                            }
                        } else if (modelFlags && charFlag) {
                            if (weapon->mFlags & 0x40) {
                                if (!slot->mbReloadOverlayStarted && weapons->mpOwner) {
                                    reinterpret_cast<cTroopAnimationStateMachine*>(weapons->mpOwner->getAnimationStateMachine())->changeOverlay(3);
                                    slot->mbReloadOverlayStarted = 1;
                                }
                            } else {
                                slot->mbReloadOverlayStarted = 0;
                                shot = weapon->fireShot(idRefOf(target), &gZeroVector4).mValue;
                            }
                        } else {
                            shot = weapon->fireShot(idRefOf(target), &gZeroVector4).mValue;
                        }
                    }
                    if (shot != gNoObject[0]) {
                        slot->mShotCount++;
                        u32 flags = weapon->mpInfo->mFlagsF4;
                        if ((flags & 0x10000) && (flags & 0x200)) {
                            bool lowAverage = slot->mShotCount >= 3 && (f32)(slot->mHitCount / slot->mShotCount) < 0.33333334f;
                            if (lowAverage) {
                                slot->mShotCount = 0;
                                slot->mHitCount = 0;
                            }
                        }
                    }
                    clear = false;
                }
            }
        }
        if (clear && !(weapon->mFlags & 0x40)) {
            slot->mpTarget = 0;
            slot->mTargetScore = 0.0f;
            slot->mShotCount = 0;
            slot->mHitCount = 0;
            slot->mWaitUntil = 0.0f;
            slot->mbOpenForTarget = 0;
        }
    }
}

// rates the target (squared distance distanceSq away) for every free-standing weapon of the unit; a slot takes it
// when its score beats the slot's (the slot's own counters restart on a new target). Always 1
extern "C" int unitAssignTargetToWeaponSlots(cOrderUnit* unit, cOrderUnit* target, f32 distanceSq) {
    sWeaponSlotMount* mount;
    u32 i;
    if (!objectIsLive(objectOf(target))) {
        return 1;
    }
    cProbeHit probe;
    cWeaponTable* weapons = static_cast<cWeaponTable*>(unitGetWeapons(unitOf(unit)));
    if (target->isKindOf(&cUnit::sClass)) {
        if (!objectIsLive(objectOf(target)) || !target->State) {
            return 1;
        }
        if (!(target->getTypeFlags() & 0x10) && unitOwnersAreAllied(reinterpret_cast<cNetObject*>(unit), reinterpret_cast<cNetObject*>(target))) {
            return 1;
        }
        if (!unitNoticeInvisUnit(unit, target, distanceSq)) {
            return 1;
        }
        if (unitIsTargetableBy(target, weapons->mbAnyTargetClass, unit, weapons->mpTarget)) {
            psSqrtNewton(distanceSq);  // result unused: only the compare survives
            for (i = 0; i < (u32)weapons->mCount; i++) {
                sWeaponSlot* slot = &weapons->mpSlots[i];
                cAttachedWeapon* weapon = weaponOf(slot);
                if (!weapon || weaponTableIsWeaponSkippedForRange(weapons, weapon) || slot->mpLinked) {
                    continue;
                }
                u8 classMask = weapon->mpInfo->mFreeAttackFlags;
                bool classMatches = true;
                if (unitHasLocalPlayer(unitOf(unit)) && !(classMask & target->getTargetClassMask())) {
                    classMatches = false;
                }
                if (!weapons->mbAnyTargetClass && !classMatches) {
                    continue;
                }
                bool alwaysAims = (weapon->mpInfo->mFlagsF4 >> 9) & 1;
                int canHit = weaponCanHitTarget(weapon, target, 0, 0);
                if (!alwaysAims && !canHit) {
                    continue;
                }
                mount = slot->mpMount;
                if (mount && !seatIsOccupied(mount)) {
                    continue;
                }
                if (!alwaysAims && mount && !weaponCanTurnToTarget(weapon, target)) {
                    continue;
                }
                f32 score = weaponScoreTarget(weapon, unit, target, 0, distanceSq);
                if (target == weapons->mpTarget) {
                    if (score < 0.0f && i == 0) {
                        score = 1.0f;
                    }
                    if (weapons->mbAnyTargetClass && distanceSq < weapon->mpInfo->mOptimumRange * weapon->mpInfo->mOptimumRange && score > kLowestScore) {
                        if (i == 0) {
                            score = kHighestScore;
                        } else if (weaponGetEffectivenessAgainstTarget(weapon, target)) {
                            score = kHighestScore;
                        }
                    }
                } else if (weaponPlayerMayTarget(weapons, unitOf(unit), weapon, unitOf(target))) {
                    if (score < 0.0f && i == 0 && weapons->mCount < 2) {
                        score = 1.0f;
                    }
                } else {
                    score = kLowestScore;
                }
                if (i == 0 && unit->getGroupType() == 7 && target->getGroupType() == 8) {
                    score = kLowestScore;
                }
                bool better;
                if (slot->mbOpenForTarget) {
                    better = score > kLowestScore;
                } else {
                    better = score > slot->mTargetScore;
                }
                if (better && canHit) {
                    if (i == 0 && unit->getGroupType() == 4) {
                        target->isKindOf(&cAirVehicle::sClass);  // result unused
                    }
                    if (target != slot->mpTarget) {
                        slot->mShotCount = 0;
                        slot->mHitCount = 0;
                        slot->mWaitUntil = 0.0f;
                    }
                    slot->mpTarget = target;
                    slot->mTargetScore = score;
                    slot->mbOpenForTarget = 0;
                }
            }
        }
    }
    return 1;
}

extern "C" int weaponPlayerMayTarget(cWeaponTable*, cUnit* unit, cAttachedWeapon* weapon, cUnit* other) {
    if (weapon->mpInfo->mFreeAttackFlags < 0xFF && unitHasLocalPlayer(unit)) {
        sWeaponInfo* info = weapon->mpInfo;
        if ((info->mFreeAttackFlags & other->getTargetClassMask())
            || (actionStackFindBottomAction(unitGetActions(unit))->mKind == 4 && unitGetActions(unit)->mpCurrent->getOrderType() == 4)) {
            return 1;
        }
        return 0;
    }
    return 1;
}

// the weapon cannot be used
extern "C" int weaponTableIsWeaponSkippedForRange(cWeaponTable* weapons, cAttachedWeapon* weapon) {
    if (bulletFallsAtEndOfLife(reinterpret_cast<sProjectileBase*>(weapon->mpInfo->mpBulletType))) {   // the info's +0x104 is the bullet
        return 1;
    }
    cOrderUnit* owner = weapons->mpOwner;
    if (owner->mpController) {
        if (owner->isKindOf(&cCharacter::sClass)) {
            return 1;
        }
        return unitSelectWeapon(weapons->mpOwner, 1) == weapon;
    }
    return 0;
}

// whether the weapon can hit the target (the weapon's slot target when none is given); 0 when the weapon is in no slot.
// Surface vehicles and buildings answer from the weapon's cached aim test, other units from weaponCanHitTarget / the owner's canWeaponHitTarget
extern "C" int weaponTableCanWeaponHitTarget(cWeaponTable* weapons, cAttachedWeapon* weapon, cReflect* target) {
    for (u32 i = 0; i < (u32)weapons->mCount; i++) {
        if (weapons->mpSlots[i].mpWeapon != weapon) {
            continue;
        }
        if (!target) {
            target = weapons->mpSlots[i].mpTarget;
        }
        int result = 0;
        if (target) {
            if (weapons->mpOwner->isKindOf(&cSurfaceVehicle::sClass) || weapons->mpOwner->isKindOf(&cBuildingImp::sClass)) {
                if (weaponIsFirstResultFresh(weapon, target)) {
                    return weapon->mbMuzzleShotClear;
                }
                sMatrix muzzle;
                weaponCopyNodeMatrix(weapon, &muzzle);
                result = weapon && weaponCanHitTarget(weapon, target, &muzzle, 0);
            } else {
                if (weaponIsSecondResultFresh(weapon, target)) {
                    return weapon->mbShotClear;
                }
                sMatrix placement;
                sVector4* position = &placement.mRow[3];
                psSetIdentity44Pairs(placement);
                characterGetAimPosition(weapons->mpOwner, position);
                sVector4 aim;
                static_cast<cOrderUnit*>(target)->getAimPoint(&aim, weapon, 0);
                psPairSumSq(psSubVec3KeepXy(&aim, &aim, position));
                normalize3(aim);
                psCopyVec4HiFirst(&placement.mRow[2], &aim);
                cross3(placement.mRow[0], placement.mRow[1], placement.mRow[2]);
                normalize3LengthSqLevel(placement.mRow[0]);
                cross3(placement.mRow[1], placement.mRow[2], placement.mRow[0]);
                result = weapons->mpOwner->canWeaponHitTarget(weapon, static_cast<cOrderUnit*>(target), &placement, 1);
            }
        }
        return result;
    }
    return 0;
}

// the weapon of the table that scores best against the object (distance held to the weapon's range), 0 for none
extern "C" cAttachedWeapon* weaponTableSelectWeaponForTarget(cWeaponTable* weapons, cReflect* object) {
    cAttachedWeapon* weapon;
    u32 noFlag8;
    bool above;
    cAttachedWeapon* best;
    u32 i;
    cOrderUnit* target = static_cast<cOrderUnit*>(object);
    if (!target) {
        return 0;
    }
    cAttachedWeapon* first = weapons->mpSlots[0].mpWeapon;
    if (!first) {
        return 0;
    }
    sVector4 offset = psSub3Pairs(weapons->mpOwner->mPosition, target->mPosition);
    f32 distanceSq = offset.x * offset.x + offset.z * offset.z;
    noFlag8 = ((first->mpInfo->mFlagsF4 >> 3) & 1) ^ 1;
    above = weaponGetEffectivenessAgainstTarget(first, target) > 0;
    best = 0;
    f32 bestScore = kLowestScore;
    for (i = 0; i < (u32)weapons->mCount; i++) {
        if (noFlag8 && above && i != 0) {
            continue;
        }
        weapon = slotWeapon(weapons, i);
        if (!weapon) {
            continue;
        }
        f32 rangeSq = weapon->mpInfo->mOptimumRange * weapon->mpInfo->mOptimumRange;
        f32 d = distanceSq - rangeSq;
        f32 score = weaponScoreTarget(weapon, weapons->mpOwner, target, 0, d >= 0.0f ? rangeSq : distanceSq);
        if (score > bestScore) {
            best = weapon;
            bestScore = score;
        }
    }
    return best;
}

// the action's flags test against the mask (the callers pass actionStackGetActionData's record, flags at +0x14)
extern "C" int weaponTableHasFlagInMask(const cWeaponTable* weapons, sActionData* action, u32 mask) {
    cOrderUnit* owner = weapons->mpOwner;
    if (unitIsCommandedByLocalPlayer(gPlayerControllers, owner)) {
        return 1;
    }
    if (!action) {
        return 0;
    }
    if ((mask & 1) && (action->mFlags & 1)) {
        return 1;
    }
    if ((mask & 2) && (action->mFlags & 2)) {
        return 1;
    }
    if ((mask & 4) && (action->mFlags & 4)) {
        return 1;
    }
    return 0;
}

// Whether the owner is a ground unit asked to stay near that has a current order
static inline bool weaponTableOwnerHasOrder(const cWeaponTable* weapons, bool near) {
    bool busy = false;
    bool ground = (!weapons->mpOwner->isKindOf(&cAirVehicle::sClass) && near) ? true : false;
    if (ground) {
        if (unitGetActions(unitOf(weapons->mpOwner))->mpCurrent) {
            busy = true;
        }
    }
    return busy;
}

// ... of kind 4 (a target order)
static inline bool weaponTableOwnerHasTargetOrder(const cWeaponTable* weapons, bool near) {
    bool attacking = false;
    if (weaponTableOwnerHasOrder(weapons, near)) {
        if (unitGetActions(unitOf(weapons->mpOwner))->mpCurrent->getOrderType() == 4) {
            attacking = true;
        }
    }
    return attacking;
}

// ... that has a capture point
static inline bool weaponTableOwnerIsCapturing(const cWeaponTable* weapons, bool near) {
    bool capturing = false;
    if (weaponTableOwnerHasTargetOrder(weapons, near)) {
        if (static_cast<cTargetOrder*>(unitGetActions(unitOf(weapons->mpOwner))->mpCurrent)->mpCapturePoint) {
            capturing = true;
        }
    }
    return capturing;
}

// Whether the weapon has any effect on the object, or the object's entry carries flag 4
static inline bool weaponIsUsableAgainst(cAttachedWeapon* weapon, cOrderUnit* object, u32 mask) {
    bool usable = true;
    if (weaponGetEffectivenessAgainstTarget(weapon, object) <= 0 && !(mask & 4)) {
        usable = false;
    }
    return usable;
}

// Whether the action takes objects the player may order the unit at (flag 1) and the unit is looking near itself
static inline bool weaponTableIsCommandedAt(sActionData* action, u32 mask, bool near) {
    bool commanded = false;
    bool free = action && (mask & 1);
    if (free && near) {
        commanded = true;
    }
    return commanded;
}

// The weapon's definition record
static inline sWeaponInfo* weaponInfoOf(cAttachedWeapon* weapon) {
    sWeaponInfo* info = weapon->mpInfo;
    return info;
}

// Whether the weapon's target mask allows the object (always for a unit no local player has)
static inline bool weaponTableMaskAllows(const cWeaponTable* weapons, cAttachedWeapon* weapon, cOrderUnit* object) {
    bool matches = true;
    if (unitHasLocalPlayer(unitOf(weapons->mpOwner))) {
        if (!(weaponInfoOf(weapon)->mFreeAttackFlags & object->getTargetClassMask())) {
            matches = false;
        }
    }
    return matches;
}

// The unit fires at what the mask allows, or at anything while it is capturing
static inline bool weaponTableMaskOrCaptureAllows(const cWeaponTable* weapons, cAttachedWeapon* weapon, cOrderUnit* object, bool capturing) {
    bool fire = true;
    if (!weaponTableMaskAllows(weapons, weapon, object) && !capturing) {
        fire = false;
    }
    return fire;
}

static inline bool weaponTableMayFireWeaponAt(const cWeaponTable* weapons, cAttachedWeapon* weapon, cOrderUnit* object, bool capturing) {
    return weaponTableMaskOrCaptureAllows(weapons, weapon, object, capturing);
}

static inline bool weaponTableMayFireAt(const cWeaponTable* weapons, cAttachedWeapon* weapon, cOrderUnit* object, bool capturing) {
    return weaponTableMayFireWeaponAt(weapons, weapon, object, capturing);
}

static inline cAttachedWeapon* slotWeaponAt(const cWeaponTable* weapons, u32 i) {
    cAttachedWeapon* weapon = weapons->mpSlots[i].mpWeapon;
    return weapon;
}

// the object in the unit's table that its weapons can fire at, found for the best score; the weapon that scores best goes to *weaponOut
// (a weapon already in *weaponOut is the only one tried). With a target, only objects around that target count; without one and with near, around the origin
extern "C" cOrderUnit* weaponTableFindBestTarget(cWeaponTable* weapons, cUnitObjectTable* objects, sActionData* action, cAttachedWeapon** weaponOut, sTargetRef* target, bool mode, bool near, sPlainVec4 origin) {
    if (!weapons->mpSlots[0].mpWeapon) {
        return 0;
    }
    cAttachedWeapon* bestWeapon;
    cOrderUnit* best = 0;
    bestWeapon = 0;
    f32 bestScore = kLowestScore;
    u32 noFlag8 = ((weapons->mpSlots[0].mpWeapon->mpInfo->mFlagsF4 >> 3) & 1) ^ 1;
    f32 limit = weapons->mpOwner->getSightRange();
    f32 ownerScale = weapons->mpOwner->getSightRange();
    f32 limitSq = ownerScale * limit;
    f32 retarget = weapons->mpOwner->getInfo()->mRetargetRange;
    f32 range = weapons->mpOwner->getInfo()->mRetargetRange;
    f32 retargetSq = range * retarget;
    sUnitObjectSearch search(objects, 0, 1, gWeaponTargetScanMask, -1.0f);
    for (; search.mIndex != -1; objectTableSearchNext(&search)) {
        cOrderUnit* object = searchObject(search);
        u32 mask = searchMask(search);
        sVector4 offset = psSub3Pairs(weapons->mpOwner->mPosition, object->mPosition);
        f32 distanceSq = lengthSqXZ(offset);
        if (mask == 1 && distanceSq > limitSq) {
            continue;
        }
        sVector4 toTarget = psSub3(*targetRefGetPosition(target), object->mPosition);
        f32 targetDistSq = lengthSqXZ(toTarget);
        sVector4 toOrigin = psSub3(reinterpret_cast<const sVector4&>(origin), object->mPosition);
        f32 originDistSq = lengthSqXZ(toOrigin);
        if (target && target->mSet) {
            cAttachedWeapon* current = unitSelectWeapon(weapons->mpOwner, 1);
            if (current) {
                f32 reachAround = target->mReachRadius + current->mpInfo->mMaxRange;
                if (targetDistSq > reachAround * reachAround) {
                    continue;
                }
            }
        } else if (near) {
            if (retargetSq > 0.0f && originDistSq > retargetSq) {
                continue;
            }
        }
        bool noteSet = false;
        if (mode == 1 && !near) {
            noteSet = true;
        }
        if (!object || !unitIsTargetableBy(object, noteSet, weapons->mpOwner, 0)) {
            continue;
        }
        mask = searchMask(search);
        bool commanded = weaponTableIsCommandedAt(action, mask, near);
        bool hostile = weaponTableIsOfferedInPersonalSpace(weapons, action, object);
        if (!commanded && !hostile && !weaponTableHasFlagInMask(weapons, action, mask)) {
            continue;
        }
        bool above = weaponGetEffectivenessAgainstTarget(weapons->mpSlots[0].mpWeapon, object) > 0;
        f32 reach = 0.0f;
        if (target && target->mSet) {
            reach = maxf(psSqrtNewton(targetDistSq) - target->mReachRadius, 0.0f);
        } else if (near && retargetSq > 0.0f) {
            reach = psSqrtNewton(originDistSq);
        }
        bool done = false;
        for (u32 i = 0; i < (u32)weapons->mCount && !done; i++) {
            if (noFlag8 && above && i != 0) {
                done = true;
                continue;
            }
            if (i != 0) {
                if (near == 1 || (weapons->mpOwner->getGroupType() != 7 && weapons->mpOwner->getGroupType() != 11)) {
                    done = true;
                    continue;
                }
            }
            cAttachedWeapon* weapon = slotWeaponAt(weapons, i);
            if (!weapon) {
                continue;
            }
            bool usable = weaponIsUsableAgainst(weapon, object, mask);
            bool capturing = weaponTableOwnerIsCapturing(weapons, near);
            bool fire = weaponTableMayFireAt(weapons, weapon, object, capturing);
            if (i != 0 || (usable && fire)) {
                if (!*weaponOut || *weaponOut == weapon) {
                    f32 range = maxByDifference(weapon->mpInfo->mMinRange, reach);
                    f32 score = weaponScoreTarget(weapon, weapons->mpOwner, object, 0, range * range);
                    if (score > bestScore) {
                        bestScore = score;
                        bestWeapon = weapon;
                        best = object;
                    }
                }
            }
        }
    }
    *weaponOut = bestWeapon;
    return best;
}

// reads the target of each slot after the first from the list of net ids (0xFF: none)
extern "C" void weaponTableReadSlotTargetIds(cWeaponTable* weapons, const sNetByteList* targets) {
    for (u32 i = 1; i < (u32)weapons->mCount; i++) {
        sWeaponSlot* slot = &weapons->mpSlots[i];
        if (!slot->mpWeapon || weaponTableIsWeaponSkippedForRange(weapons, slot->mpWeapon)) {
            continue;
        }
        if (!slot->mpMount || !seatIsOccupied(slot->mpMount)) {
            continue;
        }
        u8 id = targets->mTargetIds[clampInt(i - 1, 0, 8)];
        if (id == 0xFF) {
            slot->mpTarget = 0;
            slot->mTargetScore = 0.0f;
            slot->mShotCount = 0;
            slot->mHitCount = 0;
            slot->mWaitUntil = 0.0f;
            slot->mbOpenForTarget = 0;
        } else {
            cOrderUnit* target = reinterpret_cast<cOrderUnit*>(gGame.mpSession->mpMessages->getObject(id));
            if (target != slot->mpTarget) {
                slot->mShotCount = 0;
                slot->mHitCount = 0;
                slot->mWaitUntil = 0.0f;
            }
            slot->mpTarget = target;
            slot->mTargetScore = 1000.0f;
            slot->mbOpenForTarget = 0;
        }
    }
}

// writes the net id of the target of each slot after the first into the list (0xFF: none)
extern "C" void weaponTableWriteSlotTargetIds(cWeaponTable* weapons, sNetByteList* targets) {
    for (u32 i = 1; i < (u32)weapons->mCount; i++) {
        sWeaponSlot* slot = &weapons->mpSlots[i];
        if (!slot->mpWeapon || weaponTableIsWeaponSkippedForRange(weapons, slot->mpWeapon)) {
            continue;
        }
        if (slot->mpMount && !seatIsOccupied(slot->mpMount)) {
            continue;
        }
        if (slot->mpTarget) {
            netByteListSetId(targets, i - 1, slot->mpTarget);
        } else {
            netByteListSet(targets, i - 1, 0xFF);
        }
    }
}

extern "C" void weaponTableIncrementWeaponCounter(cWeaponTable* weapons, int, cAttachedWeapon* weapon) {
    for (u32 i = 0; i < (u32)weapons->mCount; i++) {
        sWeaponSlot* slot = &weapons->mpSlots[i];
        cAttachedWeapon* slotWeapon = slot->mpWeapon;
        if (weapon && slotWeapon == weapon && slot->mTargetBits) {
            slot->mHitCount++;
        }
    }
}

extern "C" void weaponTableBlockAllFiring(cWeaponTable* weapons) {
    weapons->mbFiringAllowed = 0;
    for (u32 i = 0; i < (u32)weapons->mCount; i++) {
        cAttachedWeapon* weapon = weapons->mpSlots[i].mpWeapon;
        if (weapon) {
            weapon->mbFiringBlocked = 1;
        }
    }
}

extern "C" void weaponTableAllowAllFiring(cWeaponTable* weapons) {
    weapons->mbFiringAllowed = 1;
    for (u32 i = 0; i < (u32)weapons->mCount; i++) {
        cAttachedWeapon* weapon = weapons->mpSlots[i].mpWeapon;
        if (weapon) {
            weapon->mbFiringBlocked = 0;
        }
    }
}

extern "C" int weaponsCanAnyTurnToTarget(cWeaponTable* weapons, void* object) {
    for (u32 i = 0; i < (u32)weapons->mCount; i++) {
        cAttachedWeapon* weapon = weapons->mpSlots[i].mpWeapon;
        if (weapon && weaponCanTurnToTarget(weapon, object) == 1u) {
            return 1;
        }
    }
    return 0;
}

extern "C" int weaponTableFindFirstSlotTarget(cWeaponTable* weapons, s16* index) {
    for (u32 i = 0; i < (u32)weapons->mCount; i++) {
        sWeaponSlot* slot = &weapons->mpSlots[i];
        if (slot->mpWeapon && slot->mTargetBits) {
            *index = i;
            return slot->mTargetBits;
        }
    }
    return 0;
}

extern "C" cAttachedWeapon* weaponTableGetWeapon(cWeaponTable* weapons, int index) {
    return weapons->mpSlots[index].mpWeapon;
}

extern "C" int weaponsAreEffectiveAgainst(cWeaponTable* weapons, void* object) {
    return object == 0 ? 1 : weaponGetEffectivenessAgainstTarget(unitSelectWeaponForTarget(weapons->mpOwner, 1, object), object) > 0;
}
