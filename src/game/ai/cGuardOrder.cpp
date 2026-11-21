// cGuardFollowOrder: a behaviour that follows an object; cGuardOrder: the base of the standing behaviours, a state machine over mFlags
// with the two orders it hands out and its two message handlers (cRunOverWarningMessage and cPlacedOnGroundMessage). cMoveToTargetOrder::onReachedTarget
// is emitted here.
#include "game/cUnitObjectTable.h"
#include "game/cObject.h"
#include "game/net/cGuardOrder.h"
#include "game/net/cGuardFollowOrder.h"
#include "game/cFollowLink.h"
#include "game/net/cGoToAreaOrder.h"
#include "game/net/cReturnToPositionOrder.h"
#include "game/net/cAvoidRunOverOrder.h"
#include "game/net/cPlayerJumpOrder.h"
#include "game/net/cAttachedWeapon.h"
#include "game/net/sUnitProfile.h"
#include "game/net/cMsgNode.h"
#include "game/net/cNetObject.h"
#include "game/net/cGame.h"
#include "game/net/event_calls.h"
#include "game/net/net6_calls.h"
#include "game/cCharacterMovementController.h"
#include "game/cAnimatedModel.h"
#include "game/cLevelSettings.h"
#include "game/cCharacter.h"
#include "game/cUnit.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/cWorldObject.h"
#include "game/fastSqrt.h"
#include "game/kuju_ps.h"
#include "game/msl_math_calls.h"
#include "game/sCollideGroups.h"
#include "game/sPlainVec4.h"
#include "game/net/cActionStack.h"
#include "game/cWeaponTable.h"
#include "game/net/relation_calls.h"
#include "game/vec_ops.h"
#include "game/cUnitAnimationCommand.h"
#include "game/net/cOrder.h"
#include "game/cCubicCurve.h"

extern "C" {
int unitQueueVoiceForThreatKind(cOrderUnit* unit, int value);
int unitCanFireSelectedWeapon(cOrderUnit* unit);                                           // the unit's attached object has its flag clear
int unitIsCharacterWithMeleeWeapon(cOrderUnit* unit);
int unitHasBuildingGroupType(cOrderUnit* unit);                                           // the unit's group type is the building one (0x19)
u8 unitGetIdleTurnProbability(cOrderUnit* unit);
void unitTryBanter(cOrderUnit* unit);
void* unitGetMovement(cOrderUnit* unit);
void* unitGetAnimation(cOrderUnit* unit);
cWeaponTable* unitGetWeapons(cUnit* unit);                                           // the unit's weapons (script_calls.h declares it void*)
int unitGetAnimationState(void* block);
void unitTurnToPosition(void* block, f32 value, const sVector4* position);
void unitStopMovement(void* block, int value);
}

// the unit's action list (net6_calls.h declares unitGetActions with another result type)
static inline cActionStack* actionsOf(cOrderUnit* unit) {
    return reinterpret_cast<cActionStack*>(unitGetActions(static_cast<cNetObject*>(static_cast<cReflect*>(unit))));
}

// the collision types a line of sight is blocked by: e32CollideType's COL_SOLID, COL_BLOCKSPATHFINDING, COL_BACKGROUND, COL_AIRCRAFT and
// COL_VEHICLE (cFixedPoolLists); state 0 passes their union
static const u32 kSightGroups = COL_SOLID | COL_BLOCKSPATHFINDING | COL_BACKGROUND | COL_AIRCRAFT | COL_VEHICLE;

// the unit as the script glue and the net headers declare it
#define SCRIPT_UNIT(unit) static_cast<cUnit*>(static_cast<cReflect*>(unit))
#define NET_OBJECT(unit) static_cast<cNetObject*>(static_cast<cReflect*>(unit))

static inline bool isLive(cNetObject* object) {
    bool live = false;
    if (object) {
        if (objectIsLive(reinterpret_cast<cObject*>(object))) {
            live = true;
        }
    }
    return live;
}

// xyz scaled to length 1
static inline void normalise(sVector4& v) {
    divideByLength(v, vecLength(&v));
}

cGuardFollowOrder::cGuardFollowOrder(cOrderUnit* owner, int kind, cReflect* object, f32 radius) : cMoveToTargetOrder(owner, kind, 0, 0) {
    targetRefSetObject(&mTarget, object, radius, &gOrigin);
}

bool cGuardFollowOrder::update(f32 dt) {
    if (mFlags == 0) {
        mFlags = 1;
    }
    cReflect* object = mTarget.mpObject;
    mpOwner->getMoveController()->mpPassThrough = reinterpret_cast<cMovingUnit*>(object);
    cOrder* current = actionStackFindBottomAction(actionsOf(mpOwner));
    if (!targetRefsAreClose(&mTarget, &current->mTarget)) {
        return true;
    }
    return cMoveToTargetOrder::update(dt);
}

