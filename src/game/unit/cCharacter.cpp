// The command centre of a unit, the state object cBuildingNetState, the reflection functions of
// cMeleeHitReactionData, cCharacterBase, cCharacter and cCharacter's own slots.
#include "game/cObject.h"
#include "game/cMeleeHitReactionData.h"
#include "game/cCharacterBase.h"
#include "game/cCharacter.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/cMemTag.h"
#include "game/cObjectCreateArgs.h"
#include "game/cReflectionManager.h"
#include "game/cJoint.h"
#include "game/cCharacterMovementController.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/zoneProjection.h"
#include "game/frame_time.h"
#include "game/net/cActionStack.h"
#include "game/net/cPushMessage.h"
#include "game/net/cSteepSlopeMessage.h"
#include "game/cBuildingNetState.h"
#include "game/cUnitBrain.h"
#include "game/cFollowLink.h"
#include "game/cCharacterNetState.h"
#include "game/cWaterVehicleSounds.h"
#include "game/net/sProbe.h"
#include "game/msl_math_calls.h"
#include "game/net/game_globals.h"
#include "game/net/cOrder.h"
#include "game/cWaterVehicle.h"
#include "game/cWaterVehicleBase.h"
#include "game/unit_state_calls.h"
#include "game/cVehicle.h"
#include "game/cBuilding.h"
#include "game/cCapturePoint.h"
#include "game/cObjectiveMarker.h"
#include "game/cAnimatedModel.h"
#include "game/cNodeHierarchy.h"
#include "game/cUnit.h"
#include "game/sActionData.h"
#include "game/cUnitBase.h"
#include "game/sRadioId.h"
#include "game/findObject.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/sPlainVec4.h"
#include "game/cUnitObjectTable.h"
#include "game/net/cOrderUnit.h"
#include "game/net/cAttachedWeapon.h"
#include "game/net/cPlayerController.h"
#include "game/net/cTargetOrder.h"
#include "game/net/cSubmarineDiveOrder.h"
#include "game/net/cTakePickupOrder.h"
#include "game/net/cTakeCoverOrder.h"
#include "game/net/cNetBuildingStateMessage.h"
#include "game/net/sUnitProfile.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cGame.h"
#include "game/cWeaponTable.h"
#include "game/net/relation_calls.h"
#include "game/cCompoundFileLoader.h"
#include "game/cWorld.h"
#include "game/cCamera.h"
#include "game/cProbeHit.h"
#include "game/cPhysicsObject.h"
#include "game/cDamagedMessage.h"
#include "game/cTroopVoicePlayer.h"
#include "game/net/cMsgQueue.h"
#include "game/net/event_ids.h"
#include "game/net/cDrowningMessage.h"
#include "game/cSceneRenderer.h"
#include "game/cViewer.h"
#include "game/cPolynode.h"
#include "game/cMatrix4x4.h"
#include "game/cMovingUnit.h"
#include "game/cProjectile.h"
#include "game/sProjectileBase.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/sWeaponBase.h"
#include "game/cWeapon.h"
#include "game/cWaypoint.h"
#include "game/cSeatList.h"
#include "game/cDodgeOrder.h"
#include "game/net/cFollowWaypointOrder.h"
#include "game/net/cRemoteCharacterOrder.h"
#include "game/net/cWaitOrder.h"
#include "game/net/cStopAndGuardOrder.h"
#include "game/fastSqrt.h"
#include "game/sSegment.h"
#include "game/sVectorXZ.h"
#include "game/cSeatBase.h"
#include "game/sU8ColorInit.h"
#include "game/net/cAIDodgeMessage.h"
#include "game/net/cMsgNode.h"
#include "game/cNodeHierarchyResource.h"
#include "game/cTequilaEffectResource.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cSVector4PropertyDef.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cFlagsDescriptor.h"
#include "game/cFlagValue.h"
#include "game/cPropertyGroup.h"
#include "game/cFxStringBuf.h"
#include "game/ReflectObject.h"
#include "game/cClassDescriptor.h"
#include "game/cPickup.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/fxMath.h"
#include "game/cModelInstance.h"
#include "game/cWorldObject.h"
#include "game/cLevelLoader.h"
#include "game/cUnitNetSender.h"
#include "game/cWorldQuadtree.h"
#include "game/cArmyAllegiance.h"
#include "game/soundEngine.h"
#include "game/cExplosion.h"

// normalizeXyz (include/game/zoneProjection.h) for characterAimAtUnitInFront: the root through vecLength
static inline void normalizeXyzNewton(sVector4& v) {
    divideXyz(v, vecLength(&v));
}

// v scaled to length 1, for an assignment
static inline const sVector4& normalizedXyz(sVector4& v) {
    divideXyz(v, vecLength(&v));
    return v;
}

struct sTreeNode;

extern "C" {
int unitCanTakePickup(cOrderUnit* unit, cOrderUnit* object);
int unitQueueVoiceForThreatKind(cOrderUnit* unit, int value);
int unitCanFireSelectedWeapon(cOrderUnit* unit);
int unitIsCharacterWithMeleeWeapon(cOrderUnit* unit);
int unitIsActive(cUnit* unit);
int weaponTurnTowardTarget(cAttachedWeapon* weapon, cWorldObject* target);
int unitIsCommandedByLocalPlayer(cPlayerControllers* players, cUnit* unit);
void unitSetDrawColour(cUnit* unit, int);
void unitClearTargetTables(cOrderUnit* unit);
void modelDrawJoints(cAnimatedModel* model, bool (*filter)(sTreeNode*), void* data);
void polynodeSetDisplayListCommand(cPolynode* node, int lines);
void unitStartDamageFlash(cUnit* unit, f32 damage);
void unitStartPlayerRumble(cPhysicsObject* unit, f32 strength);                              // as physics_calls.h (rumbles the driver's pad)
void unitSetVelocity(cPhysicsObject* unit, const sVector4* velocity);                 // as physics_calls.h
void unitSetAngularVelocity(cPhysicsObject* unit, const sVector4* angularVelocity);          // as physics_calls.h
void unitSetRotationAngles(cPhysicsObject* unit, const sVector4* angles);                   // as physics_calls.h
int unitGetAttackStyle(cOrderUnit* unit);
cActionStack* unitGetActions(cOrderUnit* unit);                                 // the unit's action stack
cWeaponTable* unitGetWeapons(cOrderUnit* unit);
int unitActionHasFlags(cOrderUnit* unit, int flag);
int weaponGetEffectivenessAgainstTarget(cAttachedWeapon* weapon, cOrderUnit* object);
int weaponIsEffectiveAgainstTarget(cAttachedWeapon* weapon, cOrderUnit* object);
cPlayerController* unitFindLocalPlayer(cOrderUnit* unit);
void __ct__16cUnitObjectTableFP5cUnit(void* self, cUnit* owner);
void __ct__17cUnitBrainCommandFP5cUnit(void* self, cUnit* owner);                // (cAirVehicleControls)
cTakePickupOrder* __ct__16cTakePickupOrderFP10cOrderUnitP10cOrderUnitf(void* self, cOrderUnit* owner, cOrderUnit* target, f32 height);
cSubmarineDiveOrder* __ct__19cSubmarineDiveOrderFP10cOrderUnitUc(void* self, cOrderUnit* owner, u8 dive);
cTakeCoverOrder* __ct__15cTakeCoverOrderFP10cOrderUnitPC8sVector4P10cOrderUnitPC9cObjectId(void* self, cOrderUnit* owner, const sVector4* spot,
                                                                                  cOrderUnit* object, const cObjectId* id);
cOrder* __ct__13cRegroupOrderFP10cOrderUnitP10cOrderUnitP10cOrderUnit(void* self, cOrderUnit* owner, cOrderUnit* object, cOrderUnit* threat);   // (cRegroupOrder)
int seatHasNoExit(cOrderUnit* seat);                                          // cOccupySeatOrder declares it so
void onLevelLoaded__5cUnitFv(cUnit* unit);                                              // cUnit::onLevelLoaded
void onLevelStart__5cUnitFv(cUnit* unit);                                              // cUnit::onLevelStart
int unitHasLocalPlayer(cUnit* unit);
cUnit* unitFindCoverAgainst(cUnit* unit, const sVector4* position);                  // cUnit
}

extern f32 gGameTime;                    // the game time
f32 gDyingTimerLimit = 3.0f;                    // updateDying: the time a character's timer runs to
extern bool gCharacterAnimUpdateLod;        // characterSetAnimUpdateLod sets it (character animation update LOD)
s32 gStaggeredUpdateInterval = 2;                    // onUpdate: the frame interval of the staggered update (2)
f32 kJumpRiseBlockedRatio = 0.9f;                    // onUpdate: 0.9
f32 kDrownPulsePhaseStep = 0.25f;                    // onUpdate: 0.25
extern u32 gGameFrame;                    // the frame counter
extern s8 gDrowningMessageTypeIdGuard;                     // guard and id of the message (cWaterVehicle)
extern s32 gDrowningMessageTypeId;
// the type ids and guards of the messages and
s32 gPushMessageTypeId;
s8 gPushMessageTypeIdGuard;
s32 gSteepSlopeMessageTypeId;
s8 gSteepSlopeMessageTypeIdGuard;

static inline cUnit* asUnit(cOrderUnit* unit) {
    return static_cast<cUnit*>(static_cast<cReflect*>(unit));
}

static inline cOrderUnit* asSlots(cUnit* unit) {
    return static_cast<cOrderUnit*>(static_cast<cReflect*>(unit));
}

cUnitBrain::cUnitBrain(cOrderUnit* owner)
    : mpOwner(owner), mMovement(asUnit(owner)), mAnimation(asUnit(owner)), mWeapons(owner, 10) {
    __ct__16cUnitObjectTableFP5cUnit(mObjects.get(), asUnit(owner));
    __ct__17cUnitBrainCommandFP5cUnit(mCommand.get(), asUnit(owner));
    mbActive = 1;
    mCreationTime = 0.0f;
    mCreationTime = gGameTime;
}

// ~cWeaponTable, the weapons member's inline destructor

extern "C" void unitStartAction(cUnitBrain* brain, cOrder* action) {
    bool hasRun = brain->mActions.mLastUpdateTime >= 0.0f;
    if (!hasRun && brain->mActions.mpCurrent == 0) {
        actionStackPushAction(&brain->mActions, action);
    }
    objectTableReset(brain->mObjects.get());
}

extern "C" void unitUpdateActions(cUnitBrain* brain) {
    if (!brain->mpOwner->mRemote && objectIsLive(reinterpret_cast<cObject*>(brain->mpOwner)) && !(brain->mpOwner->mFlags2E8 & 1)
        && (!brain->mpOwner->getSeats() || brain->mpOwner->getSeats()->hasDriver())) {
        objectTableUpdate(brain->mObjects.get());
    }
    actionStackUpdate(&brain->mActions, asUnit(brain->mpOwner));
    if (objectIsLive(reinterpret_cast<cObject*>(brain->mpOwner)) && !(brain->mpOwner->mFlags2E8 & 1)
        && (!brain->mpOwner->getSeats() || brain->mpOwner->getSeats()->hasDriver())) {
        brain->mWeapons.updateTargeting();
    }
}

extern "C" void unitRestartActions(cUnitBrain* brain) {
    cOrder* order = brain->mpOwner->createDefaultOrder(0);
    actionStackPopAll(&brain->mActions, &brain->mActions);
    actionStackPushAction(&brain->mActions, order);
}

// the same as
extern "C" void unitRestartActionsForRemote(cUnitBrain* brain) {
    cOrder* order = brain->mpOwner->createDefaultOrder(0);
    actionStackPopAll(&brain->mActions, &brain->mActions);
    actionStackPushAction(&brain->mActions, order);
}

static inline bool isUsable(cReflect* object) {
    bool usable = false;
    if (object) {
        if (objectIsLive(reinterpret_cast<cObject*>(object))) {
            usable = true;
        }
    }
    return usable;
}

extern "C" int brainEngageThreat(cUnitBrain* brain, sActionData* action, sTargetRef* target) {
    cOrderUnit* threat;
    f32 elapsed = gGameTime - brain->mCreationTime;
    if (elapsed < brain->mpOwner->getRetargetTime()) {
        return 0;
    }
    int canShoot = unitCanFireSelectedWeapon(brain->mpOwner);
    int canHide = unitIsCharacterWithMeleeWeapon(brain->mpOwner);
    int alerted = brain->mpOwner->getAlertState();
    bool found = false;
    if (target->mpObject) {
        if (!isUsable(target->mpObject)) {
            targetRefClear(target);
        }
    }
    threat = 0;
    unitSelectWeapon(brain->mpOwner, 1);
    cAttachedWeapon* weapon = 0;
    if (canShoot) {
        threat = weaponTableFindBestTarget(unitGetWeapons(brain->mpOwner), unitGetObjectTable(brain->mpOwner), action, &weapon, target, 0, 0, reinterpret_cast<const sPlainVec4&>(gOrigin));
    }
    if (!threat && alerted) {
        threat = brain->mpOwner->findResponsibleUnit(target->mpObject);
    }
    if (!threat) {
        return 0;
    }
    if (unitOwnersAreHostile(reinterpret_cast<cNetObject*>(threat), reinterpret_cast<cNetObject*>(brain->mpOwner))) {
        unitQueueVoiceForThreatKind(brain->mpOwner, threat->getGroupType());
    }
    if (canShoot && weapon) {
        sWeaponInfo* info = weapon->mpInfo;
        if (info) {
            sVector4 toTarget = psSub3Pairs(*targetRefGetPosition(target), threat->mPosition);
            f32 distanceSq = toTarget.x * toTarget.x + toTarget.z * toTarget.z;
            f32 reach = (info->mMaxRange + brain->mpOwner->getInfo()->mDefensiveRadius) * (info->mMaxRange + brain->mpOwner->getInfo()->mDefensiveRadius);
            bool inReach = distanceSq < reach;
            if (inReach) {
                found = true;
            }
        }
    }
    if (canHide) {
        sProfileRange* range = brain->mpOwner->getTypeData()->mpMeleeCombat;
        if (range) {
            f32 distanceSq = psLengthSq3(&psSub3Pairs(brain->mpOwner->mPosition, threat->mPosition));
            bool inRange = distanceSq < range->mReach * range->mReach;
            if (inRange) {
                found = true;
            }
        }
    }
    if (alerted) {
        found = true;
    }
    if (!found) {
        return 0;
    }
    return brainPushAttackOrder(brain, threat, target, 0);
}

// the order list the unit is in
static inline cFollowLink& orderLink(cUnitBrain* brain) {
    return brain->mpOwner->mOrderLink;
}

static inline void leaveOrderList(cUnitBrain* brain) {
    if (orderLink(brain).getLinkKind()) {
        orderLink(brain).disband();
    }
}

extern "C" int brainPushAttackOrder(cUnitBrain* brain, cOrderUnit* object, sTargetRef* target, int mode) {
    cReflect* targetUnit = 0;
    if (target && target->mpObject && target->mpObject->isKindOf(&cUnit::sClass)) {
        targetUnit = target->mpObject;
    }
    leaveOrderList(brain);
    bool locked = false;
    if (brain->mpOwner->isKindOf(&cCharacter::sClass) && brain->mpOwner->getTypeData()->mMeleeWeapon) {
        locked = true;
    }
    int kind = 3;
    if (mode) {
        kind = 2;
    }
    cTargetOrder* order = 0;
    if (!locked) {
        order = static_cast<cTargetOrder*>(brain->mpOwner->createAttackOrder(object, kind, 0));
        if (order && !mode && !unitGetAttackStyle(brain->mpOwner)) {
            if (targetUnit) {
                orderSetSecondTarget(order, targetUnit, brain->mpOwner->getInfo()->mDefensiveRadius);
            } else if (target) {
                f32 radius = brain->mpOwner->getInfo()->mDefensiveRadius;
                targetRefSetPosition(&order->mTarget50, targetRefGetPosition(target), radius);
            } else {
                targetRefSetPosition(&order->mTarget50, &brain->mpOwner->mPosition, brain->mpOwner->getInfo()->mDefensiveRadius);
            }
        }
    }
    if (order) {
        actionStackPushAction(unitGetActions(brain->mpOwner), order);
        brain->mpOwner->queueVoice(4);
        return 1;
    }
    return 0;
}

extern "C" int brainCheckPickupsAndMarkers(cUnitBrain* brain, sActionData* action) {
    cOrderUnit* owner = brain->mpOwner;
    sUnitObjectSearch search(unitGetObjectTable(owner), 0, 0x14, 1, -1.0f);
    if (search.mIndex == -1) {
        return 0;
    }
    for (objectTableSearchFirst(&search); search.mIndex != -1; objectTableSearchNext(&search)) {
        sUnitObjectEntry* entry = search.current();
        cOrderUnit* object;
        if (entry) {
            object = static_cast<cOrderUnit*>(entry->mpObject);
        } else {
            object = 0;
        }
        if (action && (action->mFlags & 0x400) && object->isKindOf(&cPickup::sClass) && unitCanTakePickup(brain->mpOwner, object)) {
            leaveOrderList(brain);
            void* memory = actionHeapAlloc(0x50);
            cTakePickupOrder* order = static_cast<cTakePickupOrder*>(memory);
            if (memory) {
                order = __ct__16cTakePickupOrderFP10cOrderUnitP10cOrderUnitf(memory, brain->mpOwner, object, 0.0f);
            }
            actionStackPushAction(unitGetActions(brain->mpOwner), order);
            brain->mpOwner->mUnitInstanceFlags &= ~1;
            return 1;
        }
        if (object->isKindOf(&cObjectiveMarker::sClass)) {
            cPlayerController* controller = unitFindLocalPlayer(brain->mpOwner);
            if (controller) {
                cOrderUnit* ownUnit = controller->mpOwnUnit;
                cObjectiveMarker* marker = static_cast<cObjectiveMarker*>(static_cast<cReflect*>(object));
                if (!marker->mbTriggered && ownUnit && unitOwnersAreAllied(reinterpret_cast<cNetObject*>(brain->mpOwner), reinterpret_cast<cNetObject*>(ownUnit))) {
                    brain->mpOwner->queueVoice(12);
                    marker->mbTriggered = 1;
                }
            }
        }
    }
    return 0;
}

