// cRemoteCharacterOrder: a cRemoteGroundUnitOrder behaviour with a state machine, and its message handlers.
#include "game/cObject.h"
#include "game/scalar_ops.h"
#include "game/net/cRemoteCharacterOrder.h"
#include "game/net/cDeathOrder.h"
#include "game/net/cPlayerJumpOrder.h"
#include "game/net/cDrowningMessage.h"
#include "game/net/cMissionEndMessage.h"
#include "game/net/cPushMessage.h"
#include "game/net/cNetCharacterStateMessage.h"
#include "game/cDamagedMessage.h"
#include "game/net/sUnitProfile.h"
#include "game/net/cGame.h"
#include "game/cDestroyableMaterial.h"
#include "game/cAnimatedModel.h"
#include "game/cCapturePoint.h"
#include "game/cCapturePointBase.h"
#include "game/cMovingUnit.h"
#include "game/cPhysicsObject.h"                // sMatrix
#include "game/cCharacterMovementController.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/net/settings_calls.h"            // armyIsHostile
#include "game/kuju_ps.h"
#include "game/cGroundProbe.h"
extern "C" void unitSetVelocity(cPhysicsObject* unit, const sVector4* velocity);
#include "game/cWorldObject.h"
#include "game/cMatrix4x4.h"                    // gIdentityMatrix
#include "game/msl_math_calls.h"
#include "game/cWorld.h"                        // gWorld
#include "game/cReflectionManager.h"
#include "game/net/cAttachedWeapon.h"
#include "game/fastSqrt.h"
#include "game/sVector2.h"
#include "game/net/cHealthInterface.h"
#include "game/cCharacter.h"
#include "game/cMovementController.h"
#include "game/net/cRemoteGroundUnitOrder.h"
#include "game/cArmyAllegiance.h"

class cUnit;
class cNetObject;
extern "C" {
int unitCanFireSelectedWeapon(cOrderUnit* unit);
void* unitGetWeapons(cUnit* unit);
void weaponTableAllowAllFiring(void* weapons);                // EnableWeapon(unit, 1)
void weaponTableBlockAllFiring(void* weapons);                // EnableWeapon(unit, other)
}
extern "C" int unitGetPointPosition(cMovingUnit* unit, int index, sVector4* point);
extern "C" {
bool characterPlaySeatAnimation(cOrderUnit* unit, cOrderUnit* vehicle, u8 seat);   // cCharacter
bool weaponTurnTowardObjectId(cAttachedWeapon* weapon, const cObjectId& target);   // (cWeapon)
void* unitGetMovement(cOrderUnit* unit);                     // (the movement command)
void unitStopMovement(void* block, int value);
}
extern u32 kCapturePointRaiseAnimations[8];                             // the animation of each kind of capture point

extern f32 gRemotePushTime;                        // defined below the use
extern f32 gRemotePendingPositionTime;
extern f32 gRemoteLandingDelay;
extern f32 gFrameTime;                        // shared
extern f32 gGameTime;                        // game time (seconds)

// type ids of the messages (the statics live with the senders)
extern s8 gPushMessageTypeIdGuard;
extern s32 gPushMessageTypeId;
extern s8 gSteepSlopeMessageTypeIdGuard;
extern s32 gSteepSlopeMessageTypeId;
extern s8 gDrowningMessageTypeIdGuard;
extern s32 gDrowningMessageTypeId;

template <class M> int msgTypeId();
template <> inline int msgTypeId<cPushMessage>() { return getMsgTypeId(gPushMessageTypeIdGuard, gPushMessageTypeId); }
template <> inline int msgTypeId<cSteepSlopeMessage>() { return getMsgTypeId(gSteepSlopeMessageTypeIdGuard, gSteepSlopeMessageTypeId); }
template <> inline int msgTypeId<cDrowningMessage>() { return getMsgTypeId(gDrowningMessageTypeIdGuard, gDrowningMessageTypeId); }
template <> inline int msgTypeId<cNetCharacterStateMessage>() { return cNetCharacterStateMessage::typeId(); }
template <> inline int msgTypeId<const cNetCharacterStateMessage>() { return cNetCharacterStateMessage::typeId(); }
template <> inline int msgTypeId<cDamagedMessage>() { return cDamagedMessage::typeId(); }
template <> inline int msgTypeId<cMissionEndMessage>() { return cMissionEndMessage::typeId(); }

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