int cGuardFollowOrder::getOrderType() const {
    if (unitIsCommandedByLocalPlayer(gPlayerControllers, mpOwner)) {
        return 10;
    }
    return unitHasBuildingGroupType(mpOwner) ? 0x19 : 9;
}

bool cMoveToTargetOrder::onReachedTarget() {
    return true;
}

// (the base destructors are inline)
cGuardFollowOrder::~cGuardFollowOrder() {}

cGuardOrder::cGuardOrder(cOrderUnit* owner, int kind) : cOrder(owner, kind, 1), mpThreat(0), mpAimTarget(0) {
    f32 lastTime;
    f32 delay = mpOwner->getStaggerDelay();
    lastTime = mpOwner->mLastCombatTime;
    if (orderGetTime(this) - lastTime < 5.0f) {
        delay += 8.0f;
    }
    mfPhaseEnd = delay + orderGetTime(this);
}

bool cGuardOrder::update(f32 dt) {
    int attachFree = unitCanFireSelectedWeapon(mpOwner);
    int armed = unitIsCharacterWithMeleeWeapon(mpOwner);
    int special = mpOwner->getAlertState();
    preUpdate(dt);
    if (mTarget.mpObject) {
        if (!isLive(static_cast<cNetObject*>(mTarget.mpObject))) {
            dropTarget();
        }
    }
    switch (mFlags) {
    case 0: {
        sVector4 heading(0.0f, 0.0f, 20.0f, 1.0f);
        f32 s;
        f32 angle = randomFloatBelow(3.1415927f) - 1.5707964f;
        int clear = 0;
        if (angle <= -0.34906584f || angle >= 0.34906584f) {
            f32 z;
            f32 x;
            s = (f32)sin(angle);
            f32 c = (f32)cos(angle);
            z = heading.z;
            x = heading.x;
            heading.z = c * z - s * x;
            heading.x = s * z + c * x;
            psXformDirAzPtr(&heading, &heading, &mpOwner->mRight);
            sVector4 offset;
            mpOwner->getModelCentre(&offset);
            psAddVec3AzPtr(&heading, &heading, &offset);
            clear = mpOwner->isLineClearTo(&heading, kSightGroups);
        }
        if (clear) {
            unitTurnToPosition(unitGetMovement(mpOwner), 0.0f, &heading);
        } else {
            unitTurnToPosition(unitGetMovement(mpOwner), 0.0f, &psAdd3(mpOwner->mPosition, psScale4(mpOwner->mForward, 20.0f)));
        }
        mFlags = 1;
        break;
    }
    case 1:
        if (mpOwner->getMoveController()) {
            if (mTarget.mSet) {
                u32 count = 0;
                u32 blocked = 0;
                targetRefCountUnitsWithCloseTarget(&mTarget, mpOwner->getMoveController(), &count, &blocked);
                if (count <= 2) {
                    sVector4 flat = psSub3Pairs(mpOwner->mPosition, *targetRefGetPosition(&mTarget));
                    flat.y = 0.0f;
                    f32 distanceSq = psLengthSq3(&flat);
                    cAnimatedModel* model = mpOwner->getModel();
                    f32 height = mTarget.mReachRadius;
                    cAnimatedModel* modelAgain = mpOwner->getModel();
                    f32 reach = (mTarget.mReachRadius + modelAgain->mBoundingRadius) * (height + model->mBoundingRadius);
                    if (isPlayerCommanded() && mTarget.mpObject) {
                        if (!pathWorldTestTileFlag4(gGame.mpPathWorld, &static_cast<cOrderUnit*>(mTarget.mpObject)->mPosition)) {
                            distanceSq = reach;
                        }
                    }
                    if (distanceSq > reach) {
                        cOrder* order;
                        if (mTarget.mpObject) {
                            order = new cGuardFollowOrder(mpOwner, 0, mTarget.mpObject, mTarget.radius());
                        } else {
                            order = new cGoToAreaOrder(mpOwner, 0, targetRefGetPosition(&mTarget), 0, 0, mTarget.radius(), 0);
                        }
                        actionStackPushAction(mpActions, order);
                        if (!isPlayerCommanded()) {
                            mFlags = 2;
                        }
                        mpOwner->mUnitInstanceFlags &= ~1;
                        return false;
                    }
                }
                unitStopMovement(unitGetMovement(mpOwner), 0);
                cReflect* object = mTarget.mpObject;
                if (object) {
                    unitTurnToPosition(unitGetMovement(mpOwner), 0.0f, &static_cast<cOrderUnit*>(object)->mPosition);
                }
            } else {
                mpOwner->mUnitInstanceFlags &= ~1;
                return true;
            }
        }
        bool expired = mfPhaseEnd <= orderGetTime(this);
        if (expired) {
            mFlags = 2;
        }
        if (mpOwner->getAnimationStateMachine()) {
            if (attachFree || armed) {
                unitGetAnimationState(unitGetAnimation(mpOwner));
                unitPlayAnimation(unitGetAnimation(mpOwner), 10);
            } else {
                unitPlayAnimation(unitGetAnimation(mpOwner), 9);
            }
        }
        if (mpAimTarget) {
            if (mpOwner->isKindOf(&cCharacter::sClass)) {
                if (!characterAimAtUnitInFront(mpOwner, mpAimTarget)) {
                    mpAimTarget = 0;
                }
            }
        }
        break;
    case 2: {
        f32 duration = mpOwner->getRetargetTime();
        mfPhaseEnd = duration + orderGetTime(this);
        isPlayerCommanded();
        cOrderUnit* found = 0;
        unitSelectWeapon(mpOwner, 1);
        if (attachFree) {
            cAttachedWeapon* unused = 0;
            sActionData* data = actionStackGetActionData(mpActions);
            found = weaponTableFindBestTarget(unitGetWeapons(SCRIPT_UNIT(mpOwner)), unitGetObjectTable(mpOwner), data, &unused, &mTarget, 0, 0, reinterpret_cast<const sPlainVec4&>(gOrigin));
        }
        if (!found && special) {
            found = mpOwner->findResponsibleUnit(mTarget.mpObject);
        }
        if (found) {
            if (mpThreat != found) {
                mpThreat = found;
                if (unitOwnersAreHostile(NET_OBJECT(found), NET_OBJECT(mpOwner))) {
                    unitQueueVoiceForThreatKind(mpOwner, found->getGroupType());
                }
            }
            mFlags = 3;
            break;
        }
        if (mpThreat) {
            mFlags = 4;
        } else {
            if (mpOwner->getMoveController() && randomByteBelow(100) < unitGetIdleTurnProbability(mpOwner)) {
                mFlags = 0;
            } else {
                mFlags = 1;
            }
            unitTryBanter(mpOwner);
        }
        mFlags = 1;  // overrides the 4 / 0 above
        break;
    }
    case 3: {
        bool expired = mfPhaseEnd <= orderGetTime(this);
        if (expired) {
            mFlags = 2;
        }
        if (mpThreat) {
            if (mpOwner->isKindOf(&cCharacter::sClass)) {
                if (!characterAimAtUnitInFront(mpOwner, mpThreat) && attachFree) {
                    unitTurnToPosition(unitGetMovement(mpOwner), 0.0f, &mpThreat->mPosition);
                }
            } else {
                unitTurnToPosition(unitGetMovement(mpOwner), 0.0f, &mpThreat->mPosition);
            }
            if (attachFree) {
                sVector4 direction = psSub3Pairs(mpThreat->mPosition, mpOwner->mPosition);
                normalise(direction);
                if (psDot3(&mpOwner->mForward, &direction) < 0.1f) {
                    unitTurnToPosition(unitGetMovement(mpOwner), 0.0f, &mpThreat->mPosition);
                }
            }
            if (attachFree) {
                cAttachedWeapon* attached = unitSelectWeapon(mpOwner, 1);
                if (attached) {
                    sWeaponInfo* info = attached->mpInfo;
                    if (info) {
                        sVector4 toUnit = psSub3(mpOwner->mPosition, mpThreat->mPosition);
                        if (shouldAttackThreat(mpThreat, psLengthSq3(&toUnit) < info->mMaxRange * info->mMaxRange)) {
                            mFlags = 5;
                        }
                    }
                }
            }
            if (armed) {
                sProfileRange* profile = mpOwner->getTypeData()->mpMeleeCombat;
                if (profile) {
                    bool inRange = psLengthSq3(&psSub3Pairs(mpOwner->mPosition, mpThreat->mPosition)) < profile->mReach * profile->mReach;
                    if (shouldAttackThreat(mpThreat, inRange)) {
                        mFlags = 5;
                    } else if (getOrderType() == 9) {
                        mFlags = 1;
                    }
                }
            }
            if (special) {
                if (shouldAttackThreat(mpThreat, true)) {
                    mFlags = 5;
                }
            }
        } else {
            mFlags = 4;
        }
        if (mpOwner->getAnimationStateMachine()) {
            if (attachFree) {
                cTroopAnimationStateMachine* animation = mpOwner->getAnimationStateMachine();
                animation->mIdleAnim = 0xB;
            } else {
                animEnterState(mpOwner->getAnimationStateMachine(), 9, 1.0f);
            }
        }
        break;
    }
    case 4:
        mpThreat = 0;
        mFlags = 1;
        break;
    case 5: {
        bool skip;
        cUnit* unit = 0;
        if (mTarget.mpObject) {
            if (mTarget.mpObject->isKindOf(&cUnit::sClass)) {
                unit = static_cast<cUnit*>(mTarget.mpObject);
            }
        }
        if (mpOwner->mOrderLink.getLinkKind()) {
            mpOwner->mOrderLink.disband();
        }
        skip = false;
        bool isCharacter = mpOwner->isKindOf(&cCharacter::sClass);
        if (isCharacter) {
            if (mpOwner->getTypeData()->mMeleeWeapon) {
                skip = true;
            }
        }
        cOrder* order;  // uninitialised when skip
        if (!skip) {
            cOrderUnit* object = mpThreat;
            order = requestOrder(object, 0, unit, orderSubOrderKind(mKind), 0);
        }
        actionStackPushAction(mpActions, order);
        mpOwner->mUnitInstanceFlags &= ~1;
        mFlags = 2;
        mpOwner->queueVoice(4);
        break;
    }
    }
    return false;
}