static inline cOrder* currentOfS3(const cUnitBrain* brain) { return brain->mActions.mpCurrent; }

// a table entry by its byte offset
static inline cUnit* unitAtOffset(cTimedUnitList& table, u32 offset) {
    return ((sTimedUnitEntry*)((u8*)table.mEntries + offset))->mpUnit;
}

extern "C" int brainReactToThreat(cUnitBrain* brain) {
    cAttachedWeapon* weapon;
    u32 offset;
    sWeaponInfo* info;
    cAttachedWeapon* otherWeapon;
    cTakeCoverOrder* coverOrder;
    u32 i;
    if (brain->mpOwner->mAttackers.mCount == 0) {
        return 0;
    }
    sVector4 spot;
    int index;
    cOrder* current = currentOfS3(brain);
    int kind = 0;
    if (current) {
        kind = current->getOrderType();
    }
    cOrderUnit* threat = 0;
    weapon = unitSelectWeapon(brain->mpOwner, 1);
    f32 weaponReachSq = 0.0f;
    if (weapon) {
        if (kind == 9) {
            f32 reach = weapon->mpInfo->mMaxRange;
            weaponReachSq = reach * reach;
        } else {
            info = weapon->mpInfo;
            weaponReachSq = (info->mMaxRange + brain->mpOwner->getInfo()->mDefensiveRadius) * (info->mMaxRange + brain->mpOwner->getInfo()->mDefensiveRadius);
        }
    }
    for (u32 i = 0; i < 8 && !threat; i++) {
        offset = (u16)i * sizeof(sTimedUnitEntry);
        cOrderUnit* seen = asSlots(unitAtOffset(brain->mpOwner->mAttackers, offset));
        if (seen) {
            f32 distanceSq = 0.0f;
            if (current) {
                sVector4 toSeen = psSub3Pairs(seen->mPosition, *targetRefGetPosition(&current->mTarget));
                distanceSq = lengthSqXZ(toSeen);
            }
            if (weapon && weaponGetEffectivenessAgainstTarget(weapon, seen) > 0 && distanceSq < weaponReachSq) {
                continue;
            }
            threat = asSlots(unitAtOffset(brain->mpOwner->mAttackers, offset));
        }
    }
    if (!threat) {
        return 0;
    }
    int isVehicle = brain->mpOwner->isKindOf(&cVehicle::sClass);
    if (!isVehicle) {
        f32 maxRange = brain->mpOwner->getInfo()->mAllyRegroupRadius;
        f32 minRange = brain->mpOwner->getInfo()->mAllySupportRadius;
        cOrderUnit* best = 0;
        f32 bestDistanceSq = 3.402823466e+38f;
        for (i = 0; i < 8; i++) {
            cOrderUnit* other = asSlots(threat->mAttackers.mEntries[(u16)i].mpUnit);
            if (other && !unitOwnersAreHostile(reinterpret_cast<cNetObject*>(other), reinterpret_cast<cNetObject*>(brain->mpOwner))) {
                otherWeapon = unitSelectWeapon(other, 1);
                if (otherWeapon && weaponIsEffectiveAgainstTarget(otherWeapon, threat)) {
                    if (unitActionHasFlags(brain->mpOwner, 0x100)) {
                        sVector4 offset = psSub3Pairs(other->mPosition, brain->mpOwner->mPosition);
                        f32 distanceSq = lengthSqXZ(offset);
                        cNodeHierarchy* otherModel = other->getModel()->mpResource;
                        cNodeHierarchy* ownerModel = brain->mpOwner->getModel()->mpResource;
                        f32 sizes = ownerModel->mSize + otherModel->mSize;
                        f32 nearLimit = (minRange + sizes) * (minRange + sizes);
                        if (distanceSq < nearLimit) {
                            return 0;
                        }
                        f32 farLimit = (maxRange + sizes) * (maxRange + sizes);
                        if (distanceSq < farLimit && distanceSq < bestDistanceSq) {
                            if (!best || !other->isKindOf(&cBuilding::sClass) || best->isKindOf(&cBuilding::sClass) == 1) {
                                bestDistanceSq = distanceSq;
                                best = other;
                            }
                        }
                    } else {
                        sVector4 offset = psSub3Pairs(other->mPosition, threat->mPosition);
                        if (lengthSqXZ(offset) < otherWeapon->mpInfo->mMaxRange) {
                            return 0;
                        }
                    }
                }
            }
        }
        if (best) {
            if (unitActionHasFlags(brain->mpOwner, 0x100)) {
                leaveOrderList(brain);
                void* memory = actionHeapAlloc(0x58);
                cOrder* order = static_cast<cOrder*>(memory);
                if (memory) {
                    order = __ct__13cRegroupOrderFP10cOrderUnitP10cOrderUnitP10cOrderUnit(memory, brain->mpOwner, best, threat);
                }
                if (order) {
                    actionStackPushAction(&brain->mActions, order);
                    return 1;
                }
            } else {
                return 0;
            }
        }
    }
    if (!isVehicle) {
        if (unitActionHasFlags(brain->mpOwner, 0x800)) {
            cReflect* obstacle = coverFindSpotBehindObstacle(brain->mpOwner, threat, &spot);
            if (obstacle) {
                leaveOrderList(brain);
                void* memory = actionHeapAlloc(0x88);
                coverOrder = static_cast<cTakeCoverOrder*>(memory);
                if (memory) {
                    cObjectId id;
                    id.mValue = obstacle->mId;
                    coverOrder = __ct__15cTakeCoverOrderFP10cOrderUnitPC8sVector4P10cOrderUnitPC9cObjectId(memory, brain->mpOwner, &spot, threat, &id);
                }
                if (coverOrder) {
                    brain->mpOwner->queueVoice(0x2A);
                    actionStackPushAction(&brain->mActions, coverOrder);
                    return 1;
                }
            }
        }
    }
    if (!unitCanFireSelectedWeapon(brain->mpOwner)) {
        return 0;
    }
    if (kind == 4) {
        return 0;
    }
    int mode = 1;
    if (kind == 9) {
        if (brain->mpOwner->getGroupType() == 7 && threat->isKindOf(&cWaterVehicle::sClass)) {
            mode = 0;
        } else {
            return 0;
        }
    }
    index = 0;
    if (unitActionHasFlags(brain->mpOwner, 2)) {
        cObjectId target;
        actionStackGetAttackTarget(&target, unitGetActions(brain->mpOwner), &index);
        if ((s32)target.mValue == gNoObject[0]) {
            leaveOrderList(brain);
            return brainPushAttackOrder(brain, threat, 0, mode);
        }
    }
    return 0;
}

// the submarine is under water
static inline bool isSubmerged(cWaterVehicle* submarine) {
    return submarine->mSubmerged > 0.9f;
}

extern "C" int unitChooseSubmarineDiveOrSurface(cUnitBrain* brain, cReflect* other) {
    f32 airToDive = 0.05f;
    f32 airToSurface = 0.02f;
    if (brain->mpOwner->isKindOf(&cWaterVehicle::sClass)) {
        cWaterVehicle* submarine = static_cast<cWaterVehicle*>(static_cast<cReflect*>(brain->mpOwner));
        cSubmarineDiveOrder* order = 0;
        bool surface = false;
        if (other && other->isKindOf(&cWaterVehicle::sClass)) {
            cWaterVehicle* otherSubmarine = static_cast<cWaterVehicle*>(static_cast<cReflect*>(other));
            if (isSubmerged(otherSubmarine) == 1 && (submarine->mBase->mWaterVehicleFlags & 1) && !isSubmerged(submarine)
                && submarine->getAir() > airToDive) {
                if (waterVehicleCanDive(submarine)) {
                    void* memory = actionHeapAlloc(0x60);
                    if (memory) {
                        memory = __ct__19cSubmarineDiveOrderFP10cOrderUnitUc(memory, brain->mpOwner, 1);
                    }
                    order = static_cast<cSubmarineDiveOrder*>(memory);
                }
            } else if (!isSubmerged(otherSubmarine) && isSubmerged(submarine) == 1) {
                surface = true;
            }
        }
        if (!other) {
            if (submarine->getAir() < airToSurface) {
                surface = true;
            }
        }
        if (surface) {
            if (waterVehicleCanSurface(submarine)) {
                void* memory = actionHeapAlloc(0x60);
                if (memory) {
                    memory = __ct__19cSubmarineDiveOrderFP10cOrderUnitUc(memory, brain->mpOwner, 0);
                }
                order = static_cast<cSubmarineDiveOrder*>(memory);
            }
        }
        if (order) {
            leaveOrderList(brain);
            actionStackPushAction(unitGetActions(brain->mpOwner), order);
            return 1;
        }
    }
    return 0;
}

extern "C" void objectStateFillMessage(cBuildingNetState* state, cNetBuildingStateMessage* message) {
    message->mObjectId = state->mpOwner->mObjectId;
    int kind = unitIsActive(state->mpOwner) ? state->mValueKind : 3;
    message->mMode = kind;
    switch (state->mValueKind) {
    case 0:
        break;
    case 1: {
        cReflect* object = findObject(*reinterpret_cast<cObjectId*>(&state->mObjectId));
        if (object) {
            message->mTargetObjectId = static_cast<cOrderUnit*>(object)->mUnitNumber;
        } else {
            message->mTargetObjectId = 0xFF;
        }
        break;
    }
    case 2:
        message->mElevation = state->mFloatValue;
        message->mYaw = state->mYaw;
        break;
    }
    message->mHealthStep = unitGetHealthSteps(state->mpOwner, 15);
    message->mbFiredThisFrame = state->mbFiredThisFrame;
    if (state->mpOwner->isKindOf(&cCapturePoint::sClass)) {
        cCapturePoint* capturePoint = static_cast<cCapturePoint*>(state->mpOwner);
        message->mbCapturePoint = 1;
        f32 height = capturePoint->mFlagHeight;
        f32 heightMax = capturePoint->mFlagHeightMax;
        message->mFlagHeightPercent = (u8)(100.0f * height / heightMax + 0.5f);
        message->mHolderArmy = capturePointGetHolderArmy(capturePoint);
    } else {
        message->mbCapturePoint = 0;
        stateFillMessageBytes(state, &message->mSlotTargetIds);
    }
    message->mSequence = state->mpOwner->mSpawnCounter;
}

// the byte lists are equal when the counts are and the first count bytes are
static inline bool sameBytes(const sNetByteList& a, const sNetByteList& b) {
    bool equal = a.mCount == b.mCount;
    for (int i = 0; i < (int)a.mCount; i++) {
        equal &= a.mTargetIds[i] == b.mTargetIds[i];
    }
    return equal;
}

// the fields of the state message that are compared (not the word at +8)
static inline bool sameMessage(const cNetBuildingStateMessage& a, const cNetBuildingStateMessage& b) {
    bool equal = a.mYaw == b.mYaw;
    equal &= a.mbCapturePoint == b.mbCapturePoint;
    equal &= a.mFlagHeightPercent == b.mFlagHeightPercent;
    equal &= a.mHolderArmy == b.mHolderArmy;
    equal &= sameBytes(a.mSlotTargetIds, b.mSlotTargetIds);
    bool base = (a.mMode == b.mMode) & (a.mElevation == b.mElevation);
    base &= a.mTargetObjectId == b.mTargetObjectId;
    base &= a.mHealthStep == b.mHealthStep;
    base &= a.mbFiredThisFrame == b.mbFiredThisFrame;
    base &= a.mSequence == b.mSequence;
    base &= a.mObjectId == b.mObjectId;
    equal &= base;
    return equal;
}

// slot 7: the message goes out every call; mUnchangedSendCount counts the calls since it last changed
void cBuildingNetState::sendState() {
    cNetBuildingStateMessage message;
    objectStateFillMessage(this, &message);
    if (gGame.mIsNetworkGame) {
        message.dispatch(gGame.mpSession->mpMessages);
    }
    bool unchanged = sameMessage(mMessage, message);
    if (unchanged) {
        mUnchangedSendCount++;
    } else {
        mMessage = message;   // the implicit operator= (cMotionNetSender::sendMotion's form)
        mUnchangedSendCount = 0;
    }
}

// slot 3: 0.5, doubled once per call since the message last changed, at most 3
f32 cBuildingNetState::getStateSendInterval(int) {
    f32 interval = 0.5f;
    cNetBuildingStateMessage message;
    objectStateFillMessage(this, &message);
    bool unchanged = sameMessage(message, mMessage);
    if (unchanged) {
        for (u32 i = 0; i < mUnchangedSendCount; i++) {
            interval *= 2.0f;
            if (interval > 3.0f) {
                return 3.0f;
            }
        }
    }
    return interval;
}

void cBuildingNetState::sendMotion() {
}

cBuildingNetState::~cBuildingNetState() {
}

typedef cMeleeHitReactionData cMelee;

REFLECT_REGISTER_PROPERTY(cMelee)

REFLECT_SAVE(cMelee)

REFLECT_CREATE(cMelee)

REFLECT_ISKINDOF(cMelee, cEntity)

REFLECT_RESOLVE(cMeleeHitReactionData, cEntity)

// getClass, getClassName
REFLECT_GET_CLASS(cMelee)

REFLECT_PROPERTIES(cMeleeHitReactionData, cEntity)

typedef cCharacterBase cCharBase;

REFLECT_SUPER_RESOLVE(cCharacterBase)

REFLECT_REGISTER_PROPERTY(cCharBase)

REFLECT_SUPER_PROPERTIES(cCharacterBase)

REFLECT_SAVE(cCharBase)

REFLECT_ISKINDOF(cCharBase, cUnitBase)

REFLECT_RESOLVE(cCharacterBase, cUnitBase)

// getClass, getClassName
REFLECT_GET_CLASS(cCharBase)

REFLECT_PROPERTIES(cCharacterBase, cUnitBase)

REFLECT_SUPER(cCharacter)

REFLECT_SAVE(cCharacter)

REFLECT_ISKINDOF(cCharacter, cUnit)

REFLECT_RESOLVE(cCharacter, cUnit)

// getClass, getClassName
REFLECT_GET_CLASS(cCharacter)

REFLECT_PROPERTIES(cCharacter, cUnit)

// the defaults of the reaction table
cMelee::cMeleeHitReactionData()
    : mMeleeStrikeDamageModifier(1.0f), mMeleeCollisionCapsuleRadius(1.0f), mSmallHitFwdSpeed(1.0f), mSmallHitBckSpeed(1.0f),
      mSmallHitMinTimeS(0.2f), mSmallHitImpulseScale(1.0f), mSmallHitBlockedImpulseScale(0.5f), mMediumHitFwdSpeed(1.0f),
      mMediumHitBckSpeed(1.0f), mMediumHitMinTimeS(1.0f), mMediumHitImpulseScale(1.0f), mMediumHitBlockedImpulseScale(0.5f),
      mBigHitFwdSpeed(1.0f), mBigHitBckSpeed(1.0f), mBigHitMinTimeS(0.2f), mBigHitImpulseScale(1.0f),
      mBigHitBlockedImpulseScale(0.5f), mKnockdownHitFwdSpeed(1.0f), mKnockdownHitBckSpeed(1.0f), mKnockdownHitMinTimeS(0.2f),
      mKnockdownHitImpulseScale(1.0f), mKnockdownHitBlockedImpulseScale(0.5f) {
}

int cMelee::getPool() {
    return 0;
}

void cMelee::endCreate() {
}

extern "C" void characterSetAnimUpdateLod(bool enabled) {
    gCharacterAnimUpdateLod = enabled;
}

// the head of the model's joint tree
static inline cJoint* jointTree(cCharacter* unit) {
    return reinterpret_cast<cJoint*>(unit->mpModel->mpNode);
}

// finds the joints by kind
void cCharacter::onModelSet() {
    mpJoint26 = jointFindByKind(jointTree(this), 0x26, 0);
    mpJoint25 = jointFindByKind(jointTree(this), 0x25, 0);
    mpJoint21 = jointFindByKind(jointTree(this), 0x21, 0);
    mpJoint29 = jointFindByKind(jointTree(this), 0x29, 0);
    if (!mpJoint21) {
        mpJoint21 = jointFindByKind(jointTree(this), 0x22, 0);
    }
    mpJoint2A = jointFindByKind(jointTree(this), 0x2A, 0);
}

// the unit as the character it is
static inline cCharacter* asCharacter(cOrderUnit* unit) {
    return static_cast<cCharacter*>(static_cast<cReflect*>(unit));
}

// the other unit is in front of this one (within 0.1 of the facing) and the unit has its joint 0x21: the animation
// controller aims at it, otherwise the aim is cleared
extern "C" int characterAimAtUnitInFront(cOrderUnit* unit, cOrderUnit* target) {
    cTroopAnimationStateMachine* controller = asCharacter(unit)->getAnimationStateMachine();
    sVector4 toOther = psSub3Pairs(target->mPosition, asCharacter(unit)->mPosition);
    normalizeXyzNewton(toOther);
    if (psDot3(&asCharacter(unit)->mForward, &toOther) > 0.1f && asCharacter(unit)->mpJoint21 && (asCharacter(unit)->mCharacterFlags & 0x80000000)) {
        controller->setLookAtPoint(&target->mPosition);
        return 1;
    }
    controller->clearLookAt();
    return 0;
}