bool cRemoteCharacterOrder::onDrowningMessage(cDrowningMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cRemoteCharacterOrder::onMissionEndMessage(cMissionEndMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

cRemoteCharacterOrder::cRemoteCharacterOrder(cOrderUnit* owner, int kind) : cRemoteGroundUnitOrder(owner, kind) {
    mCharacterMode = 0;
    mRunState = -1;
    mpContainer = 0;
    mGroundHeight = -1.0f;
    mWaterLevel = -1.0f;
    mpSeatJoint = 0;
    mPushTimer = 0.0f;
    mPendingPositionTimer = 0.0f;
    mDelay = 0.0f;
    mbSeatAnimationPlaying = 0;
    mpAttacker = 0;
    mbDeathPending = 0;
}

// v over the root of its squared length: a flat (x, z) vector of unit length, (0, 0) for a tiny one
static inline void scaleToUnit(sVector2* v, f32 lengthSq) {
    f32 length = squareRoot(lengthSq);
    if (length > 0.000001f) {
        f32 inverse = 1.0f / length;
        v->x = v->x * inverse;
        v->y = v->y * inverse;
    } else {
        v->y = 0.0f;
        v->x = 0.0f;
    }
}

static inline void normaliseFlat(sVector2* v) {
    f32 length = squareRoot(v->x * v->x + v->y * v->y);
    if (length > 0.000001f) {
        f32 inverse = 1.0f / length;
        v->x = v->x * inverse;
        v->y = v->y * inverse;
    } else {
        v->y = 0.0f;
        v->x = 0.0f;
    }
}

// the controller's ground probe (the base's members 0x88-0x100)
static inline cGroundProbe* groundProbeOf(cMovementController* controller) {
    return &controller->mProbe;
}

static inline cOrderUnit* asUnit(cObjectHeader* object) {
    return object ? static_cast<cOrderUnit*>(object) : 0;
}

// the order's unit (an inline: the right axis loads mpOwner again after the facing is made flat)
static inline cOrderUnit* orderOwner(const cRemoteCharacterOrder* order) {
    return order->mpOwner;
}

// with no state running, the animation for the mode from the controller's flat velocity along the unit's facing and
// across it (both axes made flat unit vectors); a mode that sets none plays the default (playAnimation)
void cRemoteCharacterOrder::pickMoveAnimation() {
    f32 across;
    if (mRunState == -1) {
        cOrderUnit* owner = mpOwner;
        cTroopAnimationStateMachine* animation = owner->getAnimationStateMachine();
        bool fallBack = true;
        cCharacterMovementController* controller = mpOwner->getMoveController();
        sVector2 velocity(controller->mDesiredVelocity.x, controller->mDesiredVelocity.z);
        sVector2 forward(mpOwner->mForward.x, mpOwner->mForward.z);
        normaliseFlat(&forward);
        f32 along = velocity.x * forward.x + velocity.y * forward.y;
        sVector2 right(orderOwner(this)->mRight.x, orderOwner(this)->mRight.z);
        f32 rightSq = right.x * right.x + right.y * right.y;
        scaleToUnit(&right, rightSq);
        reinterpret_cast<cCharacter*>(owner)->mbShowWeaponModel = 1;
        across = velocity.x * right.x + velocity.y * right.y;
        switch (mCharacterMode) {
        case 0:
            playAnimation();
            fallBack = false;
            break;
        case 1:
            if (velocity.x * velocity.x + velocity.y * velocity.y < 0.25f) {
                animEnterState(animation, 0x1C, 1.0f);
                fallBack = false;
            }
            break;
        case 2:
            beginJump(0, 0);
            fallBack = false;
            break;
        case 12:
            animEnterState(animation, 0x27, 1.0f);
            fallBack = false;
            break;
        case 11:
            reinterpret_cast<cCharacter*>(owner)->mbShowWeaponModel = 0;
            if (animation->mState != 9) {
                animation->mChannel0.clearNext();
                animation->mChannel1.clearNext();
                animation->mChannel2.clearNext();
                animation->mPendingState = 0;
                animEnterState(animation, 9, 1.0f);
                unitStopMovement(unitGetMovement(mpOwner), 0);
                fallBack = false;
            }
            break;
        case 4:
            if (animation->mState == 0x18) {
                animEnterState(animation, 0x19, 1.0f);
            }
            break;
        case 5:
            if (across < -1.0f) {
                animation->mbDiveRight = 0;
                animEnterState(animation, 0x10, 1.0f);
                fallBack = false;
            }
            break;
        case 6:
            if (across > 1.0f) {
                animation->mbDiveRight = 1;
                animEnterState(animation, 0x10, 1.0f);
                fallBack = false;
            }
            break;
        case 7:
            if (along > 1.0f) {
                animEnterState(animation, 0x11, 1.0f);
                fallBack = false;
            }
            break;
        case 8:
            if (along < -1.0f) {
                animEnterState(animation, 0x12, 1.0f);
                fallBack = false;
            }
            break;
        case 9:
            if (along < -0.5f) {
                animEnterState(animation, 0x14, 1.0f);
                fallBack = false;
            }
            break;
        case 10:
            animEnterState(animation, 0x52, 1.0f);
            break;
        case 3:
        case 13:
            break;
        default:
            playAnimation();
            fallBack = false;
            break;
        }
        if (fallBack) {
            playAnimation();
        }
    }
}

// the timers; while the owner is in an object (flag bit 0) it takes the object, places itself at its seat and
// holds it (bit 1: a capture point plays its raise animation); out of it, the ground and water heights, the move animation
// and the state machine, then the weapon's aim and the base update
bool cRemoteCharacterOrder::update(f32 time) {
    cObjectId target;  // the aim's target id
    cOrderUnit* owner = mpOwner;
    cCharacterMovementController* controller = owner->getMoveController();
    cTroopAnimationStateMachine* animation = mpOwner->getAnimationStateMachine();
    if (mCharacterMode == 13) {
        pushDeathOrder();
        return false;
    }
    if (mPushTimer > 0.0f) {
        mPushTimer = mPushTimer - time;
    }
    if (mPendingPositionTimer > 0.0f) {
        mPendingPositionTimer = mPendingPositionTimer - time;
    }
    if (owner->mFlags2E8 & 1) {
        if (!mpContainer) {
            cObjectId id = { owner->mContainerId };
            mpContainer = asUnit(cReflectionManager::get().findObject(id));
            if (!(owner->mFlags2E8 & 2)) {
                placeAtPoint(reinterpret_cast<cMovingUnit*>(mpContainer), (u8)owner->mSeatIndex);
            }
            mpSeatJoint = owner->showSeatJoints(mpContainer);
        }
        if (!mbSeatAnimationPlaying) {
            int seat = mpOwner->mSeatIndex;
            if (!(owner->mFlags2E8 & 2)) {
                mbSeatAnimationPlaying = characterPlaySeatAnimation(owner, mpContainer, (u8)seat);
            }
        }
    } else if (mpContainer) {
        owner->showAllJoints();
        mpSeatJoint = 0;
        reactToObject(mpContainer, (u8)owner->mSeatIndex);
        mpContainer = 0;
    }
    if (mpContainer) {
        if ((owner->mFlags2E8 & 2) && mpContainer->isKindOf(&cCapturePoint::sClass)) {
            cCapturePoint* point = static_cast<cCapturePoint*>(static_cast<cReflect*>(mpContainer));
            animEnterState(animation, kCapturePointRaiseAnimations[point->getCapturePointBase()->mRaiseAnimType], 1.0f);
            reinterpret_cast<cCharacter*>(owner)->mbShowWeaponModel = 0;
        }
    } else {
        cGroundProbe* probe = groundProbeOf(controller);
        psCopyVec4(&probe->mStart, &mpOwner->mPosition);
        mGroundHeight = probe->trace(0);
        mWaterLevel = gWorld->mWaterLevel;
        pickMoveAnimation();
        if (runState() && isDeadOrDying()) {
            mbDeathPending = 0;
            pushDeathOrder();
            return false;
        }
        cAttachedWeapon* weapon = unitSelectWeapon(mpOwner, 1);
        if (mMode == 2) {
            animation->setTwistTarget(mElevation, reinterpret_cast<const sMatrix*>(&weapon->mpNode->mRight));
        } else if (mMode == 1) {
            target.mValue = mTargetId;
            weaponTurnTowardObjectId(weapon, target);
        } else if (mbFiring) {
            animation->setTwistTarget(mElevation, reinterpret_cast<const sMatrix*>(&weapon->mpNode->mRight));
        }
        return cRemoteMovingUnitOrder::update(time);
    }
    return false;
}

// the order's action list (an inline read: loaded ahead of the call)
static inline cActionStack* actionsOf(const cRemoteCharacterOrder* order) { return order->mpActions; }
void cRemoteCharacterOrder::pushDeathOrder() {
    cActionStack* actions = actionsOf(this);
    cDeathOrder* action = new cDeathOrder(mpOwner, mpAttacker, false, 1);
    mpAttacker = 0;
    actionStackPopAll(actions, actions);
    actionStackPushAction(actions, action);
}

// const message: its byte loads before the prologue stores (the const-parameter alias rule)
bool cRemoteCharacterOrder::onNetCharacterStateMessage(const cNetCharacterStateMessage* msg) {
    u8 id = msg->mSequence;
    if (id == mpOwner->mSpawnCounter) {
        applyState(msg);
        setMode(msg->mCharacterMode);
    }
    return true;
}

// the larger / smaller of two
static inline f32 maxSel(f32 a, f32 b) {
    f32 d = a - b;
    return d >= 0.0f ? a : b;
}
static inline f32 minSel(f32 a, f32 b) {
    f32 d = b - a;
    return d >= 0.0f ? a : b;
}

// maxSel with the difference left in the caller's d, and clampInPlaceBySteps with its upper step's difference there
static inline f32 maxSelWithDifference(f32 a, f32 b, f32& d) {
    d = a - b;
    return d >= 0.0f ? a : b;
}
static inline f32 clampByStepsWithDifference(f32 x, f32 lo, f32 hi, f32& d) {
    d = hi - x;
    if (d < 0.0f) {
        x = hi;
    }
    clampMinInPlace(x, lo);
    return x;
}

// places the unit on the curve: the height of the owner while it stands (or is on the ground), else clamped between
// the two heights (+0.5); the heading from the turn range; then the curve's velocity (none when it is tiny)
void cRemoteCharacterOrder::followMotionCurve() {
    f32 heading;
    f32 now = gGameTime;
    sVector4 curvePosition = mCurve.positionAt(now);
    sVector4 velocity = mCurve.velocityAt(now);
    sVector4 position = curvePosition;
    f32 range;
    if (isInJump() || (mRunState == 2 && mpOwner->part88().hasNetworkFlag())) {
        position.y = mpOwner->mPosition.y;
        velocity.y = mpOwner->mRect.y;
        range = 5.0f;
    } else {
        range = 0.5f;
    }
    if (!mpOwner->part88().hasNetworkFlag() && mCharacterMode != 3) {
        f32 d;
        f32 low = maxSelWithDifference(mWaterLevel, mGroundHeight, d);
        position.y = clampByStepsWithDifference(position.y, low, low + range, d);
    }
    sMatrix placement;
    psSetIdentity44OneZero(&placement);
    heading = angleWrapTwoPi(mTurn.angleAt(now));
    f32 cosine = cos(heading);
    f32 sine = sin(heading);
    placement.mRow[0].x = cosine;
    placement.mRow[0].y = 0.0f;
    placement.mRow[0].z = -sine;
    placement.mRow[0].w = 0.0f;
    psCopyVec4HiFirst(&placement.mRow[1], &gIdentityMatrix.m[1]);
    placement.mRow[2].x = sine;
    placement.mRow[2].y = 0.0f;
    placement.mRow[2].z = cosine;
    placement.mRow[2].w = 0.0f;
    psCopyVec4(&placement.mRow[3], &position);
    moveSetPlacement(mpOwner->getMoveController(), &placement);
    sVector4 push;
    if (psLengthSq3(&velocity) < 0.0001f) {
        psCopyVec4(&push, &gOrigin);
    } else {
        psCopyVec4(&push, &velocity);
    }
    characterControllerSetVelocityAndTurn(mpOwner->getMoveController(), &push, 0.0f);
}

void cRemoteCharacterOrder::holdStill() {
    if (!isInJump()) {
        f32 zero = 0.0f;
        sVector4 origin = gOrigin;
        characterControllerSetVelocityAndTurn(mpOwner->getMoveController(), &origin, zero);
    }
}

bool cRemoteCharacterOrder::runsLocalMovement() {
    return true;
}

bool cRemoteCharacterOrder::isInJump() {
    return mRunState == 0 || mRunState == 1;
}

bool cRemoteCharacterOrder::isFalling() {
    return mRunState == 1;
}

// a jump (animation 0x16, mode 3) with the velocity, or a landing (animation 0x13) that keeps the flat velocity and
// pushes up by the profile's height; the controller hears of it and the state machine starts at 0
void cRemoteCharacterOrder::beginJump(int jump, const sVector4* velocity) {
    cTroopAnimationStateMachine* animation = mpOwner->getAnimationStateMachine();
    cCharacterMovementController* controller = mpOwner->getMoveController();
    cOrderUnit* owner = mpOwner;
    if (jump) {
        animEnterState(animation, 0x16, 1.0f);
        setMode(3);
        unitSetVelocity(reinterpret_cast<cPhysicsObject*>(mpOwner), velocity);
        characterControllerSetVelocityAndTurn(controller, velocity, controller->mDesiredTurnRate);
        psCopyVec4(&mpOwner->getAnimationStateMachine()->mRootVelX, velocity);
    } else {
        cGroundProbe probe;
        psCopyVec4Pairs(probe.mStart, &mpOwner->mPosition);
        probe.trace(0);
        animEnterState(animation, 0x13, 1.0f);
        sVector4 flat = mpOwner->mRect;
        flat.y = 0.0f;
        unitSetVelocity(reinterpret_cast<cPhysicsObject*>(mpOwner), &flat);
        sVector4 up;
        up.y = owner->getTypeData()->mJumpHeight;
        up.x = 0.0f;
        up.z = 0.0f;
        up.w = 0.0f;
        characterControllerSetVelocityAndTurn(controller, &up, controller->mDesiredTurnRate);
    }
    controller->startJump(jump, 0);
    mRunState = 0;
}

void cRemoteCharacterOrder::requestJump(const sVector4* position) {
    if (mPushTimer > 0.0f) {
        beginJump(1, position);
        return;
    }
    psCopyVec4(&mPendingPosition, position);
    mPendingPositionTimer = gRemotePendingPositionTime;
}

void cRemoteCharacterOrder::setMode(int mode) {
    if (mode == 0xB && mCharacterMode != 0xB) {
        weaponTableBlockAllFiring(unitGetWeapons(reinterpret_cast<cUnit*>(mpOwner)));
    } else if (mode != 0xB && mCharacterMode == 0xB) {
        weaponTableAllowAllFiring(unitGetWeapons(reinterpret_cast<cUnit*>(mpOwner)));
    }
    mCharacterMode = mode;
}

bool cRemoteCharacterOrder::runState() {
    bool result = false;
    switch (mRunState) {
    case -1:
        break;
    case 0:
        runState0();
        break;
    case 1:
        runState1();
        break;
    case 2:
        result = runState2();
        break;
    }
    return result;
}

// a falling unit (velocity y below 0) more than 1 above the ground or 0.25 under it lands (state 1)
void cRemoteCharacterOrder::runState0() {
    if (mpOwner->mRect.y < 0.0f) {
        cGroundProbe probe;
        cOrderUnit* owner = mpOwner;
        psCopyVec4Pairs(probe.mStart, &owner->mPosition);
        f32 ground = probe.trace(reinterpret_cast<cWorldObject*>(owner));
        if (owner->mPosition.y > 1.0f + ground) {
            mRunState = 1;
        } else if (owner->mPosition.y < ground - 0.25f) {
            mRunState = 1;
        }
    }
}

void cRemoteCharacterOrder::runState1() {
    cCharacterMovementController* controller = mpOwner->getMoveController();
    if (!controller->isJumping() || controller->isSwimming()) {
        cTroopAnimationStateMachine* animation = mpOwner->getAnimationStateMachine();
        if (animation->mState == 0x16) {
            animEnterState(animation, 0x18, 1.0f);
            mRunState = 2;
        } else {
            animEnterState(animation, 0x17, 1.0f);
            mRunState = 2;
        }
        mDelay = gRemoteLandingDelay;
    }
}

bool cRemoteCharacterOrder::runState2() {
    cTroopAnimationStateMachine* animation = mpOwner->getAnimationStateMachine();
    bool done = false;
    if (animation->mState == 0x18) {
        if (mDelay > 0.0f) {
            mDelay -= gFrameTime;
        } else {
            animEnterState(animation, 0x19, 1.0f);
        }
        done = true;
    }
    if (animation->mState != 0x17 && animation->mState != 0x18) {
        mRunState = -1;
        done = true;
    }
    return done;
}

bool cRemoteCharacterOrder::adjustOwnerPlacement(sMatrix* placement) const {
    cModelNode* node = static_cast<cModelNode*>(mpSeatJoint);
    if (node) {
        cModelNode* current = mpOwner->mpModel->mpNode;
        sVector4 delta = psSub3(current->mPosition, node->mPosition);
        psAddVec3To(&placement->mRow[3], &delta);
    }
    moveSetPlacement(mpOwner->getMoveController(), placement);
    return true;
}

bool cRemoteCharacterOrder::onSteepSlopeMessage(cSteepSlopeMessage* msg) {
    return false;
}

bool cRemoteCharacterOrder::onPushMessage(cPushMessage* msg) {
    if (mPendingPositionTimer > 0.0f) {
        beginJump(1, &mPendingPosition);
    } else {
        mPushTimer = gRemotePushTime;
    }
    return true;
}

void cRemoteCharacterOrder::placeAtPoint(cMovingUnit* unit, int index) {
    mRunState = -1;
    setMode(0);
    sVector4 point;
    if (unitGetPointPosition(unit, index, &point)) {
        cOrderUnit* owner = mpOwner;
        sMatrix* placement = reinterpret_cast<sMatrix*>(&owner->mRight);
        psCopyVec4(&placement->mRow[3], &point);
        moveSetPlacement(owner->getMoveController(), placement);
        mpOwner->mFlags14 |= 0x60000;
    }
}

void cRemoteCharacterOrder::reactToObject(cOrderUnit* object, u8) {
    if (object->isKindOf(&cCapturePoint::sClass)) {
        mRunState = -1;
        setMode(0);
    } else if (!objectIsLive(reinterpret_cast<cObject*>(object)) || object->part88().hasNetworkFlag()) {
        mpOwner->mbIgnoredByPlayer = 1;
        beginJump(1, &gOrigin);
    }
}

// a hit (or a deadly one, the health minus the amount at most 0) takes its source as the target once and sets
// mbDeathPending in states 0 and 1; in a network game only the messages with flag 15
bool cRemoteCharacterOrder::onDamagedMessage(cDamagedMessage* msg) {
    if (gGame.mIsNetworkGame && !msg->mFlag15) {
        return false;
    }
    bool had = isDeadOrDying();
    bool hit = msg->mFlag14 || mpOwner->getMaterial()->getHealth() - msg->mAmount <= 0.0f;
    if (hit && !had && msg->mpSource && reinterpret_cast<cReflect*>(msg->mpSource)->isKindOf(&cWorldObject::sClass)) {
        mpAttacker = reinterpret_cast<cReflect*>(msg->mpSource);
    }
    if (hit && isInJump()) {
        mbDeathPending = 1;
        return false;
    }
    return true;
}

// the ground height and the model's span
bool cRemoteCharacterOrder::wantsSwimAnim() {
    sUnitProfile* profile = mpOwner->getTypeData();
    f32 reduction = profile->mBuoyancy;
    cOrderUnit* owner = mpOwner;
    cNodeHierarchy* shape = owner->mpModel->mpResource;
    f32 ground = owner->mPosition.y;
    f32 span = __fabsf(shape->mMax.y - shape->mMin.y);
    f32 height = span * (0.9f - reduction);
    if (0.5f + mWaterLevel > ground) {
        if (mWaterLevel > mGroundHeight + height) {
            return true;
        }
    }
    return false;
}

bool cRemoteCharacterOrder::wantsAnim09() {
    if (!unitCanFireSelectedWeapon(mpOwner)) {
        if (mpOwner->mbPOW) {
            return true;
        }
        if (gGame.mVictoryArmy != -1 && armyIsHostile(gGame.mVictoryArmy, mpOwner->mArmy)) {
            return true;
        }
    }
    return false;
}

void cRemoteCharacterOrder::playAnimation() {
    cOrderUnit* owner = mpOwner;
    cTroopAnimationStateMachine* animation = owner->getAnimationStateMachine();
    if (wantsSwimAnim()) {
        reinterpret_cast<cCharacter*>(owner)->mbShowWeaponModel = 0;
        animEnterState(animation, 0xE, 1.0f);
    } else if (wantsAnim09()) {
        reinterpret_cast<cCharacter*>(owner)->mbShowWeaponModel = 0;
        animEnterState(animation, 9, 1.0f);
    } else {
        reinterpret_cast<cCharacter*>(owner)->mbShowWeaponModel = 1;
        animEnterState(animation, 1, 1.0f);
    }
}

bool cRemoteCharacterOrder::isDeadOrDying() {
    if (mpOwner->part88().hasNetworkFlag()) {
        return true;
    }
    return mbDeathPending;
}

void* cRemoteCharacterOrder::getClassId() {
    return &gRemoteCharacterOrderMsgClassId;
}

int cRemoteCharacterOrder::getOrderType() const {
    return 0x30;
}

cRemoteCharacterOrder::~cRemoteCharacterOrder() {}

// the three floats of this file
f32 gRemotePushTime = 0.2f;
f32 gRemotePendingPositionTime = 1.0f;
f32 gRemoteLandingDelay = 1.0f;

// builds the handler list and the six message nodes
cMsgClassId gRemoteCharacterOrderMsgClassId(&gRemoteGroundUnitOrderMsgClassId);
static cMsgNode<cRemoteCharacterOrder, cPushMessage> sPushMessageNode(gRemoteCharacterOrderMsgClassId, &cRemoteCharacterOrder::onPushMessage);
static cMsgNode<cRemoteCharacterOrder, cSteepSlopeMessage> sSteepSlopeMessageNode(gRemoteCharacterOrderMsgClassId, &cRemoteCharacterOrder::onSteepSlopeMessage);
static cMsgNode<cRemoteCharacterOrder, const cNetCharacterStateMessage> sNetCharacterStateMessageNode(gRemoteCharacterOrderMsgClassId, &cRemoteCharacterOrder::onNetCharacterStateMessage);
static cMsgNode<cRemoteCharacterOrder, cDamagedMessage> sDamagedMessageNode(gRemoteCharacterOrderMsgClassId, &cRemoteCharacterOrder::onDamagedMessage);
static cMsgNode<cRemoteCharacterOrder, cDrowningMessage> sDrowningMessageNode(gRemoteCharacterOrderMsgClassId, &cRemoteCharacterOrder::onDrowningMessage);
static cMsgNode<cRemoteCharacterOrder, cMissionEndMessage> sMissionEndMessageNode(gRemoteCharacterOrderMsgClassId, &cRemoteCharacterOrder::onMissionEndMessage);