int cGuardOrder::getOrderType() const {
    return 0xE;
}

sActionData* cGuardOrder::getActionData() const {
    f32 radius = mpOwner->getModel()->mBoundingRadius;
    f32 reach = radius + mTarget.mReachRadius;
    sVector4 toUnit = psSub3Pairs(mpOwner->mPosition, *targetRefGetPosition(&mTarget));
    if (lengthSqXZ(toUnit) > reach * reach) {
        return gLevelSettings->getActionData(2, 1);
    }
    return gLevelSettings->getActionData(2, 0);
}

void cGuardOrder::dropTarget() {
    targetRefClear(&mTarget);
}

int cGuardOrder::getMarkerState() const {
    return 0;
}

bool cGuardOrder::onPlacedOnGroundMessage(cPlacedOnGroundMessage*) {
    targetRefSetPosition(&mTarget, &mpOwner->mPosition, mTarget.mReachRadius);
    return true;
}

// x held at hi or below by a select on hi - x
static inline f32 minBySelect(f32 x, f32 hi) { f32 d = hi - x; return d >= 0.0f ? x : hi; }
bool cGuardOrder::onRunOverWarningMessage(cRunOverWarningMessage*) {
    if (mKind != 5) {
        f32 value = minBySelect(mTarget.mRadius, 5.0f);
        cOrder* order = new cReturnToPositionOrder(mpOwner, 0, targetRefGetPosition(&mTarget), value);
        actionStackPushAction(mpActions, order);
        order = new cAvoidRunOverOrder(mpOwner);
        actionStackPushAction(mpActions, order);
    }
    return true;
}