void cCharacter::onAnimationKey() {
}

// aims the weapon at the target when it has a position to aim
int cCharacter::turnWeaponToTarget(cWorldObject* target) {
    cAttachedWeapon* weapon = mpAttachedWeapon;
    int isPlayer = unitIsCommandedByLocalPlayer(gPlayerControllers, this);
    sVector4 aim;
    if (!(weapon && weapon->mpInfo && target->getAimPoint(&aim, weapon, isPlayer == 0))) {
        return 0;
    }
    getAnimationStateMachine()->setLookAtPoint(&aim);
    return weaponTurnTowardTarget(weapon, target);
}

// puts the unit in a seat of the other one
int cCharacter::boardCarrier(cUnit* unit, int seat) {
    if (unit) {
        cOrderUnit* carrier = asSlots(unit);
        cSeatList* seats = carrier->getSeats();
        if (seats && (unit->mOwnerArmy == mOwnerArmy || ((unit->mUnitFlags & 0x100000) && !carrier->isManned()))) {
            carrier->getSeatData();
            if (!carrier->isSeatFree(seat)) {
                seat = carrier->findFreeSeat();
            }
            if (seat >= 0) {
                seats->putInSeat((u8)seat, this, carrier->getSeatData());
                return 1;
            }
        }
    }
    return 0;
}

void cCharacter::onKilled(cUnit* a, int b, int c) {
    characterStopSound(this);
    weaponTableRemoveWeapon(unitGetWeapons(asSlots(this)), mpAttachedWeapon, 0);
    modelSetShapeFlags(mpModel, 0);
    onKilled__5cUnitFP5cUnitii(this, a, b, c);
}

// d.xyz from a to b by t, a lerpf per lane
static inline void lerpXyz(sVector4& d, const sVector4& a, const sPlainVec4& b, f32 t) {
    d.x = lerpf(a.x, b.x, t);
    d.y = lerpf(a.y, b.y, t);
    d.z = lerpf(a.z, b.z, t);
}

// the fall animation (0x24, 0x25 with a controller that answers slot 8) runs for a time, then the unit turns upright
// and the death explosion starts; true when the time is up
int cCharacter::updateDying() {
    cOrderUnit* self = asSlots(this);
    self->getMoveController()->stop();
    int animation = 0x24;
    if (self->getMoveController()->isSwimming()) {
        animation = 0x25;
    }
    int current = getAnimationStateMachine()->mState;
    unitUpdateDeathScoreEffect(this);
    if (current != animation) {
        animEnterState(self->getAnimationStateMachine(), animation, 1.0f);
    } else {
        int finished = 0;
        f32 limit, timer, dt;
        dt = gFrameTime;
        timer = mFadeTimer;
        limit = gDyingTimerLimit;
        timer += dt;
        mFadeTimer = timer;
        if (timer > limit) {
            finished = 1;
            mFadeTimer = 0.0f;
            if (mpModel->mpNode) {
                jointTreeSetVisible(jointTree(this), 1, 1);
            }
            mbShowBackpackModel = 1;
            mbShowWeaponModel = 1;
            if (mpPlayerWeapon) {
                mpPlayerWeapon->mbDropped = 0;
            }
        }
        sPlainVec4 up;
        if (self->getMoveController()->isSwimming()) {
            psCopyVec4(&up, &gAxisY);
        } else {
            psCopyVec4(&up, &self->getMoveController()->mProbe.mAim);
        }
        sVector4 upright = gOrigin;
        lerpXyz(upright, mUp, up, 0.5f);
        upright.w = mUp.w;
        normalizeXyz(upright);
        if (psDot3(&up, &upright) < 0.99f) {
            matrixLayOnSurface(&mRight, &upright);
            finished = 0;
        }
        if (finished) {
            if (self->getTypeData()->mpExplodeType) {
                cObjectId id;
                id.mValue = mId;
                explosionSpawn(self->getTypeData()->mpExplodeType, reinterpret_cast<const sMatrix*>(&mRight), this, 0, &id, 0, 0, 0.0f);
            }
        }
        return finished;
    }
    return 0;
}

// the type data of a character (cCharacterBase); getTypeData is declared pure here and returns its sUnitTypeData view (cTroop: sTroopBase)
static inline cCharacterBase* typeData(const cCharacter* unit) {
    return reinterpret_cast<cCharacterBase*>(unit->getTypeData());
}

// the dead unit sinks to the ground and fades out over the type data's decay time
void cCharacter::updateDead() {
    unitUpdateDeathScoreEffect(this);
    if (!(mFlags & 0x1000)) {
        cOrderUnit* self = asSlots(this);
        if (typeData(this)->mDeadModelDecayTime > 0.0f) {
            f32 step = gFrameTime;
            mFadeTimer += step;
            if (self->getMoveController()->isSwimming()) {
                f32 ground = self->getMoveController()->mProbe.mHit.mPosition.y;
                bool above = ground > -1.0f;
                ground = above ? ground : -1.0f;
                if (mPosition.y > ground) {
                    f32 dt = gFrameTime;
                    mPosition.y -= dt * 0.25f;
                }
            }
            f32 limit = typeData(this)->mDeadModelDecayTime;
            if (mFadeTimer < limit) {
                f32 total = typeData(this)->mDeadModelDecayTime;
                f32 decay = typeData(this)->mDeadModelDecayTime;
                mAlpha = (u8)(255.0f * (decay - mFadeTimer) / total);
            } else {
                mFlags |= 0x101000;
                modelSetShapeFlags(mpModel, 0);
                setHealthPercent(0);
            }
        }
    }
}

// revives the unit: effects on the joints, the idle animation, the attached weapon's info byte for the unit
void cCharacter::revive(int revive) {
    cUnit::revive(revive);
    if (mpModel) {
        attachTaggedEffects(this, mpModel->mpNode, typeData(this)->mTaggedEffectBase, 1);
    }
    animEnterState(asSlots(this)->getAnimationStateMachine(), 0xA, 1.0f);
    unitSetModel(this, 1, getTypeFlags(), 1);
    if (mpAttachedWeapon) {
        weaponTableAddWeapon(unitGetWeapons(asSlots(this)), mpAttachedWeapon, 0);
        getInfo()->mFreeAttackFlags = mpAttachedWeapon->mpInfo->mFreeAttackFlags;
    }
}

u32 cCharacter::getTypeFlags() {
    return typeData(this)->mTypeFlags;
}

// a hit: a projectile that hits a unit in the middle of an animation (model flags 0x3C) sets mCharacterFlags bit 9; a unit that
// is out of health plays its killed sound
void cCharacter::onDamaged(f32 damage, cReflect* attacker, int) {
    u32 modelFlags = mpModel->mFlags;
    unitStartDamageFlash(this, damage);
    if ((modelFlags & 0x3C) && damage && mpModel->getAnimatedModel()->mAnimationState == 1 && attacker
        && attacker->isKindOf(&cProjectile::sClass)) {
        mCharacterFlags |= 0x200;
    }
    unitStartPlayerRumble(reinterpret_cast<cPhysicsObject*>(this), damage);
    if (getMaterial()->getHealth() <= 0.0f && typeData(this)->mKilledSoundBase) {
        soundPlay(typeData(this)->mKilledSoundBase, 'CHA0', 0, &mPosition, 0, 0, 0, 0);
    }
}

// row 0 (right), 3 (position) of the unit's placement (slot 20, getBody, returns the unit itself)
static inline const sVector4& bodyRow(cUnit* unit, int row) {
    return reinterpret_cast<const sVector4*>(unit->getBody()->mTransform)[row];
}

// cCharacter's slot 177, which takes the other unit: this character dodges sideways from a unit that would reach it
// less than 0.6 s
void cCharacter::avoidApproachingUnit(cUnit* other) {
    if (asSlots(this)->getCharacterMovementController()->isJumping()) {
        return;
    }
    if (unitOwnersAreHostile(reinterpret_cast<cNetObject*>(asSlots(this)), reinterpret_cast<cNetObject*>(asSlots(other))) && randomByteBelow(100) < 50) {
        return;
    }
    if (!(!other->mpModel || !(other->mSpeed > 0.0f) || !objectIsLive(this))) {
        sVector4 offset;
        assignVec4(&offset, psSub3Pairs(bodyRow(other, 3), bodyRow(this, 3)));
        sVector4 relative;
        psCopyVec4(&relative, &psSub3(*other->getVelocity(), this->mVelocity));
        f32 distance = vecLength(&offset);
        divideXyz(offset, distance);
        f32 closing = psDot3(&relative, &offset);
        if (closing < 0.0f) {
            f32 gap = distance - (this->mpModel->mpResource->mSize + other->mpModel->mpResource->mSize);
            gap = maxByDifference(gap, 0.0f);
            if (gap / -closing < 0.6f) {
                f32 side = psDot3(&offset, &bodyRow(other, 0)) >= 0.0f ? -1.0f : 1.0f;
                struct {
                    f32 x, height, z, w;
                } hop;
                hop.height = typeData(this)->mJumpHeight;
                hop.x = side * (10.0f * bodyRow(other, 0).x);
                hop.z = side * (10.0f * bodyRow(other, 0).z);
                this->State = 7;
                this->mLifePhase = -1;
            }
        }
    }
}

int cCharacterMovementController::isJumping() {
    return mbJumping;
}

// the unit is made ready: animation mode 1, the type data's model flags and joint effects
void cCharacter::onAddToWorld() {
    getMovementSensor();
    cTroopAnimationStateMachine* animation = getAnimationStateMachine();
    mUpdateLod = 1;
    animation->setMode(1);
    animUpdate(animation, gFrameTime);
    unitPlaceOnGround(this, 1);
    refreshModelPlacement(1);
    mCharacterFlags = 0;
    mCharacterFlags |= 0x10;
    if (typeData(this)->buoyancy > 0.0f) {
        mCharacterFlags |= 4;
    }
    mAirTime = 0.0f;
    modelSetShapeFlags(mpModel, typeData(this)->mTypeFlags);
    characterAddToWorldHook(this);
    if (mpModel) {
        attachTaggedEffects(this, mpModel->mpNode, typeData(this)->mTaggedEffectBase, 1);
    }
}

void cCharacter::onRemoveFromWorld() {
    characterShutdownSound(this);
    unitStopWeapons(this);
}

extern "C" void characterAddToWorldHook(cCharacter*) {
}

// psCopyMtx44
// the unit's placement with the height of objectProbeGroundHeight as its y
void cCharacter::getSpawnPlacement(sVector4* matrix) {
    psCopyMtx44(matrix, &spawnMatrix);
    matrix[3].y = objectProbeGroundHeight(this);
}

cTequilaEffect* cCharacter::getTakingDamageEffect() {
    return typeData(this)->mTakingDamageEffect;
}

cTequilaEffect* cCharacter::getTakingDamageInCoverEffect() {
    if (typeData(this)->mTakingDamageInCoverEffect) {
        return typeData(this)->mTakingDamageInCoverEffect;
    }
    return getTakingDamageEffect();
}

cTequilaEffect* cCharacter::getDrowningEffect() {
    return typeData(this)->mDrowningEffect;
}

cTequilaEffect* cCharacter::getTakingHealingEffect() {
    return typeData(this)->mTakingHealingEffect;
}

s8 cCharacter::getSurface() {
    return typeData(this)->mSurfaceType;
}

s8 cCharacter::getBlockedImpactSurfaceType() {
    return typeData(this)->mBlockedImpactSurfaceType;
}

extern "C" void characterReleaseSoundHandle(cCharacter* unit) {
    soundHandleRelease(&unit->mSoundHandle);
}

extern "C" void characterStopSound(cCharacter* unit) {
    characterReleaseSoundHandle(unit);
}

// the state object's motion block is its base cMotionNetSender, so its vptrs and -1 store before the state's own vptr
cCharacter::cCharacter()
    : mLastUpdateTime(0.0f), mLastDodgeTime(0.0f), mDodgeCooldown(0.0f), mDodgeDirection(-1), mbDodgeEnabled(1), mbMeleeBlocking(0), mpWeaponModel(0), mpHelmetModel(0), mpBackpackModel(0),
      mpDistantModel(0), mpJoint26(0), mpJoint25(0), mpJoint21(0), mpJoint29(0), mpJoint2A(0), mAttachFlags(0), mbModelsAttached(0), mMeleeBlockAmount(0.0f),
      mSurfaceType(-1), mHealthPercent(100), mbWasInWater(0), mActionState(0), mVoiceSoundHandle(0), mSoundHandle(0), mFootstepSoundHandle(0), mSwimSoundHandle(0), mJumpSoundHandle(0),
      mSlideSoundHandle(0), mpVoicePlayer(0), mReticuleMode(0), mPlayerReticuleMode(0), mCharacterFlags(0), mAirTime(0.0f), mbShowWeaponModel(1), mbShowBackpackModel(1), mLastAimTime(-100.0f),
      mbInWater(0), mTimeInWater(0.0f), mDrownPulsePhase(0.0f), mbGuardingCapturePoint(0) {
    unitSetVelocity(reinterpret_cast<cPhysicsObject*>(this), &gOrigin);
    unitSetAngularVelocity(reinterpret_cast<cPhysicsObject*>(this), &gOrigin);
    f32 z = mForward.z;
    sVector4 angles(0.0f, (f32)atan2(mForward.x, z), 0.0f, 0.0f);
    unitSetRotationAngles(reinterpret_cast<cPhysicsObject*>(this), &angles);
    psCopyVec4HiFirst(&mAimAngles, &mRotationAngles);
    mCameraFadeAlpha = 255;
    mCurrentCameraFadeAlpha = 255;
    if (gGame.mIsNetworkGame) {
        mpNetSender = new (gLevelTag, 0) cCharacterNetState(this);
    }
}

cCharacter::~cCharacter() {
    characterStopWeaponsAndSound(this);
    characterShutdownSound(this);
}

int cCharacter::getPool() {
    return 0;
}

void cCharacter::endCreate() {
}

extern "C" void characterShutdownSound(cCharacter* unit) {
    characterReleaseSoundHandle(unit);
}

// (cOrder, the base of the behaviours; the vtable of its derived classes holds this copy)
f32 cOrder::getActionWeight() {
    return 1.0f;
}

int cOrder::isDefensive() const {
    return 0;
}

// reduceHealth builds it from the source and flags 14 / 15 (flag 16 is 1); the body stores the flags 15, 16, 14
inline cDamagedMessage::cDamagedMessage(cNetObject* source, bool flag14, bool flag15) : mAmount(0.0f), mpSource(source) {
    mFlag15 = flag15;
    mFlag16 = 1;
    mFlag14 = flag14;
}

// onUpdate builds it with an amount, as cUnit::takeDamage (cUnit): the flags in member order
inline cDamagedMessage::cDamagedMessage(cNetObject* source, bool flag14, bool flag15, f32 amount)
    : mAmount(amount), mpSource(source), mFlag14(flag14), mFlag15(flag15), mFlag16(1) {}

// the player's members the melee check reads: cPlayerController's mpAimed and mbAimLocked (mpPlayer is that controller)
struct sPlayerAim {
  u8 pad_00[0xDC];
  cUnit* mpAimed;                  // the object the aim picked
  u8 pad_E0[0x17D4 - 0xE0];
  u8 mbAimLocked;
};

struct sMeleeCombatView {
  u8 pad_00[0x34];
  f32 mReach;                      // a reach (the squared distance to the target is compared with its square)
};

struct sAnimSetView {
  u8 pad_000[0x160];
  s32 mStandOnFire;
};

// the bottom action of a unit carried by another: the members of the action kinds 0x12 and 0x30
struct sCarriedAction {
  u8 pad_00[0x34];
  cOrderUnit* mpOwner;
  u8 pad_38[0x54 - 0x38];
  u8 mSeatReserved;
  u8 pad_55[0x70 - 0x55];
  u8 mbReleased;
  u8 pad_71[0x15C - 0x71];
  u8 mbSeatAnimationPlaying;
};

// a living unit (State set, mFlags 0x1000 clear) whose model (getReachModel) has a flag of 0x3C
static inline bool hasModelFlags3C(cCharacter* unit) {
    if (unit->State == 0 || (unit->mFlags & 0x1000)) {
        return false;
    }
    return (asSlots(unit)->getReachModel()->mFlags & 0x3C) != 0;
}

static inline bool isZeroXYZ(const sVector4& v) {
    if (v.x == 0.0f && v.y == 0.0f && v.z == 0.0f) {
        return true;
    }
    return false;
}

// mFlags 0x40000 (cObjectiveMarker::onUpdate re-places its model on it; cleared here) is set, or the unit is not live
static inline bool takeFlag40000(cCharacter* unit) {
    if ((unit->mFlags & 0x40000) || !objectIsLive(unit)) {
        unit->mFlags &= ~0x40000;
        return true;
    }
    return false;
}

// the cCharacterMovementController object holds a cProbeHit
static inline const cProbeHit* groundHit(cCharacterMovementController* controller) {
    return &controller->mProbe.mHit;
}

// the bottom action of the unit, as the view of the action kinds that carry the unit
static inline sCarriedAction* bottomAction(cCharacter* unit) {
    return reinterpret_cast<sCarriedAction*>(actionStackFindBottomAction(unitGetActions(asSlots(unit))));
}

// the distance to the nearest camera with a view, and that camera
static inline f32 nearestCameraDistance(const sVector4* position, cCamera** found) {
    f32 distance = (f32)(double)cameraNearestDistance(position, found, 1);
    return distance;
}

static inline f32 nearestCameraDistance(const sVector4* position) {
    cCamera* nearest = 0;
    f32 distance = (f32)(double)cameraNearestDistance(position, &nearest, 1);
    return distance;
}