void* cGuardOrder::getClassId() {
    return &gGuardOrderMsgClassId;
}

int cGuardOrder::getLinkGroup() {
    return 0;
}

// (the base destructor is inline)
cGuardOrder::~cGuardOrder() {}

// The type id of message class M (a specialisation per class, below).
template <class M>
s32 msgTypeId();

// The node form that takes its type id from M itself (as cMoveToTargetOrder's nodes).
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

extern s8 gPlacedOnGroundMessageTypeIdGuard;                         // guard of the type id of cPlacedOnGroundMessage
extern s32 gPlacedOnGroundMessageTypeId;                        // its id
extern s8 gRunOverWarningMessageTypeIdGuard;                         // guard of the type id of cRunOverWarningMessage
extern s32 gRunOverWarningMessageTypeId;
template <> inline s32 msgTypeId<cPlacedOnGroundMessage>() { return getMsgTypeId(gPlacedOnGroundMessageTypeIdGuard, gPlacedOnGroundMessageTypeId); }
template <> inline s32 msgTypeId<cRunOverWarningMessage>() { return getMsgTypeId(gRunOverWarningMessageTypeIdGuard, gRunOverWarningMessageTypeId); }

// the handler list and the nodes of the two handlers
cMsgClassId gGuardOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cGuardOrder, cPlacedOnGroundMessage> sPlacedOnGroundMessageNode(gGuardOrderMsgClassId, &cGuardOrder::onPlacedOnGroundMessage);
static cMsgNode<cGuardOrder, cRunOverWarningMessage> sRunOverWarningMessageNode(gGuardOrderMsgClassId, &cGuardOrder::onRunOverWarningMessage);