// the nearest camera with a view; its distance, at least 1, kept in mCameraDistance
static inline void updateNearestCamera(cCharacter* unit, cCamera** camera) {
    cCamera* nearest = 0;
    f32 distance = nearestCameraDistance(&unit->mPosition, &nearest);
    f32 d = distance - 1.0f;
    unit->mCameraDistance = d >= 0.0f ? distance : 1.0f;
    *camera = nearest;
}

// the object registered under the id's value
static inline cReflect* findObjectById(u32 value) {
    cObjectId id;
    id.mValue = value;
    return findObject(id);
}

// getters
static inline f32 sideSpeedOf(const cCharacterMovementController* controller) {
    return controller->mDesiredTurnRate;
}

static inline f32 frameTimeOf(const cTroopAnimationStateMachine* animation) {
    return animation->mFrameTime;
}

// a direction turned into a rigid frame given by its rows (the inverse is the inline's own local, as cWorldObject's
// toLocalFrame)
static inline void toLocalDirection(sVector4* local, const sVector4* direction, const sVector4* m) {
    sVector4 inverse[4];
    invertRigidCut(inverse, m);
    psXformDirWAfterHigh(local, direction, inverse);
}

// the goal's pending aim copied out (the caller may not read it) and whether one is set; hi pair first
static inline bool goalAim(sMoveGoal& goal, sVector4* aim) {
    psCopyVec4HiFirst(aim, &goal.mFacePosition);
    return goal.mbFacePending;
}

// slot 67, the update every frame: a dead unit (not live, mFlags 0x1000) refreshes its camera distance and, in a network game,
// sends its state; a unit carried by another takes its position and light; a unit on its own runs its animation, its movement controller,
// the drowning and burning checks
int cCharacter::onUpdate() {
    cUnit* target;
    cUnit* carrier;
    bool flags3C;
    cCamera* camera;
    mCurrentCameraFadeAlpha = mCameraFadeAlpha;
    mDrawFlags &= ~0x800;
    mLastUpdateTime = gGameTime;
    characterEndSlideSound(this);
    if (!objectIsLive(this) && (mFlags & 0x1000)) {
        unitUpdateScript(this);
        if (mRevivable) {
            unitTryRevive(this);
        }
        mDrawFlags &= ~1;
        mCameraDistance = maxByDifference(nearestCameraDistance(&mPosition), 1.0f);
        if (gGame.mIsNetworkGame && !mRemote && mpNetSender) {
            stateSendOnTimer(mpNetSender, 1);
        }
        return 1;
    }
    if (State == 0) {
        unitUpdateScript(this);
        mCameraDistance = maxByDifference(nearestCameraDistance(&mPosition), 1.0f);
        unitResendDeactivate(this);
        mDrawFlags &= ~1;
        return 1;
    }
    cOrderUnit* self = asSlots(this);
    if ((mFlags2E8 & 3) == 1) {
        int carried = 1;
        carrier = static_cast<cUnit*>(findObjectById(mContainerId));
        int actionState = getPrimaryActionState();
        if (carrier->State) {
            if (actionState == 0x12) {
                sCarriedAction* action = bottomAction(this);
                if (action->mbReleased == 0 && action->mSeatReserved == 1) {
                    carried = 1;
                } else {
                    carried = 0;
                }
            } else if (actionState == 0x30) {
                sCarriedAction* action = bottomAction(this);
                if ((action->mpOwner->mFlags2E8 & 1) && action->mbSeatAnimationPlaying == 1) {
                    carried = 1;
                } else {
                    carried = 0;
                }
            }
            if (carried) {
                psCopyVec4(&mPosition, &carrier->mPosition);
            }
        }
        if (carried) {
            mSurfaceType = -1;
            mbWasInWater = 0;
            mActionState = actionState;
            mHealthPercent = getHealthPercent();
            mbCannotFireWeapon = 0;
            mpCarrier = carrier;
            mCarrierSeat = mSeatIndex;
            mUpdateLod = carrier->getLodLevel();
            getAnimationStateMachine()->setMode(mUpdateLod);
            f32 step = gFrameTime;
            animUpdate(getAnimationStateMachine(), step);
            mLightColour[0] = carrier->mLightColour[0];
            mLightColour[1] = carrier->mLightColour[1];
            mLightColour[2] = carrier->mLightColour[2];
            mLightColour[3] = carrier->mLightColour[3];
            mDrawFlags &= ~4;
            mCameraDistance = maxByDifference(nearestCameraDistance(&mPosition), 1.0f);
            return 1;
        }
    }
    if (State == 0 || (mFlags & 0x1000)) {
        flags3C = false;
    } else {
        flags3C = (asSlots(this)->getReachModel()->mFlags & 0x3C) != 0;
    }
    if (flags3C) {
        mDrawFlags |= 1;
    } else {
        mDrawFlags &= ~1;
    }
    cCharacterMovementController* controller = self->getCharacterMovementController();
    if (controller->mProbe.mStart.y > -1.0f) {
        if (gWorldInstance->mWaterLevel > controller->mProbe.mStart.y) {
            mbInWater = 1;
        } else {
            mbInWater = 0;
        }
    } else {
        mbInWater = 0;
    }
    mSurfaceType = groundHit(controller)->getSurface();
    mbWasInWater = mbInWater;
    mActionState = getPrimaryActionState();
    mHealthPercent = getHealthPercent();
    mbCannotFireWeapon = unitCanFireSelectedWeapon(self) == 0;
    mpCarrier = 0;
    mCarrierSeat = 0;
    unitUpdate(this);
    if (mDodgeCooldown > 0.0f) {
        mDodgeCooldown -= gFrameTime;
    }
    updateNearestCamera(this, &camera);
    controller->updateSteering();
    int commanded = unitIsCommandedByLocalPlayer(gPlayerControllers, this);
    cTroopAnimationStateMachine* animation = getAnimationStateMachine();
    if (objectIsLive(this) && unitGetActions(self)->mpCurrent && animation->mState == 0x18) {
        int actionKind = unitGetActions(self)->mpCurrent->getOrderType();
        if (actionKind != 0x16 && actionKind != 6 && actionKind != 0x30) {
            animEnterState(animation, 0x19, 1.0f);
            animation->mIdleAnim = 0xB;
        }
    }
    if (typeData(this)->mMeleeWeapon || typeData(this)->mPlayerMeleeWeapon) {
        u32 closeToTarget = 0;
        if (commanded) {
            sPlayerAim* player = reinterpret_cast<sPlayerAim*>(mpPlayer);
            target = player->mpAimed;
            if (target && player->mbAimLocked) {
                cMeleeCombatBase* combat = typeData(this)->mMeleeCombat;
                if (combat) {
                    f32 reach = reinterpret_cast<sMeleeCombatView*>(combat)->mReach;
                    if (getDistanceSqToPoint(&target->mPosition) < reach * reach) {
                        closeToTarget = 1;
                    }
                }
            }
            if (unitGetActions(self)->mpCurrent && unitGetActions(self)->mpCurrent->getOrderType() == 0x26) {
                closeToTarget = 1;
            }
        }
        animation->setUseAnimVariants(closeToTarget);
        if (mbMeleeBlocking) {
            if (mMeleeBlockAmount < 1.0f) {
                if (typeData(this)->mMeleeBlockEffectRampUpTime > 0.0f) {
                    f32 step = gFrameTime;
                    f32 amount = mMeleeBlockAmount + step / typeData(this)->mMeleeBlockEffectRampUpTime;
                    f32 oneMinusAmount = 1.0f - amount;
                    mMeleeBlockAmount = oneMinusAmount >= 0.0f ? amount : 1.0f;
                } else {
                    mMeleeBlockAmount = 1.0f;
                }
            }
        } else if (mMeleeBlockAmount > 0.0f) {
            if (typeData(this)->mMeleeBlockEffectRampDownTime > 0.0f) {
                f32 step = gFrameTime;
                mMeleeBlockAmount = maxByDifference(mMeleeBlockAmount - step / typeData(this)->mMeleeBlockEffectRampDownTime, 0.0f);
            } else {
                mMeleeBlockAmount = 0.0f;
            }
        }
    }
    if (controller->mGoal.mMode == 0) {
        animSetMoveSpeed(animation, 1, 0.0f, 0.0f);
    } else {
        f32 speed = 0.0f;
        sVector4 wanted = controller->mDesiredVelocity;
        wanted.y = 0.0f;
        sVector4 local;
        toLocalDirection(&local, &wanted, reinterpret_cast<const sVector4*>(&mRight));
        local.y = 0.0f;
        speed = vecLength(&local);
        sVector4 aim;
        if (std::fabs(local.x) > 0.001f || goalAim(controller->mGoal, &aim)) {
            animSetMoveSpeedAndHeading(animation, speed, atan2f(local.x, local.z));
        } else {
            f32 side = sideSpeedOf(controller);
            bool forwards = local.z >= 0.0f;
            animSetMoveSpeed(animation, forwards, speed, side);
        }
        if (controller->mProbe.mStart.y < 0.0f || controller->isJumping() || controller->mGoal.mMode == 0 || (mCharacterFlags & 0x10)) {
            animation->setGroundTilt(&gAxisY, reinterpret_cast<const sMatrix*>(&mRight));
        } else {
            animation->setGroundTilt(&controller->mProbe.mAim, reinterpret_cast<const sMatrix*>(&mRight));
        }
    }
    if (commanded) {
        mUpdateLod = 0;
        mpModel->mDetailLevelBias = -3;
    } else {
        mpModel->mDetailLevelBias = 0;
        if (flags3C) {
            f32 scale = camera->mpView->mDetailScale;
            if (mCameraDistance < 30.0f * scale) {
                mUpdateLod = 0;
            } else if (mCameraDistance < 130.0f * scale) {
                mUpdateLod = 1;
            } else if (mCameraDistance < 200.0f * scale) {
                mUpdateLod = 2;
            } else {
                mUpdateLod = 3;
            }
        } else {
            mUpdateLod = 3;
        }
    }
    animation->setMode(mUpdateLod);
    if (mUpdateLod && gCharacterAnimUpdateLod) {
        if (mCharacterFlags & 0x20000000) {
            f32 dt = gFrameTime;
            animUpdate(animation, 2.0f * dt);
        }
    } else {
        animUpdate(animation, gFrameTime);
    }
    mCharacterFlags ^= 0x20000000;
    if (controller->mGoal.mMode) {
        sVector4 velocity;
        if (getAnimationStateMachine()->mbRootMotion && canApplyMovement()) {
            psCopyVec4(&velocity, &psScale4(*reinterpret_cast<sVector4*>(&animation->mRootMoveX), 1.0f / frameTimeOf(animation)));
        } else {
            psCopyVec4(&velocity, &controller->mDesiredVelocity);
            f32 lengthSq = psLengthSq3(&velocity);
            if (lengthSq > 121.0f) {
                psScaleVec4InPlace(&velocity, 11.0f / psSqrtNewton(lengthSq));
            }
        }
        if (mUpdateLod == 0) {
            controller->requestVelocity(&velocity);
        }
        controller->setTurnRateAndVelocity(controller->mDesiredTurnRate, velocity);
        int interval;
        if (mpPlayer || (flags3C && mUpdateLod != 2)) {
            interval = 1;
        } else {
            interval = (s32)mId % gStaggeredUpdateInterval == gGameFrame % gStaggeredUpdateInterval;
        }
        if (interval && !(mFlags & 0x101000) && canAvoidUnits()) {
            f32 radius = asSlots(this)->getModel()->mBoundingRadius;
            f32 range = controller->mAvoidMargin;
            f32 margin = range + radius;
            sVector4 move = controller->mMoveVelocity;
            controller->queryMove(&move, margin);
            if (controller->mMoveVelocity.y > 0.0f && controller->mMoveVelocity.y < move.y * kJumpRiseBlockedRatio && animation->mState == 0x13) {
                animEnterState(animation, 0x15, 1.0f);
                animation->addRootVelocityY(-move.y);
            }
            if (isZeroXYZ(controller->mMoveVelocity) && __fabsf(controller->mTurnRate) > 0.0f) {
                controller->turnInPlace();
            }
        }
    }
    if ((!mRemote || characterOrderInJump(this)) && (mFlags2E8 & 3) != 1) {
        controller->updateGroundContact();
    }
    if (controller->isSwimming()) {
        if (objectIsLive(this) && gGame.anyViewNotReady()) {
            f32 before = mTimeInWater;
            mTimeInWater += gFrameTime;
            if (isOutOfAir()) {
                if (floorf(mTimeInWater) > floorf(before)) {
                    if (!unitIsCommandedByLocalPlayer(gPlayerControllers, this)) {
                        cDrowningMessage message;
                        msgQueueDispatch(&static_cast<cMsgQueue&>(*this), &message, getEventTypeId(gDrowningMessageTypeIdGuard, gDrowningMessageTypeId));
                    }
                    queueVoice(0x1A);
                    if (!gGame.mIsNetworkGame || !mRemote) {
                        takeDamage(1.0f, this, 12, reinterpret_cast<cCharacterBase*>(getTypeData())->mDrownDamageRate, 0);
                    }
                }
                mDrownPulsePhase += kDrownPulsePhaseStep;
            } else {
                f32 maxTime = typeData(this)->mMaxTimeInWater;
                mDrownPulsePhase += kDrownPulsePhaseStep * (mTimeInWater / maxTime);
            }
            while (mDrownPulsePhase > 6.2831855f) {
                mDrownPulsePhase -= 6.2831855f;
            }
        }
    } else {
        mTimeInWater = 0.0f;
        sVector4 normal = controller->mProbe.mAim;
        if (controller->mProbe.mStart.y > 0.0f && normal.y <= reinterpret_cast<cCharacterBase*>(getTypeData())->maxSlope) {
            cSteepSlopeMessage message;
            msgQueueDispatch(&static_cast<cMsgQueue&>(*this), &message, getEventTypeId(gSteepSlopeMessageTypeIdGuard, gSteepSlopeMessageTypeId));
        }
    }
    if (canApplyMovement()) {
        controller->applyMovement();
    }
    if ((mFlags2E8 & 3) != 1) {
        worldPlaceModel(gWorld, mpModel, &mRight, 1);
        if (flags3C) {
            modelUpdateBelowHeightFlag(mpModel, 0, -1.0f);
            self->setLightColour(getGroundLightColour(), typeData(this)->mfGroundLightFactor, typeData(this)->mfGroundLightColourSaturation);
        }
    }
    if (mpVoicePlayer) {
        mpVoicePlayer->update(&mPosition);
    }
    if (controller->isSwimming()) {
        f32 burning = typeData(this)->mBurningThreshold;
        f32 smouldering = typeData(this)->mSmoulderingThreshold;
        f32 cap = 0.5f * (smouldering + burning);
        if (mHeat > cap) {
            mHeat = cap;
        }
    }
    // burningUpdate takes the damageable base that cUnitBase and sDestroyBase share
    f32 heatStep = gFrameTime;
    if (burningUpdate(&static_cast<cDestroyableMaterial&>(*this), reinterpret_cast<sDestroyBase*>(typeData(this)), heatStep) < 0.0f) {
        cDamagedMessage message(reinterpret_cast<cNetObject*>(mpLastAttacker), 0, !mRemote, 0.0f);
        message.send(&static_cast<cMsgQueue&>(*this));
    }
    if (isOnFire() && animation->mState != 0xD && reinterpret_cast<sAnimSetView*>(typeData(this)->mAnimationSet)->mStandOnFire
        && (u32)(animation->mState - 9) <= 2) {
        animEnterState(animation, 0xD, 1.0f);
    }
    if (!isOnFire() && animation->mState == 0xD) {
        animEnterState(animation, 0xA, 1.0f);
    }
    if (((gFrameCounter + mId) & 7) == 0) {
        self->refreshModelPlacement(1);
    }
    if (takeFlag40000(this)) {
        mDrawFlags |= 4;
    } else {
        mDrawFlags &= ~4;
    }
    unitUpdateShadow(this);
    mDrawFlags &= ~4;
    if (hasModelFlags3C(this)) {
        mDrawFlags |= 1;
    }
    return 1;
}

void cCharacterMovementController::requestVelocity(const sVector4*) {
}

void cCharacterMovementController::turnInPlace() {
}

int cCharacterMovementController::isSwimming() {
    return mSwimState != 0;
}

void cCharacter::setLightColour(u8* colourData, f32 factor, f32 saturation) {
    unitSetLightColour(this, colourData, factor, saturation);
}

extern u8 gAlphaLevel;                     // the draw state's alpha level (drawState)
extern u8 gDrawPass;                     // the draw pass
extern u8 gDrawLevel;                     // the draw level
extern u32 gDrawStateFlags;                    // draw state flags (sSprite): bit 2 is set around the passes that draw the part under water
f32 gCharacterBlastStrengthBase = 1.8000001f;                    // applyBlast: 1.8, the base of the random factor of the blast
f32 gCharacterBlastStrengthRange = 0.36f;                    // applyBlast: 0.36, its random range

// as cSurfaceVehicle's: a per-view model is drawn only in the views that see it
static inline bool isSeenInView(u32 flags, int view) {
    if ((flags & MODEL_PER_VIEW) && (flags & (MODEL_VIEW_FIRST >> view)) && !((flags >> (view * 2)) & 3)) {
        return false;
    }
    return true;
}

// a living unit (State set, mFlags 0x1000 clear) whose model is seen in the view being drawn
static inline bool isDrawn(cCharacter* unit) {
    if (!unit->State || (unit->mFlags & 0x1000)) {
        return false;
    }
    return isSeenInView(unit->getCollisionModel()->mFlags, gCurrentView->mId);
}

// a distance in the view's zoom
static inline f32 zoomed(f32 distance) {
    return gCurrentView->mZoom * distance;
}

// the draw distance of the full model; farther away the unit draws the model at mpDistantModel on joint 0x2A, nearer its own
static inline f32 lodDistance(cCharacter* unit) {
    f32 distance = typeData(unit)->mfDrawDistLowestLODModel;
    distance += gRenderParams->mfTroopLowLODDrawDistanceBias;
    distance *= gCurrentView->mZoom;
    return distance;
}

// draws the unit's body once: the far model, or the model itself (and flag 31 of mCharacterFlags when the extra models may follow)
static inline void drawBodyModel(cCharacter* unit, f32 distance) {
    f32 limit = lodDistance(unit);
    unit->mCharacterFlags &= 0x7FFFFFFF;
    if (distance >= limit && unit->mpDistantModel && unit->mpJoint2A) {
        modelPlaceJointsLimited(unit->mpModel, 3);
        modelPlaceAtMatrix(unit->mpDistantModel, &unit->mpJoint2A->mTransform);
        unit->mpDistantModel->placeJoints();
        modelDrawJoints(unit->mpDistantModel, 0, 0);
    } else {
        if (unit->mUpdateLod <= 1) {
            unit->mCharacterFlags |= 0x80000000;
        }
        unit->mpModel->placeJoints();
        modelDrawJoints(unit->mpModel, 0, 0);
        modelFinishDraw(unit->mpModel, -1.0f, 0);
    }
}

// the unit's alpha, read again for the draw alpha
static inline f32 alphaOf(const cCharacter* unit) {
    return unit->mAlpha;
}

// slot 65, draws the unit: the model in the passes the water level and the alpha ask for, the extra models, and when drawAttachedModels
// did not place the weapon model (mCharacterFlags bit 30), places it at the model's sphere centre
void cCharacter::draw() {
    mCharacterFlags &= ~0x40000000;
    bool drawn = isDrawn(this);
    if ((mFlags2E8 & 3) != 1) {
        mDrawFlags &= ~0x800;
        if (mpModel && drawn) {
            u8 savedLevel = 0xFF;
            u8 savedLevel541 = 0;
            u8 savedPass = 0;
            mDrawAlpha = (u8)alphaOf(this);
            u8 level[2];
            level[0] = 0;
            level[1] = 0;
            u8 flag4[2] = { 0, 0 };
            u8 passes[2] = { 0, 1 };
            u32 count = 1;
            u32 alpha = 0xFF;
            if (mCurrentCameraFadeAlpha < 0xFF) {
                alpha = characterGetCameraFadeAlpha(this, mpModel);
            }
            if (mAlpha < 255.0f || (u8)alpha < 255) {
                f32 waterLevel = gWorldInstance->mWaterLevel;
                sVector4 sphere = *reinterpret_cast<const sVector4*>(&mpModel->mWorldEntry);
                savedLevel = gAlphaLevel;
                savedPass = gDrawPass;
                savedLevel541 = gDrawLevel;
                bool underwater = sphere.y + sphere.w <= waterLevel;
                bool partly = !underwater && sphere.y - sphere.w < waterLevel;
                passes[0] = 1;
                if (underwater) {
                    level[0] = 3;
                } else if (partly) {
                    count = 2;
                    passes[0] = 0;
                    level[0] = 3;
                    level[1] = 2;
                    flag4[0] = 1;
                } else if (mbInWater) {
                    level[0] = 2;
                } else if ((u8)alpha < 255) {
                    level[0] = 1;
                }
                u8 blended = (u8)(mAlpha * (u8)alpha / 255.0f);
                if (gAlphaLevel != blended) {
                    gAlphaLevel = blended;
                }
            }
            unitSetDrawColour(this, 0);
            f32 distance = mCameraDistance;
            for (u32 i = 0; i < count; i++) {
                gDrawPass = passes[i];
                if (flag4[i]) {
                    gDrawStateFlags |= 4;
                } else {
                    gDrawStateFlags &= ~4;
                }
                gDrawLevel = level[i];
                drawBodyModel(this, distance);
                if (distance <= zoomed(typeData(this)->mfDrawDistExtraModels) && (mCharacterFlags & 0x80000000)) {
                    drawAttachedModels();
                }
            }
            gDrawStateFlags &= ~4;
            mDrawAlpha = (u8)alphaOf(this);
            if (mAlpha < 255.0f || (u8)alpha < 255) {
                if (gAlphaLevel != savedLevel) {
                    gAlphaLevel = savedLevel;
                }
                gDrawPass = savedPass;
                gDrawLevel = savedLevel541;
            }
            if (!(mFlags & 0x100000)) {
                mDrawFlags |= 0x800;
            }
            mCameraFadeAlpha = 0xFF;
        }
        if (State && !(mFlags & 0x1000) && !(mFlags2E8 & 1) && !(mCharacterFlags & 0x40000000) && mpWeaponModel && mbShowWeaponModel
            && unitCanFireSelectedWeapon(asSlots(this))) {
            sMatrix placement = *reinterpret_cast<const sMatrix*>(&mRight);
            const sVector4& sphere = *reinterpret_cast<const sVector4*>(&mpModel->mWorldEntry);
            psCopyVec4(&placement.mRow[3], &sphere);
            sVector4 offset = psScale4ZwOwn(placement.mRow[0], mpWeaponModel->mBoundingRadius);
            psSubVec3(&placement.mRow[3], &placement.mRow[3], &offset);
            placement.mRow[3].y += 0.5f * mpModel->mBoundingRadius;
            placement.mRow[3].w = 1.0f;
            modelPlaceAtMatrix(mpWeaponModel, &placement);
            mpWeaponModel->placeJoints();
            modelUpdateBelowHeightFlag(mpWeaponModel, 0, -1.0f);
            mCharacterFlags |= 0x40000000;
        }
    }
    int inView = isSphereInFrustum(drawn, &mPosition, 0, mEffects.mRadius);
    switch (getAnimationStateMachine()->mState) {
    case 0x1F:
    case 0x20:
    case 0x21:
    case 0x22:
        inView = 0;
        break;
    }
    updateTaggedEffects(this, inView);
}

// slot 195, draws the unit while another unit carries it: at the distance with the alpha level, without the passes
void cCharacter::drawCarried(int level, f32 distance) {
    mDrawFlags &= ~0x800;
    if (State && distance < zoomed(typeData(this)->mfDrawDistPassenger)) {
        if (mpModel) {
            u8 savedLevel = 0xFF;
            u8 savedPass = 0;
            if ((u32)level < 0xFF) {
                savedLevel = gAlphaLevel;
                savedPass = gDrawPass;
                if (savedLevel != (u32)level) {
                    gAlphaLevel = level;
                }
                gDrawPass = 1;
            } else {
                mpModel->mVisibleFlags &= ~0x20;
            }
            modelPlaceAtMatrix(mpModel, reinterpret_cast<const sMatrix*>(&mRight));
            drawBodyModel(this, distance);
            if (distance <= zoomed(typeData(this)->mfDrawDistExtraModels) && (mCharacterFlags & 0x80000000) && mpHelmetModel && mpJoint21) {
                modelPlaceAtMatrix(mpHelmetModel, &mpJoint21->mTransform);
                mpHelmetModel->placeJoints();
                modelUpdateBelowHeightFlag(mpHelmetModel, 0, -1.0f);
                modelDrawJoints(mpHelmetModel, 0, 0);
            }
            if ((u32)level < 0xFF) {
                if (gAlphaLevel != savedLevel) {
                    gAlphaLevel = savedLevel;
                }
                gDrawPass = savedPass;
            }
        }
        if (!(mFlags & 0x100000)) {
            mDrawFlags |= 0x800;
        }
    }
}

// slot 331, draws the weapon model on the hand joint (meHoldWeaponInLeftHand) and the two attached models on joints 0x21 / 0x29
void cCharacter::drawAttachedModels() {
    if (mpWeaponModel && mbShowWeaponModel && unitCanFireSelectedWeapon(asSlots(this))) {
        cJoint* hand = typeData(this)->meHoldWeaponInLeftHand == 1 ? mpJoint25 : mpJoint26;
        if (hand) {
            modelPlaceAtMatrix(mpWeaponModel, &hand->mTransform);
            mpWeaponModel->placeJoints();
            modelUpdateBelowHeightFlag(mpWeaponModel, 0, -1.0f);
            modelDrawJoints(mpWeaponModel, 0, 0);
            modelFinishDraw(mpWeaponModel, -1.0f, 0);
            mCharacterFlags |= 0x40000000;
        }
    }
    if (mpHelmetModel && mpJoint21) {
        modelPlaceAtMatrix(mpHelmetModel, &mpJoint21->mTransform);
        mpHelmetModel->placeJoints();
        modelUpdateBelowHeightFlag(mpHelmetModel, 0, -1.0f);
        modelDrawJoints(mpHelmetModel, 0, 0);
        modelFinishDraw(mpHelmetModel, -1.0f, 0);
    }
    if (mpBackpackModel && mbShowBackpackModel && mpJoint29) {
        modelPlaceAtMatrix(mpBackpackModel, &mpJoint29->mTransform);
        mpBackpackModel->placeJoints();
        modelUpdateBelowHeightFlag(mpBackpackModel, 0, -1.0f);
        modelDrawJoints(mpBackpackModel, 0, 0);
        modelFinishDraw(mpBackpackModel, -1.0f, 0);
    }
}

extern "C" void characterStopWeaponsAndSound(cCharacter* unit) {
    unitStopWeapons(unit);
    characterStopSound(unit);
}

// slot 204 (as cSurfaceVehicle::reduceHealth)
void cCharacter::reduceHealth(int amount, cUnit* attacker) {
    if (unitCanTakeDamage(this)) {
        getMaterial()->addHealth((f32)-amount);
        cDamagedMessage message(reinterpret_cast<cNetObject*>(attacker ? attacker : this), 0, !mRemote);
        message.send(&static_cast<cMsgQueue&>(*this));
        mpLastAttacker = attacker;
    }
}

// a unit in the block stance blocks a melee-blockable bullet that comes from within the type data's angle of its facing
extern "C" int characterCanBlockProjectile(const cCharacter* unit, cProjectile* projectile) {
    if (unit->mbMeleeBlocking && projectile && (projectile->mpBullet->mObjFlags & sProjectileBase::BULLETFLAG_MELEEBLOCKABLE)) {
        cCharacter* self = const_cast<cCharacter*>(unit);   // getTypeData and unitSignedAngleTo take it non-const
        f32 maxAngle = typeData(self)->mfMeleeProjectileBlockMaxAngle;
        if (maxAngle >= 3.1415927f) {
            return 1;
        }
        if (maxAngle == 0.0f) {
            return 0;
        }
        sVector4 toProjectile = psSub3(projectile->mPrevPosition, self->mPosition);
        if (__fabs(unitSignedAngleTo(self, &toProjectile)) < maxAngle) {
            return 1;
        }
    }
    return 0;
}

// the message's direction is the four floats mDirX .. mDirW
static inline void setDirection(cPushMessage& message, const sVector4& direction) {
    *reinterpret_cast<sVector4*>(&message.mDirX) = direction;
}

// the health percentage is above zero
static inline bool hasHealth(cCharacter* unit) {
    return unit->getHealthPercent() > 0;
}

// slot 176, another unit rams this one: the push message takes the strength scaled by the rammer's strength and mass against
// this unit's resistance and mass, kept between 200 and 2000
void cCharacter::applyRamForce(cUnit* other, const sVector4*, f32 strength, sVector4* impulse) {
    if (strength < 200.0f) {
        return;
    }
    f32 rammingStrength = other->getInfo()->mRammingStrength;
    f32 rammerMass = static_cast<cMassInterface&>(*other).getMass();
    strength *= rammingStrength * rammerMass;
    f32 resistance = typeData(this)->mRammingResistance;
    f32 mass = getMass();
    strength /= resistance * mass;
    strength *= 0.1f;
    f32 clamped = clampByOd(strength, 200.0f, 2000.0f);
    bool healthy = hasHealth(this);
    f32 maxY = 10.0f;
    f32 minY = 0.1f;
    if (healthy) {
        if (other->isKindOf(&cSurfaceVehicle::sClass)) {
            maxY = 2.0f;
            minY = 0.5f;
        }
        cPushMessage message;
        message.mpUnit = static_cast<cMovingUnit*>(other);
        message.mStrength = clamped;
        setDirection(message, *impulse);
        message.mMaxY = maxY;
        message.mMinY = minY;
        msgQueueDispatch(&static_cast<cMsgQueue&>(*this), &message, getEventTypeId(gPushMessageTypeIdGuard, gPushMessageTypeId));
    }
}

// the push message's fields from the unit, the strength, the direction's four floats and the y limits
static inline void fillPush(cPushMessage& m, cMovingUnit* unit, f32 strength, const sVector4& d, f32 maxY, f32 minY) {
    m.mpUnit = unit;
    m.mStrength = strength;
    m.mDirX = d.x;
    m.mDirY = d.y;
    m.mDirZ = d.z;
    m.mDirW = d.w;
    m.mMaxY = maxY;
    m.mMinY = minY;
}

void cCharacter::applyBlast(cReflect* source, f32 strength, sVector4* __restrict blast) {
    if ((mFlags2E8 & 3) != 1 && !unitIsCommandedByLocalPlayer(gPlayerControllers, this)) {
        if (!unitIsActive(this)) {
            if (!mpAttachedWeapon || mpAttachedWeapon->mbFiringBlocked) {
                return;
            }
        }
        strength *= gCharacterBlastStrengthBase + randomFloatBelow(gCharacterBlastStrengthRange);
        strength *= getMass();
        blast->y = 0.75f;
        if (source) {
            source = reinterpret_cast<cReflect*>(reinterpret_cast<u8*>(source) + 8);
        }
        cPushMessage message;
        fillPush(message, reinterpret_cast<cMovingUnit*>(source), strength, *blast, 10.0f, 0.0f);
        msgQueueDispatch(&static_cast<cMsgQueue&>(*this), &message, getEventTypeId(gPushMessageTypeIdGuard, gPushMessageTypeId));
    }
}

// slot 201
void cCharacter::queueVoice(int id) {
    if (mpVoicePlayer) {
        mpVoicePlayer->queue(id);
    }
}

// slot 267 (Teleport, as cSurfaceVehicle::teleport): the matrix is the identity turned about y by the angle, at the position's x and z
void cCharacter::teleport(cUnit*, sVector3* position, f32 angle, int order) {
    psCopyMtx44(&mRight, &gIdentityMatrix);
    psMatrixRotateYKeep2(&mRight, angle);
    mPosition.x = position->x;
    mPosition.z = position->z;
    if (!(mFlags2E8 & 1)) {
        mCharacterFlags |= 0x10;
        unitPlaceOnGround(this, 1);
        psCopyMtx44(&spawnMatrix, &mRight);
        if (getLifeState()) {
            worldPlaceModel(gWorld, mpModel, &mRight, 1);
        }
        mFlags |= 0x40000;
    }
    if (!(mFlags2E8 & 1) && !mpPlayer) {
        if (getActionState() != 9) {
            if (mOrderLink.getLinkKind()) {
                mOrderLink.disband();
            }
            cOrder* newOrder = createDefaultOrder(order);
            actionStackReplaceWith(static_cast<cActionStack*>(unitGetActions(asSlots(this))), newOrder);
        }
        unitClearTargetTables(asSlots(this));
    }
}

// slot 211
sVector4Ret cCharacter::getBodyCentre() {
    sVector4Ret position;
    if (mpJoint21) {
        psCopyVec4(&position, &mpJoint21->mTransform.mRow[3]);
        position.y += 0.1f;
        return position;
    }
    cAnimatedModel* model = mpModel;
    psCopyVec4(&position, &mPosition);
    if (model) {
        position.y += model->mBoundingRadius / 2.0f;
    }
    return position;
}

// slot 66 (as surfaceVehicleSetPolynodeDisplayListCommand)
void cCharacter::setPolynodeDisplayListCommand(int lines) {
    if (mpModel && mpModel->mpNode && mpModel->mpNode->mpPolynode) {
        polynodeSetDisplayListCommand(static_cast<cPolynode*>(mpModel->mpNode->mpPolynode), lines);
    }
    if (mpWeaponModel && mpWeaponModel->mpNode && mpWeaponModel->mpNode->mpPolynode) {
        polynodeSetDisplayListCommand(static_cast<cPolynode*>(mpWeaponModel->mpNode->mpPolynode), lines);
    }
    if (mpHelmetModel && mpHelmetModel->mpNode && mpHelmetModel->mpNode->mpPolynode) {
        polynodeSetDisplayListCommand(static_cast<cPolynode*>(mpHelmetModel->mpNode->mpPolynode), lines);
    }
    if (mpBackpackModel && mpBackpackModel->mpNode && mpBackpackModel->mpNode->mpPolynode) {
        polynodeSetDisplayListCommand(static_cast<cPolynode*>(mpBackpackModel->mpNode->mpPolynode), lines);
    }
}

// slot 320
sVector4Copy* cCharacter::getCamPos() {
    if (gNumLocalViews > 1) {
        return &typeData(this)->mMultiplayerCamPos;
    }
    return &typeData(this)->mCamPos;
}

// slot 322
sVector4Copy* cCharacter::getCamPos2() {
    return &typeData(this)->mCamPos2;
}

// slot 321
sVector4Copy* cCharacter::getCamLookPos() {
    if (gNumLocalViews > 1) {
        return &typeData(this)->mMultiplayerCamLookPos;
    }
    return &typeData(this)->mCamLookPos;
}

// slot 323
sVector4Copy* cCharacter::getCamLookPos2() {
    if (gNumLocalViews > 1) {
        return &typeData(this)->mMultiplayerCamLookPos;
    }
    return &typeData(this)->mCamLookPos2;
}

// const
// slot 324 (cUnitPartB4's slot 156)
sVector4Copy* cCharacter::getCamFocusOffset() const {
    if (mpModel) {
        f32 height = 1.9f * mpModel->mBoundingRadius;
        typeData(this)->mCamFocusOffset.y = height;
    }
    return &typeData(this)->mCamFocusOffset;
}

// slot 325
sVector4Copy* cCharacter::getPivotOffset() {
    return &typeData(this)->mPivotOffset;
}

// the jump starts: its sound plays once (the handle clears itself when the sound ends)
extern "C" void characterPlayJumpSound(cCharacter* unit) {
    if (!unit->mJumpSoundHandle && typeData(unit)->mJumpSoundBase) {
        unit->mJumpSoundHandle = soundPlay(typeData(unit)->mJumpSoundBase, 'CHA3', &unit->mJumpSoundHandle, &unit->mPosition, soundClearOwnerHandle, 0, 0, 0);
    }
}

// the slide starts: its sound plays once
extern "C" void characterPlaySlideSound(cCharacter* unit) {
    if (!unit->mSlideSoundHandle && typeData(unit)->mSlideSoundBase) {
        unit->mSlideSoundHandle = soundPlay(typeData(unit)->mSlideSoundBase, 'CHA4', &unit->mSlideSoundHandle, &unit->mPosition, soundClearOwnerHandle, 0, 0, 0);
    }
}

// the slide sound ends with the slide
extern "C" void characterEndSlideSound(cCharacter* unit) {
    if (unit->mSlideSoundHandle && unitGetActions(asSlots(unit))->mpCurrent && unitGetActions(asSlots(unit))->mpCurrent->getOrderType() != 0x15) {
        soundHandleMuteLoopOrLetPlayOut(&unit->mSlideSoundHandle);
    }
}

// slot 221
void cCharacter::exitCarrier(cUnit* target, u8 seatIndex, const sVector3* direction, f32 spread) {
    f32 s;
    sVector4* matrix = reinterpret_cast<sVector4*>(getBody()->mTransform);
    mpExitedCarrier = target;
    sVector4 position;
    sVector4 facing;
    if (target->getModel() && objectIsLive(target)) {
        sSeat* seat = target->getSeats()->getSeat(seatIndex);
        if (seatHasNoExit(reinterpret_cast<cOrderUnit*>(seat))) {
            sSeat* chosen = target->getSeats()->getRandomExitSeat();
            if (!chosen) {
                chosen = seat;
            }
            sSeatAttach* attach = chosen->mpAttach;
            psCopyVec4(&facing, &attach->mMatrix[2]);
            psCopyVec4(&position, &attach->mPosition);
            if (chosen->mpUnit) {
                f32 radius = mpModel->mBoundingRadius;
                sVector4 halfExtent = psScale4(psScale4(facing, radius), 0.5f);
                psSubVec3(&position, &position, &halfExtent);
            }
        } else {
            psCopyVec4(&position, &seat->mpAttach->mPosition);
            psCopyVec4(&facing, direction);
        }
    } else {
        psCopyVec4(&position, &target->mPosition);
        psCopyVec4(&facing, &target->mForward);
    }
    facing.y = 0.0f;
    f32 angle = randomFloatBelow(0.017453292f * (2.0f * spread)) - 0.017453292f * spread;
    s = (f32)sin(angle);
    f32 c = (f32)cos(angle);
    turnXZ(facing, s, c);
    *reinterpret_cast<cMatrix4x4*>(matrix) = gIdentityMatrix;
    matrixBuildRightUpForward(matrix, &facing);
    psCopyVec4(&matrix[3], &position);
    matrix[3].y += 0.5f;
}

// the camera block 0x250-0x333 is the second base sUnitCamera (its inline constructor runs before the vptr store)
cCharacterBase::cCharacterBase() {
    mBAN_Model = 0;
    mAnimationSet = 0;
    mDistantLowResModel = 0;
    mModel = 0;
    mWeaponModel = 0;
    meHoldWeaponInLeftHand = 0;
    mHelmetModel = 0;
    mBkPackModel = 0;
    mfDrawDistLowestLODModel = 150.0f;
    mfDrawDistExtraModels = 75.0f;
    mfDrawDistPassenger = 75.0f;
    mAnimationTriggeredEffectManager = 0;
    mStunnedEffect = 0;
    mTakingDamageInCoverEffect = 0;
    mYOffset = 0.0f;
    mass = 0.0f;
    mImpactMass = 0.0f;
    buoyancy = 0.0f;
    driveAccln = 0.0f;
    brakingAccln = 0.0f;
    maxSlope = 0.0f;
    ForwardSpeed = 5.0f;
    BackwardSpeed = 3.0f;
    StrafeSpeed = 3.0f;
    RollSpeed = 4.0f;
    swimSpeed = 1.0f;
    walkAnimSpeed = 2.0f;
    runAnimSpeed = 4.25f;
    BackwardsAnimSpeed = 4.0f;
    walkRunTransitionSpeed = 2.0f;
    mEvasiveCircleStrafeSpiralFactor = 1.0f;
    mpAIHitReactionData = 0;
    mpPlayerHitReactionData = 0;
    mfMeleeProjectileBlockMaxAngle = 1.571f;
    mMeleeBlockEffectRampUpTime = 0.0f;
    mMeleeBlockEffectRampDownTime = 0.0f;
    velDamping = 0.0f;
    maxTurnRate = 0.0f;
    turnAccln = 0.0f;
    turnDamping = 0.0f;
    mTurnDampingScale = 0.0f;
    mTypeFlags = 0;
    mTouchShapeMask = 0;
    mCollisionUpkickScale = 0.0f;
    mWpEffectiveRange = 0.0f;
    mWeaponLoads = 0;
    mPlayerWeaponLoads = 0;
    mMeleeWeapon = 0;
    mPlayerMeleeWeapon = 0;
    mMeleeCombat = 0;
    mDelayBetweenCombatMoves = 0.5f;
    meCanDoEvasiveJump = 1;
    mStunTime = 0.5f;
    mExplodeType = 0;
    mFootPrints = 0;
    mJumpPrints = 0;
    mMeleeBlockDuskKickup = 0;
    mBlockedImpactSurfaceType = -1;
    mBlockedImpactEffect = 0;
    mBlockedImpactSound = 0;
    mJumpSoundBase = 0;
    mKilledSoundBase = 0;
    mSlideSoundBase = 0;
    mMeleeBlockSound = 0;
    mTroopVoiceManagerBase = 0;
    mJumpHeight = 0.0f;
    mPlummetTime = 3.0f;
    mfGroundLightFactor = 1.0f;
    mfGroundLightColourSaturation = 0.0f;
    mDodgeConfusionTime = 1.0f;
    mMaxTimeInWater = 30.0f;
    mMaxDrownTime = 40.0f;
    mDrownDamageRate = 1;
    mPathFindingMaxGradient = 2;
    mPathFindingMinWaterDepth = 0;
    mPathFindingMaxWaterDepth = 4;
}

void cCharacterBase::onLevelLoaded() {
    cUnitBase::onLevelLoaded();
    mUnitFlags &= 0x11B;
    if (mImpactMass <= 0.0f) {
        mImpactMass = mass;
    }
    if (mCollisionUpkickScale <= 0.0f) {
        mCollisionUpkickScale = 0.3f;
    }
    buoyancy = clampInPlace(buoyancy, 0.0f, 1.0f);
    maxSlope = clampInPlace(maxSlope, 0.17453292f, 1.5707964f);
    maxSlope = (f32)cos(maxSlope);
    maxTurnRate = 0.017453292f * maxTurnRate;
    mTouchShapeMask = 0x801003C0;                        // a flag mask, not an address
    mTypeFlags = armyGetMask(mArmy) | 0x100;
    if (mMaxDrownTime <= 0.0f) {
        mMaxDrownTime = 1.0f;
        mDrownDamageRate = mMaxHealth;
    } else {
        mDrownDamageRate = (u16)(mMaxHealth / mMaxDrownTime);
    }
}

extern "C" void characterCreateMeleeWeapon(cCharacter* unit, cMeleeWeaponBase* weapon, cAnimatedModel* model);
extern "C" void characterCreatePlayerMeleeWeapon(cCharacter* unit, cMeleeWeaponBase* weapon, cAnimatedModel* model);

// an attached model: the old one deleted, a new instance made from the type data's resource (0 without one)
#define REPLACE_MODEL(model, resource)                                                     \
    delete model;                                                                          \
    if (base->resource) {                                                                  \
        model = static_cast<cAnimatedModel*>(new cModelInstance(base->resource, this, 0));   \
    } else {                                                                               \
        model = 0;                                                                         \
    }

// slot 14
void cCharacter::onLevelLoaded() {
    cAttachedWeapon* weapon;
    cCharacterBase* base = typeData(this);
    if (!base) {
        return;
    }
    unitPlaceOnGround(this, 0);
    onLevelLoaded__5cUnitFv(this);
    if (mStartWaypoint && !mStartWaypoint->isKindOf(&cWaypoint::sClass)) {
        mStartWaypoint = 0;
    }
    unitSetModel(this, 1, getTypeFlags(), 1);
    if (!mpModel) {
        return;
    }
    REPLACE_MODEL(mpWeaponModel, mWeaponModel)
    REPLACE_MODEL(mpHelmetModel, mHelmetModel)
    REPLACE_MODEL(mpBackpackModel, mBkPackModel)
    REPLACE_MODEL(mpDistantModel, mDistantLowResModel)
    characterCreateWeapon(this, base->mWeaponLoads, mpWeaponModel);
    characterCreatePlayerWeapon(this, base->mPlayerWeaponLoads, mpWeaponModel);
    characterCreateMeleeWeapon(this, base->mMeleeWeapon, mpWeaponModel);
    characterCreatePlayerMeleeWeapon(this, base->mPlayerMeleeWeapon, mpWeaponModel);
    if (base->mAnimationSet) {
        cAnimatedModel* model = mpModel->getAnimatedModel();
        cTroopAnimationStateMachine* animation = getAnimationStateMachine();
        animation->setup(this, base->mAnimationSet, model);
        animation->mIdleAnim = 10;
        animSetState(animation, 1, 1.0f);
        if (base->mWeaponLoads) {
            animation->mReloadTime = base->mWeaponLoads->ReloadTime;
        }
        if (base->mAnimationTriggeredEffectManager) {
            animation->mpEffectManager = base->mAnimationTriggeredEffectManager;
        }
    }
    if (mFlags & 0x80) {
        mFlags |= 0x1200;
    }
    mFlags |= 0x100;
    mUnitFlags |= base->mUnitFlags;
    refreshModelPlacement(1);
    if (getLifeState() && getLifeState() != 1) {
        setState(1);
    }
    if (getLifeState() == 1) {
        unitActivate(this);
    }
    if (mStartWaypoint) {
        unitStartAction(reinterpret_cast<cUnitBrain*>(mpBrain), new cFollowWaypointOrder(asSlots(this), 0, mStartWaypoint, &gOrigin, base->mWpEffectiveRange));
    } else {
        unitStartAction(reinterpret_cast<cUnitBrain*>(mpBrain), createDefaultOrder(0));
    }
    psCopyVec4(&mLastFreePosition, &mPosition);
    cAnimatedModel* shape = getModel();
    u32 shapeFlags = shape->mShapeFlags;
    if (shapeFlags & 0x1000000) {
        modelSetShapeFlags(shape, shapeFlags & ~0x1000000);
    }
    unitSetArmy(this, getInfo()->mArmy);
    if (base->mTroopVoiceManagerBase) {
        mpVoicePlayer = new (gLevelTag, 1) cTroopVoicePlayer(base->mTroopVoiceManagerBase, mOwnerArmy, this);
        if (mpVoicePlayer) {
            mpVoicePlayer->mPosition = &mPosition;
        }
    }
    weapon = mpAttachedWeapon;
    if (weapon) {
        weaponTableAddWeapon(unitGetWeapons(asSlots(this)), weapon, 0);
    }
    if (mId & 1) {
        mCharacterFlags |= 0x20000000;
    }
}

// slot 15
void cCharacter::onLevelStart() {
    onLevelStart__5cUnitFv(this);
    unitPlaceOnGround(this, 1);
    if (unitGetActions(asSlots(this))->mpCurrent && unitGetActions(asSlots(this))->mpCurrent->getOrderType() == 1 && !unitHasLocalPlayer(this)) {
        actionStackStopCurrent(unitGetActions(asSlots(this)));
        cOrder* orders = createDefaultOrder(0);
        actionStackPushAction(unitGetActions(asSlots(this)), orders);
    }
}

// slot 247 (position + forward as psAdd3IntoBXy)
cOrder* cCharacter::createDefaultOrder(int flag) {
    cOrderUnit* self = asSlots(this);
    if (self->getMoveController()) {
        sVector4 ahead = psAdd3(mPosition, mForward);
        self->getMoveController()->turnTowardsPosition(&ahead);
    }
    if (mRemote) {
        return new cRemoteCharacterOrder(self, 0);
    }
    if (flag) {
        cCharacterBase* base = typeData(this);
        return createIdleOrder(base, base->mWpEffectiveRange);
    }
    if (unitHasLocalPlayer(this)) {
        return new cWaitOrder(self, 0, 0, 0.0f);
    }
    return new cStopAndGuardOrder(self, 0, &mPosition, getInfo()->mDefensiveRadius);
}

// the weapon the unit carries, made from the type data's weapon on the weapon model's node
extern "C" void characterCreateWeapon(cCharacter* unit, sWeaponBase* type, cAnimatedModel* model) {
    if (type && model) {
        unit->mpAttachedWeapon = reinterpret_cast<cAttachedWeapon*>(weaponCreateFromType(type, unit, reinterpret_cast<sTreeNode*>(model->mpNode), 0));
    } else {
        unit->mpAttachedWeapon = 0;
    }
}

// the same for the player's weapon
extern "C" void characterCreatePlayerWeapon(cCharacter* unit, sWeaponBase* type, cAnimatedModel* model) {
    if (type && model) {
        unit->mpPlayerWeapon = reinterpret_cast<sPlayerWeaponData*>(weaponCreateFromType(type, unit, reinterpret_cast<sTreeNode*>(model->mpNode), 0));
    } else {
        unit->mpPlayerWeapon = 0;
    }
}

extern "C" void characterCreateMeleeWeapon(cCharacter*, cMeleeWeaponBase*, cAnimatedModel*) {
}

extern "C" void characterCreatePlayerMeleeWeapon(cCharacter*, cMeleeWeaponBase*, cAnimatedModel*) {
}

// slot 7
void cCharacter::onPropertyChanged(const cFxString& name, int index) {
    if (name.mpRep == cFxString("Mat").mpRep) {
        unitPlaceOnGround(this, 0);
        refreshModelPlacement(1);
    }
}

// slot 7
void cCharacterBase::onPropertyChanged(const cFxString& name, int index) {
    cFxString("mModel");
}

// slot 286
void cCharacter::refreshModelPlacement(int forced) {
    u32 flags = mFlags;
    mCharacterFlags &= 0x7FFFFFFF;
    if (((flags & 0x20000) || forced) && mpModel && (forced || (mDrawFlags & 1))) {
        if (mUpdateLod <= 1) {
            mCharacterFlags |= 0x80000000;
        }
        mpModel->placeJoints();
        if (mpWeaponModel) {
            cJoint* joint = typeData(this)->meHoldWeaponInLeftHand == 1 ? mpJoint25 : mpJoint26;
            if (joint) {
                modelPlaceAtMatrix(mpWeaponModel, &joint->mTransform);
                mpWeaponModel->placeJoints();
            }
        }
        if (mpHelmetModel && mpJoint21) {
            modelPlaceAtMatrix(mpHelmetModel, &mpJoint21->mTransform);
            mpHelmetModel->placeJoints();
        }
        if (mpBackpackModel && mpJoint29) {
            modelPlaceAtMatrix(mpBackpackModel, &mpJoint29->mTransform);
            mpBackpackModel->placeJoints();
        }
        mFlags &= ~0x20000;
    }
}

// slot 94
int cCharacter::getAimPoint(sVector4* aim, cAttachedWeapon* weaponView, int fade) {
    cAnimatedModel* model = getModel();
    cWeapon* weapon = reinterpret_cast<cWeapon*>(weaponView);
    u32 viewBits = model->mFlags & 0x3C;
    bool hasViewBits = viewBits != 0;
    bool highBit474 = mCharacterFlags >> 31;
    if (weapon) {
        cUnit* owner = reinterpret_cast<cUnit*>(weapon->mpOwner);
        cUnit* target = unitFindCoverAgainst(this, &owner->mPosition);
        if (target) {
            int found = 0;
            if (weaponIsBulletBallistic(weapon)) {
                psCopyVec4(aim, target->getModel()->mWorldEntry);
                sVector4 nearOffset = psScale4(target->mForward, target->getModel()->mBoundingRadius);
                found = 1;
                psPairSumSq(psSubVec3KeepXy(aim, aim, &nearOffset));
            } else {
                int own = weaponGetEffectivenessAgainstKind(weapon, (u8)cUnit::getGroupType());
                if (weaponGetEffectivenessAgainstKind(weapon, 0x19) > own) {
                    found = target->getAimPoint(aim, weaponView, 0);
                }
            }
            if (found) {
                return 1;
            }
        }
    }
    if (hasViewBits) {
        if (!highBit474) {
            psCopyVec4(aim, mpModel->mWorldEntry);
        } else {
            switch (getAnimationStateMachine()->mState) {
            case 0x10:
            case 0x11:
            case 0x12:
                psCopyVec4(aim, mpModel->mWorldEntry);
                break;
            case 0xE:
            case 0xF:
            case 0x18:
                psCopyVec4(aim, &mPosition);
                break;
            case 0x1C:
            case 0x1D: {
                sVector4Ret top = getHeadPosition();
                psCopyVec4(aim, &top);
                break;
            }
            default:
                if (getAnimationStateMachine()->mOverlayKind == 1 || getAnimationStateMachine()->mOverlayKind == 10) {
                    psCopyVec4(aim, mpModel->mWorldEntry);
                } else {
                    sVector4Ret top = getHeadPosition();
                    psCopyVec4(aim, &top);
                    aim->y += -0.35f;
                }
                break;
            }
        }
    } else {
        psCopyVec4(aim, mpModel->mWorldEntry);
    }
    if (weapon && fade) {
        f32 amount = weaponUpdateCharacterStampFade(weapon, this);
        if (amount > 0.0f) {
            f32 rest = 1.0f - amount;
            sVector4 blended = psAdd3(psScale4(mLastAimPosition, amount), psScale4(*aim, rest));
            psCopyVec4(aim, &blended);
        }
    }
    return 1;
}

// slot 319
sVector4Ret cCharacter::getHeadPosition() {
    const sVector4* source = mpJoint21 ? &mpJoint21->mTransform.mRow[3] : &mPosition;
    sVector4Ret result;
    result.x = source->x;
    result.y = source->y;
    result.z = source->z;
    result.w = source->w;
    return result;
}

int cCharacter::getMovementState(int) {
    cOrderUnit* self = asSlots(this);
    if (self->getMoveController()->isJumping()) {
        return 1;
    }
    if (self->getCharacterMovementController()->getJumpKind()) {
        return 2;
    }
    cCharacterMovementController* controller = self->getCharacterMovementController();
    int moving = controller->isSwimming();
    int state = 4;
    if (moving) {
        state = 3;
    }
    return state;
}

// slot 39
int cCharacterMovementController::getJumpKind() {
    return mJumpKind;
}

// slot 250
cOrder* cCharacter::createDodgeOrder(void* arg) {
    cOrder* order = new cDodgeOrder(asSlots(this), reinterpret_cast<cOrderUnit*>(reinterpret_cast<u8*>(arg) + 8));
    mDodgeCooldown = 60.0f;
    return order;
}

// the 2D turn of flatQuadAlongSegment / flatQuadFromPlacement (cBloomEffect): four xz rows
struct sMatrixXZ {
  sVectorXZ mRow[4];
};

extern "C" {
void flatQuadAlongSegment(sMatrixXZ* out, f32 a, f32 b, const sVector4Ret* target, const sVector4* origin);
void flatQuadFromPlacement(sMatrixXZ* out, f32 a, f32 b, const sMatrix* placement);
}

extern sVector4 gCameraFadeLookPoint;               // cSceneryCluster: the point characterGetCameraFadeAlpha measures the line of sight to
extern sU8ColorInit kColourByteCyan;           // engineConstants: (0, 255, 255, 255)
extern cMsgClassId gCharacterMsgClassId;            // cCharacter's handler list, defined with the static initialiser

// shows the first joint of the kind below the tree head, alone
static inline void showJoint(cJoint* tree, u32 kind) {
    cJoint* joint = jointFindByKind(tree, kind, 0);
    if (joint) {
        jointTreeSetVisible(joint, 1, 0);
    }
}

// the matrix rows (x, 0, z, 0) of a 2D one
static inline sVectorXZ operator-(const sVectorXZ& a, const sVectorXZ& b) {
    sVectorXZ r;
    r.x = a.x - b.x;
    r.z = a.z - b.z;
    return r;
}

static inline void setRowsXZ(sMatrix& m, const sMatrixXZ& turn) {
    for (int i = 0; i < 4; i++) {
        m.mRow[i].x = turn.mRow[i].x;
        m.mRow[i].z = turn.mRow[i].z;
        m.mRow[i].y = 0.0f;
        m.mRow[i].w = 0.0f;
    }
}

// slot 251
bool cCharacter::canDodge() {
    cOrderUnit* self = asSlots(this);
    if (mDodgeCooldown <= 0.0f && mbDodgeEnabled && self->getMoveController()) {
        return !self->getMoveController()->isSwimming();
    }
    return false;
}

// slot 202, true while the voice player has a radio line in effect (0x30: none)
bool cCharacter::isRadioLineActive() {
    cTroopVoicePlayer* voice = mpVoicePlayer;
    if (voice) {
        return voice->mRadioId != 0x30;
    }
    return false;
}

extern "C" void characterUpdateLastAim(cCharacter* unit) {
    unit->getAimPoint(&unit->mLastAimPosition, 0, 0);
    unit->mLastAimTime = gGameTime;
}

// the handler of cAIDodgeMessage (SetUnitAI)
bool cCharacter::onAIDodge(cAIDodgeMessage* msg) {
    mbDodgeEnabled = msg->mValue;
    return true;
}

// slot 309, the colour blended toward kColourByteCyan by the pulse of mDrownPulsePhase while the controller answers slot 8
sU8Color cCharacter::applyDrownTint(sU8Color colour) {
    cOrderUnit* self = asSlots(this);
    if (self->getMoveController()->isSwimming()) {
        f32 pulse = sin(mDrownPulsePhase);
        f32 blend = 0.5f * (pulse * pulse);
        f32 keep = 1.0f - blend;
        sU8Color result;
        result.r = blend * kColourByteCyan.r + keep * colour.r;
        result.g = blend * kColourByteCyan.g + keep * colour.g;
        result.b = blend * kColourByteCyan.b + keep * colour.b;
        result.a = colour.a;
        return result;
    }
    return colour;
}

// slot 269
bool cCharacter::isMovingInFormation() {
    int state = asSlots(this)->getCharacterMover()->mGoal.mMode;
    if (state == 3) {
        return true;
    }
    if (state == 0 || state == 1) {
        return mOrderLink.getLinkKind() == 2;
    }
    return false;
}

extern "C" bool characterOrderInJump(cCharacter* unit) {
    if (unitGetActions(asSlots(unit))->mpCurrent) {
        return unitGetActions(asSlots(unit))->mpCurrent->isInJump();
    }
    return false;
}

bool cOrder::isInJump() {
    return false;
}

extern "C" bool characterOrderJumpFalling(cCharacter* unit) {
    if (unitGetActions(asSlots(unit))->mpCurrent) {
        return unitGetActions(asSlots(unit))->mpCurrent->isFalling();
    }
    return false;
}

bool cOrder::isFalling() {
    return false;
}

// the clamp is clampByOd on the named side
// the alpha of a model in front of the camera: 0 on the line of sight toward gCameraFadeLookPoint, opaque from a distance
// sqrt(7) times the length of the line to the side
extern "C" int characterGetCameraFadeAlpha(cCharacter* unit, cAnimatedModel* model) {
    sVector4 eye = gCurrentView->mAttach.mPosition;
    sVector4 forward = gCurrentView->mAttach.mForward;
    psCopyVec4(&forward, &normalizedXyz(forward));
    sVector4 ahead = psScale4XyFirst(forward, vecLength(&psSub3(gCameraFadeLookPoint, eye)));
    psCopyVec4(&forward, &ahead);
    sVectorXZ aheadXZ;
    sVectorXZ toModel;
    aheadXZ.x = forward.x;
    aheadXZ.z = forward.z;
    toModel.x = model->mWorldEntry[0] - eye.x;
    toModel.z = model->mWorldEntry[2] - eye.z;
    f32 lengthSq = aheadXZ.x * aheadXZ.x + aheadXZ.z * aheadXZ.z;
    f32 length = psSqrtNewton(lengthSq);
    f32 along = (aheadXZ.x * toModel.x + aheadXZ.z * toModel.z) / length;
    f32 square = along * along;
    f32 side = (square - 1.0f) / 6.0f;
    side = clampByOd(side, 0.0f, 1.0f);
    f32 alpha = 255.99f * psSqrtNewton(side);
    if (alpha < 16.0f) {
        alpha = 0.0f;
    }
    if (alpha > 240.0f) {
        alpha = 255.99f;
    }
    return (u8)alpha;
}

// slot 194
int cCharacter::canWeaponHitTarget(cWeapon* weapon, cWorldObject* target, const sMatrix* muzzle, int useMuzzle) {
    if (weapon) {
        bool shapeFlags = (getModel()->mFlags & 0x3C) != 0;
        bool aimFlag = (mCharacterFlags >> 30) & 1;
        if ((muzzle && useMuzzle) || (shapeFlags && aimFlag)) {
            return weaponCanHitTarget(weapon, target, muzzle, useMuzzle);
        }
        if (weaponIsSecondResultFresh(weapon, target)) {
            return weapon->mbShotClear;
        }
        sSegment segment;
        psCopyVec4(&segment.mStart, getModel()->mWorldEntry);
        cAnimatedModel* model = getModel();
        segment.mStart.y += 0.5f * model->mBoundingRadius;
        if (!target->getAimPoint(&segment.mEnd, reinterpret_cast<cAttachedWeapon*>(weapon), 0)) {
            if (target->getRenderable()) {
                psCopyVec4(&segment.mEnd, target->getRenderable()->getModel()->mWorldEntry);
            } else {
                return 0;
            }
        }
        int clear = weaponIsShotPathClear(weapon, target, &segment);
        weaponStoreSecondResult(weapon, clear, target);
        return clear;
    }
    return 0;
}

// the aim position of a unit, half its model's radius above the model's centre
extern "C" void characterGetAimPosition(cCharacter* unit, sVector4* position) {
    psCopyVec4(position, unit->getModel()->mWorldEntry);
    cAnimatedModel* model = unit->getModel();
    position->y += 0.5f * model->mBoundingRadius;
    position->w = 1.0f;
}

extern "C" u32 characterGetReticuleMode(cCharacter* unit) {
    if (unit->mPlayerReticuleMode && unit->mpPlayer) {
        return unit->mPlayerReticuleMode;
    }
    if (unit->mReticuleMode) {
        return unit->mReticuleMode;
    }
    return 0;
}

// slot 329, hides the joints of the model, then shows the ones the vehicle's seat shows (all for display types 3
// and 4); the joint of kind 0x35 or 0x28 found last, 0 for the display types 3 and 4
cJoint* cCharacter::showSeatJoints(cUnit* vehicle) {
    cJoint* grip;
    cJoint* hand;
    cJoint* tree = reinterpret_cast<cJoint*>(mpModel->mpNode);
    cJoint* found = 0;
    if (tree) {
        cSeatBase** seats = vehicle->getSeatData();
        if (seats) {
            mbShowWeaponModel = 0;
            mbShowBackpackModel = 0;
            jointTreeSetVisible(tree, 0, 1);
            showJoint(tree, 0x21);
            hand = jointFindByKind(tree, 0x35, 0);
            if (hand) {
                jointTreeSetVisible(hand, 1, 0);
                found = hand;
            }
            showJoint(tree, 0x22);
            showJoint(tree, 0x9B);
            showJoint(tree, 0x9C);
            int display = seats[mSeatIndex]->DisplayType;
            if (display == 2) {
                showJoint(tree, 0x2D);
                showJoint(tree, 0x36);
                showJoint(tree, 0x33);
                showJoint(tree, 0x3C);
                grip = jointFindByKind(tree, 0x28, 0);
                if (grip) {
                    jointTreeSetVisible(grip, 1, 0);
                    found = grip;
                }
                showJoint(tree, 0x9A);
                showJoint(tree, 0x29);
            } else if (display == 3 || display == 4) {
                jointTreeSetVisible(tree, 1, 1);
                found = 0;
            }
        }
    }
    return found;
}

// slot 330, shows every joint of the model again
void cCharacter::showAllJoints() {
    cJoint* tree = jointTree(this);
    if (tree) {
        jointTreeSetVisible(tree, 1, 1);
    }
    mbShowWeaponModel = 1;
    mbShowBackpackModel = 1;
}

// plays the animation of the vehicle seat (0x1F, 0x20 for seat 0, 0x21); true when it already plays
extern "C" bool characterPlaySeatAnimation(cCharacter* unit, cOrderUnit* vehicle, u8 seat) {
    cSeatBase* type = vehicle->getSeatBase(seat);
    cOrderUnit* occupant = vehicle->getSeat(seat);
    int display = type->DisplayType;
    s32 occupied = occupant->mSeatWeapon;
    int animation;
    if (display == 3) {
        animation = 0x1F;
    } else if (seat == 0) {
        animation = 0x20;
    } else if (!occupied || display == 4) {
        animation = 0x21;
    } else {
        animation = 0x1F;
    }
    cTroopAnimationStateMachine* controller = unit->getAnimationStateMachine();
    if (animation == controller->mState) {
        return true;
    }
    animSetState(controller, animation, 1.0f);
    return false;
}

// slot 186
int cCharacter::getTargetClassMask() {
    return 8;
}

// slot 198, the turn toward the aim position (slot 319) from the joint 0x2A (or the unit's position): flatQuadAlongSegment when
// the target is far enough in xz, else flatQuadFromPlacement on the unit's matrix; the 2D rows come back as x / z of the matrix rows
sMatrix cCharacter::getShadowQuad(f32 a, f32 b) {
    sVector4Ret target = getHeadPosition();
    const sVector4* from = mpJoint2A ? &mpJoint2A->mTransform.mRow[3] : &mPosition;
    f32 targetZ = target.z;
    sVector4 origin = *from;
    sVectorXZ targetXZ;
    targetXZ.x = target.x;
    targetXZ.z = targetZ;
    sVectorXZ originXZ;
    originXZ.x = origin.x;
    originXZ.z = origin.z;
    sVectorXZ offset = targetXZ - originXZ;
    sMatrix result;
    if (offset.x * offset.x + offset.z * offset.z >= 0.0016f) {
        sMatrixXZ turn;
        flatQuadAlongSegment(&turn, a, b, &target, &origin);
        setRowsXZ(result, turn);
    } else {
        sMatrixXZ turn;
        flatQuadFromPlacement(&turn, a, b, reinterpret_cast<const sMatrix*>(&mRight));
        setRowsXZ(result, turn);
    }
    return result;
}

void cSteepSlopeMessage::send(void* queue) {
    msgQueueDispatch(queue, this, getEventTypeId(gSteepSlopeMessageTypeIdGuard, gSteepSlopeMessageTypeId));
}

void cPushMessage::send(void* queue) {
    msgQueueDispatch(queue, this, getEventTypeId(gPushMessageTypeIdGuard, gPushMessageTypeId));
}

u16 cCharacter::getMaxHealth() {
    return typeData(this)->mMaxHealth;
}

const u32* cCharacter::getDamageTypes(int) {
    return typeData(this)->mDamageType;
}

const f32* cCharacter::getDamageFactors(int) {
    return typeData(this)->mDamageFactor;
}

f32 cCharacter::getDefaultDamageFactor(int) {
    return typeData(this)->mDefaultDamageFactor;
}

cNodeHierarchy* cCharacter::getDeadModel() {
    return 0;
}

void* cCharacter::getClassId() {
    return &gCharacterMsgClassId;
}

// the type code (cWorldObject::getUpdateKey)
int cCharacter::getUpdateKey() {
    return 0x50000000;
}

// the type code (cWorldObject::getDrawKey)
int cCharacter::getDrawKey() {
    return 0x50000000;
}

// slot 287, passes the other unit to the movement controller (cCharacterMovementController::ignored)
void cCharacter::onTouchObject(cUnit* other, sVector4*) {
    asSlots(this)->getCharacterMovementController()->ignored(reinterpret_cast<int>(other));
}

bool cCharacter::isTransferable() {
    return true;
}

void cCharacter::setScriptedFlag(int enable) {
    if (enable) {
        mCharacterFlags |= 0x01000000;
    } else {
        mCharacterFlags &= ~0x01000000;
    }
}

sVector4Copy* cCharacter::getMeleePivotOffset() {
    return &typeData(this)->mMeleePivotOffset;
}

sVector4Copy* cCharacter::getMeleeCamLookPos() {
    return &typeData(this)->mMeleeCamLookPos;
}

sVector4Copy* cCharacter::getMeleeCamPos() {
    return &typeData(this)->mMeleeCamPos;
}

int cCharacter::getUnitCategory() {
    return 1;
}

cAttachedWeapon* cCharacter::getPrimaryWeapon() {
    return mpAttachedWeapon;
}

// slot 259, the facing: the joint 0x21's forward row when mCharacterFlags bit 31 is set and it has one
sVector4Ret cCharacter::getFacing() {
    sVector4Ret result;
    if (mCharacterFlags & 0x80000000) {
        const sVector4* source = mpJoint21 ? &mpJoint21->mTransform.mRow[2] : &mForward;
        result.x = source->x;
        result.y = source->y;
        result.z = source->z;
        result.w = source->w;
        return result;
    }
    result.x = mForward.x;
    result.y = mForward.y;
    result.z = mForward.z;
    result.w = mForward.w;
    return result;
}

f32 cCharacter::getSightCone() {
    return typeData(this)->mSightCone;
}

f32 cCharacter::getSightRange() {
    return typeData(this)->mSightRange;
}

f32 cCharacter::getRetargetTime() {
    return typeData(this)->mRetargetTime;
}

int cCharacter::getPickupType() {
    return 2;
}

int cCharacter::canBeTargeted() {
    return 1;
}

f32 cCharacter::getSwimBackSpeed() {
    return getAnimationStateMachine()->mSwimBackSpeed;
}

f32 cCharacter::getSwimSpeed() {
    return getAnimationStateMachine()->mSwimSpeed;
}

f32 cCharacter::getMaxTurnRate() {
    return typeData(this)->maxTurnRate;
}

f32 cCharacter::getStrafeSpeed() {
    return typeData(this)->StrafeSpeed;
}

f32 cCharacter::getBackwardSpeed() {
    return typeData(this)->BackwardSpeed;
}

f32 cCharacter::getPatrolSpeed() {
    return getAnimationStateMachine()->mWalkSpeed[0];
}

f32 cCharacter::getForwardSpeed() {
    return typeData(this)->ForwardSpeed;
}

f32 cCharacter::getTurnDamping() {
    return typeData(this)->turnDamping;
}

// slot 191, the time in water over the type data's longest time in water, 0 to 1
f32 cCharacter::getDrownFraction() {
    f32 max = typeData(this)->mMaxTimeInWater;
    f32 fraction = mTimeInWater / max;
    return clampByNamedDifferences(fraction, 0.0f, 1.0f);
}

// the air left, 1 - slot 191
f32 cCharacter::getAir() {
    return 1.0f - getDrownFraction();
}

f32 cCharacter::getMaxTimeInWater() {
    return typeData(this)->mMaxTimeInWater;
}

void cCharacter::updateFlightPhysics() {
}

f32 cCharacter::getPitch() {
    return mAimAngles.x;
}

// slot 192, the heading of the facing (atan2 of x over z)
f32 cCharacter::getHeading() {
    sVector4 forward = *reinterpret_cast<const sVector4*>(getBody()->mTransform[2]);
    return atan2(forward.x, forward.z);
}

f32 cCharacter::getCollisionSphereOffsetY() {
    return 0.0f;
}

// the model's radius
f32 cCharacter::getCollisionSphereRadius() {
    return mpModel->mBoundingRadius;
}

u32 cCharacter::getTouchShapeMask() {
    return typeData(this)->mTouchShapeMask;
}

int cCharacter::getHelmetModel() {
    return reinterpret_cast<int>(typeData(this)->mHelmetModel);
}

cNodeHierarchy* cCharacter::getModelResource() {
    return typeData(this)->mBAN_Model;
}

int cCharacter::getUnitSortKey() {
    return 0x20000000;
}

cMassInterface* cCharacter::getMassInterface() {
    return this;
}

cUnitPartB4* cCharacter::getCameraData() {
    return this;
}

// ---- static initialiser: the avoid flags type, then each class's name, descriptor, groups and properties ----

// The resource members' definitions.
inline cNodeHierarchyResource::cNodeHierarchyResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

inline cTequilaEffectResource::cTequilaEffectResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

// A group's description is a string buffer where a cFxString is expected (same layout)
#define DESCRIPTION(text) cFxStringBuf(text)

// The bits of the flags type "sTroopAvoidFlags"
enum {
    AIV_AVOID_CHECK_OBJECTS = 0x1,
    AIV_AVOID_CHECK_WATER = 0x2,
    AIV_AVOID_CHECK_FIRE = 0x4
};

#define AVOID_FLAG(name, value) cFlagValue(name, value)

static cFlagsDescriptor sTroopAvoidFlags("sTroopAvoidFlags",
    AVOID_FLAG("AIV_AVOID_CHECK_OBJECTS", AIV_AVOID_CHECK_OBJECTS) | AVOID_FLAG("AIV_AVOID_CHECK_WATER", AIV_AVOID_CHECK_WATER)
    | AVOID_FLAG("AIV_AVOID_CHECK_FIRE", AIV_AVOID_CHECK_FIRE));

REFLECT_STATICS(cMeleeHitReactionData, cEntity, cMeleeHitReactionData::create, cTypeLink(0))

#define MELEE_PROPERTY(DefClass, TypeName, Member) \
    REFLECT_PROPERTY(DefClass, cMeleeHitReactionData, TypeName, Member, 1, 4)

REFLECT_REGISTRAR(cMeleeHitReactionDataRegistrar, sMeleeHitReactionDataRegistrar)

inline cMeleeHitReactionDataRegistrar::cMeleeHitReactionDataRegistrar() {
    static cPropertyGroup sMeleeDamage(cFxString("MeleeDamage"), DESCRIPTION("Melee damage"),
                                       &cMeleeHitReactionData::sClass);
    MELEE_PROPERTY(cSFloatPropertyDef, "sFloat", mMeleeStrikeDamageModifier);
    MELEE_PROPERTY(cSFloatPropertyDef, "sFloat", mMeleeCollisionCapsuleRadius);
    static cPropertyGroupEnd sMeleeDamageEnd;

    static cPropertyGroup sSmallHit(cFxString("MeleeSmallHitParameters"), DESCRIPTION("Small hit parameters"),
                                    &cMeleeHitReactionData::sClass);
    MELEE_PROPERTY(cSFloatPropertyDef, "sFloat", mSmallHitFwdSpeed);
    MELEE_PROPERTY(cSFloatPropertyDef, "sFloat", mSmallHitBckSpeed);
    MELEE_PROPERTY(cSFloatPropertyDef, "sFloat", mSmallHitMinTimeS);
    MELEE_PROPERTY(cSFloatPropertyDef, "sFloat", mSmallHitImpulseScale);
    MELEE_PROPERTY(cSFloatPropertyDef, "sFloat", mSmallHitBlockedImpulseScale);
    static cPropertyGroupEnd sSmallHitEnd;

    static cPropertyGroup sMediumHit(cFxString("MeleeMediumHitParameters"), DESCRIPTION("Medium hit parameters"),
                                     &cMeleeHitReactionData::sClass);
    MELEE_PROPERTY(cSFloatPropertyDef, "sFloat", mMediumHitFwdSpeed);
    MELEE_PROPERTY(cSFloatPropertyDef, "sFloat", mMediumHitBckSpeed);
    MELEE_PROPERTY(cSFloatPropertyDef, "sFloat", mMediumHitMinTimeS);
    MELEE_PROPERTY(cSFloatPropertyDef, "sFloat", mMediumHitImpulseScale);
    MELEE_PROPERTY(cSFloatPropertyDef, "sFloat", mMediumHitBlockedImpulseScale);
    static cPropertyGroupEnd sMediumHitEnd;

    static cPropertyGroup sBigHit(cFxString("MeleeBigHitParameters"), DESCRIPTION("Big hit parameters"),
                                  &cMeleeHitReactionData::sClass);
    MELEE_PROPERTY(cSFloatPropertyDef, "sFloat", mBigHitFwdSpeed);
    MELEE_PROPERTY(cSFloatPropertyDef, "sFloat", mBigHitBckSpeed);
    MELEE_PROPERTY(cSFloatPropertyDef, "sFloat", mBigHitMinTimeS);
    MELEE_PROPERTY(cSFloatPropertyDef, "sFloat", mBigHitImpulseScale);
    MELEE_PROPERTY(cSFloatPropertyDef, "sFloat", mBigHitBlockedImpulseScale);
    static cPropertyGroupEnd sBigHitEnd;

    static cPropertyGroup sKnockdownHit(cFxString("MeleeKnockdownHitParameters"),
                                        DESCRIPTION("Knockdown hit parameters"), &cMeleeHitReactionData::sClass);
    MELEE_PROPERTY(cSFloatPropertyDef, "sFloat", mKnockdownHitFwdSpeed);
    MELEE_PROPERTY(cSFloatPropertyDef, "sFloat", mKnockdownHitBckSpeed);
    MELEE_PROPERTY(cSFloatPropertyDef, "sFloat", mKnockdownHitMinTimeS);
    MELEE_PROPERTY(cSFloatPropertyDef, "sFloat", mKnockdownHitImpulseScale);
    MELEE_PROPERTY(cSFloatPropertyDef, "sFloat", mKnockdownHitBlockedImpulseScale);
    static cPropertyGroupEnd sKnockdownHitEnd;
}

REFLECT_STATICS(cCharacterBase, cUnitBase, 0, cTypeLink(0))

#define CHARACTER_PROPERTY(DefClass, TypeName, Member) \
    REFLECT_PROPERTY(DefClass, cCharacterBase, TypeName, Member, 1, 4)
#define CHARACTER_VECTOR(Member) REFLECT_PROPERTY(cSVector4PropertyDef, cCharacterBase, "sVector4", Member, 1, 16)

REFLECT_REGISTRAR(cCharacterBaseRegistrar, sCharacterBaseRegistrar)

inline cCharacterBaseRegistrar::cCharacterBaseRegistrar() {
    static cPropertyGroup sModels(cFxString("Models"), DESCRIPTION("Model Data"), &cCharacterBase::sClass);
    CHARACTER_PROPERTY(cNodeHierarchyResource, "cNodeHierarchy", mBAN_Model);
    CHARACTER_PROPERTY(cObjectPropertyDef, "cTroopAnimationSet", mAnimationSet);
    CHARACTER_PROPERTY(cNodeHierarchyResource, "cNodeHierarchy", mDistantLowResModel);
    CHARACTER_PROPERTY(cNodeHierarchyResource, "cNodeHierarchy", mModel);
    CHARACTER_PROPERTY(cNodeHierarchyResource, "cNodeHierarchy", mWeaponModel);
    CHARACTER_PROPERTY(cEnumPropertyDef, "eBoolean", meHoldWeaponInLeftHand);
    CHARACTER_PROPERTY(cNodeHierarchyResource, "cNodeHierarchy", mHelmetModel);
    CHARACTER_PROPERTY(cNodeHierarchyResource, "cNodeHierarchy", mBkPackModel);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", mfDrawDistLowestLODModel);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", mfDrawDistExtraModels);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", mfDrawDistPassenger);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", mYOffset);
    CHARACTER_PROPERTY(cObjectPropertyDef, "cAnimationTriggeredEffectManager", mAnimationTriggeredEffectManager);
    static cPropertyGroupEnd sModelsEnd;

    static cPropertyGroup sSpeeds(cFxString("Speeds"), DESCRIPTION("Speeds of travel, and animations play"),
                                  &cCharacterBase::sClass);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", ForwardSpeed);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", BackwardSpeed);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", StrafeSpeed);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", RollSpeed);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", swimSpeed);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", walkAnimSpeed);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", runAnimSpeed);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", BackwardsAnimSpeed);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", walkRunTransitionSpeed);
    static cPropertyGroupEnd sSpeedsEnd;

    static cPropertyGroup sPathfinding(cFxString("PATHFINDING"), DESCRIPTION("Pathfinding parameters"),
                                       &cCharacterBase::sClass);
    CHARACTER_PROPERTY(cEnumPropertyDef, "ePathingGradient", mPathFindingMaxGradient);
    CHARACTER_PROPERTY(cEnumPropertyDef, "ePathingWaterDepth", mPathFindingMinWaterDepth);
    CHARACTER_PROPERTY(cEnumPropertyDef, "ePathingWaterDepth", mPathFindingMaxWaterDepth);
    CHARACTER_PROPERTY(cEnumPropertyDef, "eBoolean", mIgnoreNogo);
    static cPropertyGroupEnd sPathfindingEnd;

    static cPropertyGroup sMeleeHitReactions(cFxString("MeleeDamageAndHitReactions"),
                                             DESCRIPTION("Melee Damage and Hit Reactions"), &cCharacterBase::sClass);
    CHARACTER_PROPERTY(cObjectPropertyDef, "cMeleeHitReactionData", mpAIHitReactionData);
    CHARACTER_PROPERTY(cObjectPropertyDef, "cMeleeHitReactionData", mpPlayerHitReactionData);
    static cPropertyGroupEnd sMeleeHitReactionsEnd;

    static cPropertyGroup sPhysics(cFxString("Physics"), DESCRIPTION("Physics"), &cCharacterBase::sClass);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", mass);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", buoyancy);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", driveAccln);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", brakingAccln);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", maxSlope);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", velDamping);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", maxTurnRate);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", turnAccln);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", turnDamping);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", mJumpHeight);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", mPlummetTime);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", mCollisionUpkickScale);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", mEvasiveCircleStrafeSpiralFactor);
    static cPropertyGroupEnd sPhysicsEnd;

    CHARACTER_PROPERTY(cSUInt32PropertyDef, "sUInt32", mUnitFlags);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", mWpEffectiveRange);
    CHARACTER_PROPERTY(cObjectPropertyDef, "sWeaponBase", mWeaponLoads);
    CHARACTER_PROPERTY(cObjectPropertyDef, "sWeaponBase", mPlayerWeaponLoads);
    CHARACTER_PROPERTY(cObjectPropertyDef, "cMeleeWeaponBase", mMeleeWeapon);
    CHARACTER_PROPERTY(cObjectPropertyDef, "cMeleeWeaponBase", mPlayerMeleeWeapon);
    CHARACTER_PROPERTY(cObjectPropertyDef, "cMeleeCombatBase", mMeleeCombat);

    static cPropertyGroup sAi(cFxString("AI"), DESCRIPTION("Ai related states and timers"), &cCharacterBase::sClass);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", mDelayBetweenCombatMoves);
    CHARACTER_PROPERTY(cEnumPropertyDef, "eBoolean", meCanDoEvasiveJump);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", mStunTime);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", mDodgeConfusionTime);
    static cPropertyGroupEnd sAiEnd;

    static cPropertyGroup sEffects(cFxString("SpecialEffects"), DESCRIPTION("Special Effects"),
                                   &cCharacterBase::sClass);
    CHARACTER_PROPERTY(cObjectPropertyDef, "sExplodeBase", mExplodeType);
    CHARACTER_PROPERTY(cObjectPropertyDef, "cImpactTableBase", mFootPrints);
    CHARACTER_PROPERTY(cObjectPropertyDef, "cImpactTableBase", mJumpPrints);
    CHARACTER_PROPERTY(cObjectPropertyDef, "cImpactTableBase", mMeleeBlockDuskKickup);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", mfGroundLightFactor);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", mfGroundLightColourSaturation);
    CHARACTER_PROPERTY(cEnumPropertyDef, "eSurfaceType", mBlockedImpactSurfaceType);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", mMeleeBlockEffectRampUpTime);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", mMeleeBlockEffectRampDownTime);
    CHARACTER_PROPERTY(cTequilaEffectResource, "cTequilaEffect", mStunnedEffect);
    CHARACTER_PROPERTY(cTequilaEffectResource, "cTequilaEffect", mTakingDamageInCoverEffect);
    static cPropertyGroupEnd sEffectsEnd;

    static cPropertyGroup sCamera(cFxString("Camera"), DESCRIPTION("Camera"), &cCharacterBase::sClass);
    CHARACTER_VECTOR(mCamPos);
    CHARACTER_VECTOR(mCamPos2);
    CHARACTER_VECTOR(mCamLookPos);
    CHARACTER_VECTOR(mCamLookPos2);
    CHARACTER_VECTOR(mCamCloseUpPos);
    CHARACTER_VECTOR(mMultiplayerCamPos);
    CHARACTER_VECTOR(mMultiplayerCamLookPos);
    CHARACTER_VECTOR(mMeleeCamPos);
    CHARACTER_VECTOR(mMeleeCamLookPos);
    CHARACTER_VECTOR(mMeleeCamCloseUpPos);
    CHARACTER_VECTOR(mPivotOffset);
    CHARACTER_VECTOR(mMeleePivotOffset);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat32", mLagFactor);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat32", mMaximumCameraSpeed);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat32", mMeleeCameraTimeout);
    static cPropertyGroupEnd sCameraEnd;

    static cPropertyGroup sSound(cFxString("Sound"), DESCRIPTION("Sound"), &cCharacterBase::sClass);
    CHARACTER_PROPERTY(cObjectPropertyDef, "cSoundBase", mJumpSoundBase);
    CHARACTER_PROPERTY(cObjectPropertyDef, "cSoundBase", mSlideSoundBase);
    CHARACTER_PROPERTY(cObjectPropertyDef, "cSoundBase", mKilledSoundBase);
    CHARACTER_PROPERTY(cObjectPropertyDef, "cSoundBase", mMeleeBlockSound);
    CHARACTER_PROPERTY(cObjectPropertyDef, "cTroopVoiceManagerBase", mTroopVoiceManagerBase);
    static cPropertyGroupEnd sSoundEnd;

    CHARACTER_PROPERTY(cObjectPropertyDef, "cSprite", mUnitSprite);

    static cPropertyGroup sDrowning(cFxString("Drowning"), DESCRIPTION("Timers for troops drowning in water"),
                                    &cCharacterBase::sClass);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", mMaxTimeInWater);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", mMaxDrownTime);
    static cPropertyGroupEnd sDrowningEnd;

    static cPropertyGroup sHealth(cFxString("Health_And_Damage"), DESCRIPTION("Collision and Health"),
                                  &cCharacterBase::sClass);
    CHARACTER_PROPERTY(cSFloatPropertyDef, "sFloat", mfMeleeProjectileBlockMaxAngle);
    static cPropertyGroupEnd sHealthEnd;
}

REFLECT_STATICS(cCharacter, cUnit, 0, cTypeLink(0))

// no properties: the registrar is an empty object in front of the handler list
REFLECT_REGISTRAR(cCharacterRegistrar, sCharacterRegistrar)

inline cCharacterRegistrar::cCharacterRegistrar() {
}

extern cMsgClassId gUnitMsgClassId;            // cUnit: cUnit's handler list
cMsgClassId gCharacterMsgClassId(&gUnitMsgClassId);    // cCharacter's handler list (getClassId); its parent is cUnit's list
bool gCharacterAnimUpdateLod;               // the character animation update LOD flag (SetCharacterAnimUpdateLOD)

template <class M> s32 msgTypeId();
template <> inline s32 msgTypeId<cAIDodgeMessage>() { return cAIDodgeMessage::typeId(); }

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

static cMsgNode<cCharacter, cAIDodgeMessage> sAIDodgeMessageNode(gCharacterMsgClassId, &cCharacter::onAIDodge);

