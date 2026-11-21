// cJumpOrder: the jump order (ACTION_STATE_JUMPING; cPlayerJumpOrder derives from it), and its five message handlers.
#include "game/cUnit.h"
#include "game/cFollowLink.h"
#include "game/net/cJumpOrder.h"
#include "game/net/sUnitProfile.h"
#include "game/net/cDeathOrder.h"
#include "game/net/cDrowningMessage.h"
#include "game/net/cPushMessage.h"
#include "game/net/cHealthInterface.h"
#include "game/net/cPlayerController.h"
#include "game/net/cNetObjectTable.h"
#include "game/net/cNetObject.h"
#include "game/net/cGame.h"
#include <stdio.h>
#include "game/net/cPlayerJumpOrder.h"
#include "game/net/cStunnedOrder.h"
#include "game/physics_calls.h"
#include "game/net/sGroundSurface.h"
#include "game/cDamagedMessage.h"
#include "game/cCharacterMovementController.h"
#include "game/cUnitCarrier.h"
#include "game/cWorldObject.h"
#include "game/cWorld.h"
#include "game/kuju_ps.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/net/sTargetRef.h"
#include "MSL/cmath"
#include "game/cCharacter.h"
#include "game/net/cOrder.h"
#include "game/fxMath.h"
#include "game/cImpactTableBase.h"

extern "C" {
void characterPlayJumpSound(cOrderUnit* unit);
const char* unitGetArmyName(cOrderUnit* unit);
}

// type ids of the messages (the statics live with the message senders)
extern s8 gDrowningMessageTypeIdGuard;
extern s32 gDrowningMessageTypeId;
extern s8 gIncomingProjectileMessageTypeIdGuard;
extern s32 gIncomingProjectileMessageTypeId;
extern s8 gPushMessageTypeIdGuard;
extern s32 gPushMessageTypeId;
extern s8 gFallingMessageTypeIdGuard;
extern s32 gFallingMessageTypeId;

// the order ignores these messages
bool cJumpOrder::onMessage(cIncomingProjectileMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cJumpOrder::onMessage(cFallingMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

cJumpOrder::cJumpOrder(cOrderUnit* owner, const f32* direction, bool flagA, cReflect* target, f32 delay, cMovingUnit* other)
    : cOrder(owner, 5, 0) {
    mFlagA = flagA;
    mMoving = 0;
    mDelayEnd = delay;
    mDirection.x = direction[0];
    mDirection.y = direction[1];
    mDirection.z = direction[2];
    mDirection.w = direction[3];
    mpOther = other;
    mpEntered = 0;
    mNotified = 0;
    mMovingTime = 0.0f;
    if (target) {
        targetRefSetObject(&mTarget, target, 0.0f, &gOrigin);
    }
    mStarting = 1;
    if (mDelayEnd) {
        mDelayEnd += gameGetTimeSeconds();
    }
}

// a comparison used as a value
static inline bool isAbove(f32 value, f32 limit) {
    return value > limit;
}

// refused: the unit moves along -mRect
static inline void stepBack(cCharacterMovementController* controller, cOrderUnit* unit) {
    sVector4 away;
    psNeg3(&away, unit->mRect);
    characterControllerSetVelocityAndTurn(controller, &away, 0.0f);
}

// entry refused: step back, forget the carrier, stop
static inline void refuseEntry(cJumpOrder* order, cCharacterMovementController* controller) {
    stepBack(controller, order->mpOwner);
    targetRefClear(&order->mTarget);
    controller->startJump(0, 0);
    order->mMovingTime = 0.0f;
}

bool cJumpOrder::update(f32 dt) {
    u8 ownerNumber;
    u8 targetNumber;
    cPlayerController* pad;
    sProbeHitSurface* ground;
    cActionStack* actions = mpActions;
    if (mDelayEnd) {
        if (gameGetTimeSeconds() > mDelayEnd) {
            mDelayEnd = 0.0f;
        } else {
            return false;
        }
    }
    cOrderUnit* owner = mpOwner;
    cCharacterMovementController* controller = owner->getCharacterMovementController();
    cTroopAnimationStateMachine* animation = owner->getAnimationStateMachine();
    cOrderUnit* target = static_cast<cOrderUnit*>(mTarget.mpObject);
    if (mStarting) {
        if (mFlagA) {
            animEnterState(animation, 0x23, 1.0f);
            mpOwner->getAnimationStateMachine()->addRootVelocityY(mDirection.y);
            mActionMode = 3;
        } else {
            animEnterState(animation, 0x13, 1.0f);
            mActionMode = 2;
        }
        controller->startJump(mFlagA, reinterpret_cast<cMovingUnit*>(target));
        characterPlayJumpSound(owner);
        characterControllerSetVelocityAndTurn(controller, &mDirection, controller->mDesiredTurnRate);
    } else {
        int state = animation->mState;
        if (state != 0x23 && state != 0x13 && state != 0x15 && state != 0x17 && state != 0x18 && state != 0x16) {
            if (mFlagA) {
                if (state != 0x16) {
                    animEnterState(animation, 0x16, 1.0f);
                }
            } else {
                if (state != 0x15) {
                    animEnterState(animation, 0x15, 1.0f);
                }
            }
        }
    }
    mStarting = 0;
    if (mTarget.mpObject && controller->mbLandedOnDock) {
        if (mTarget.mpObject->isKindOf(&cUnitCarrier::sClass)) {
            bool allowed = true;
            if (gGame.mIsNetworkGame) {
                allowed = false;
                if (target) {
                    if (!target->mRemote) {
                        allowed = true;
                    } else if (!mNotified) {
                        mNotified = 1;
                        gGame.mpSession->mpMessages->sendLocalControlRequest(static_cast<cNetObject*>(static_cast<cReflect*>(target)));
                    }
                }
            }
            int entered = 0;
            if (allowed) {
                entered = mpOwner->boardCarrier(target, -1);
            } else {
                ownerNumber = mpOwner->getUnitNumber();
                targetNumber = target->getUnitNumber();
                printf("Unit %d %s %s refused entry to unit %d %s %s", ownerNumber, mpOwner->getGroupTypeName(), unitGetArmyName(mpOwner), targetNumber,
                       target->getGroupTypeName(), unitGetArmyName(target));
            }
            if (entered) {
                controller->endJump(0);
            } else {
                refuseEntry(this, controller);
            }
        }
        return false;
    }
    if (!controller->isJumping() || (controller->isSwimming() && mMoving)) {
        int wasMoving = controller->getJumpKind();
        controller->endJump(1);
        owner->mpExitedCarrier = 0;
        int done;
        if (owner->part88().getHealth() > 0.0f) {
            if (controller->isSwimming()) {
                animEnterState(mpOwner->getAnimationStateMachine(), 0xF, 1.0f);
                done = 1;
            } else if (wasMoving && mpOwner->getAnimationStateMachine()->mRootMoveY < -0.25f) {
                done = animEnterState(mpOwner->getAnimationStateMachine(), 0x18, 1.0f);
                if (done) {
                    actionStackStopCurrentOfKind5(actions);
                    f32 height = owner->getTypeData()->mStunTime;
                    sAnimClip* extra = mpOwner->getAnimationStateMachine()->mpAnimSet->mpSlots[43].mpClip;
                    if (extra) {
                        f32 offset;
                        if (extra->mHasLength == 0) {
                            offset = 0.0f;
                        } else {
                            offset = extra->mLength;
                        }
                        height += offset;
                    }
                    cOrder* order = new cStunnedOrder(mpOwner, height);
                    actionStackPushAction(actions, order);
                    return false;
                }
            } else {
                pad = mpOwner->mpController;
                if (pad) {
                    f32 up = pad->mbUpDisabled ? 0.0f : pad->mInputUp;
                    f32 down = pad->mbDownDisabled ? 0.0f : pad->mInputDown;
                    f32 forward = up - down;
                    f32 left = pad->mbLeftDisabled ? 0.0f : pad->mInputLeft;
                    f32 right = pad->mbRightDisabled ? 0.0f : pad->mInputRight;
                    f32 sideways = right - left;
                    forward *= mpOwner->getForwardSpeed();
                    sVector4 input(sideways * mpOwner->getStrafeSpeed(), 0.0f, forward, 0.0f);
                    sVector4 world;
                    psXformDir3(&world, &input, &mpOwner->mRight);
                    world.w = input.w;
                    characterControllerSetVelocityAndTurn(controller, &world, 0.0f);
                    animSetMoveSpeed(mpOwner->getAnimationStateMachine(), 1, input.z, 0.0f);
                    playerStartRumble(reinterpret_cast<sDriver*>(pad), 100, 100, 0.1f);  // sDriver is the controller
                }
                done = animEnterState(mpOwner->getAnimationStateMachine(), 0x17, 1.0f);
            }
        } else {
            if (controller->isSwimming()) {
                animEnterState(mpOwner->getAnimationStateMachine(), 0xF, 1.0f);
                done = 1;
            } else {
                done = animEnterState(mpOwner->getAnimationStateMachine(), 0x18, 1.0f);
            }
            if (done) {
                mpOwner->mOrderLink.leave();
                cDeathOrder* kill = new cDeathOrder(mpOwner, mpEntered, false, 1);
                actionStackPopAll(actions, actions);
                actionStackPushAction(actions, kill);
                return false;
            }
        }
        if (done) {
            if (owner->mUpdateLod < 2 && owner->getTypeData()->mpJumpPrints && isAbove(controller->mProbe.mHit.mPosition.y, -1.0f) && !(controller->mProbe.mHit.mFlags & 0x10)) {
                sGroundSurface* surface = static_cast<sGroundSurface*>(controller->mProbe.mHit.mpObject);
                if (surface) {
                    ground = surface->mpSurface;
                } else {
                    ground = 0;
                }
                if (owner->getTypeData()->mpJumpPrints && ground) {
                    sMatrix matrix;
                    matrixBuildUpForwardRight(&matrix, &controller->mProbe.mAim);
                    psCopyVec4(&matrix.mRow[3], &controller->mProbe.mStart);
                    int kind;
                    f32 waterLevel = gWorld->mWaterLevel;
                    if (matrix.mRow[3].y < waterLevel) {
                        matrix.mRow[3].y = gWorld->mWaterLevel;
                        kind = 4;
                    } else {
                        kind = (s8)ground->mSurfaceKind;
                    }
                    cObjectId id;
                    id.mValue = owner->mId;
                    impactPlayAtMatrix(owner->getTypeData()->mpJumpPrints, kind, &matrix, owner, id, 0, 1.0f);
                }
            }
            reinterpret_cast<cCharacter*>(owner)->mDodgeCooldown = owner->getTypeData()->mDelayBetweenCombatMoves;
            if (mTarget.mpObject && mTarget.mpObject->isKindOf(&cUnitCarrier::sClass)) {
                return true;
            }
            return true;
        }
    } else {
        f32 y = owner->mRect.y;
        if (y < -0.001f || (0.0f == y && std::fabs(mpOwner->getAnimationStateMachine()->mRootVelY) > 0.1f)) {
            mMoving = 1;
            mMovingTime += dt;
            if (mMovingTime >= owner->getTypeData()->mPlummetTime) {
                controller->startJump(1, 0);
                animEnterState(mpOwner->getAnimationStateMachine(), 0x16, 1.0f);
            }
        }
    }
    return false;
}

bool cJumpOrder::onMessage(cDamagedMessage* msg) {
    if (gGame.mIsNetworkGame && !msg->mFlag15) {
        return false;
    }
    if (msg->mFlag14) {
        mpOwner->getMaterial()->setHealthPercent(0);
    }
    if (msg->mFlag14 || mpOwner->getMaterial()->getHealth() <= 0.0f) {
        cCharacterMovementController* controller = mpOwner->getCharacterMovementController();
        if (controller->isJumping()) {
            controller->startJump(1, 0);
            animEnterState(mpOwner->getAnimationStateMachine(), 0x16, 1.0f);
        }
        if (msg->mpSource) {
            if (msg->mpSource->isKindOf(&cWorldObject::sClass)) {
                mpEntered = msg->mpSource;
            }
        }
    }
    return false;
}

bool cJumpOrder::onMessage(cPushMessage* msg) {
    cCharacterMovementController* controller = mpOwner->getCharacterMovementController();
    if (controller->isJumping() && msg->mpUnit != controller->mpDockUnit && msg->mpUnit != mpOther) {
        controller->startJump(1, 0);
        animEnterState(mpOwner->getAnimationStateMachine(), 0x16, 1.0f);
    }
    return false;
}

bool cJumpOrder::onMessage(cDrowningMessage* msg) {
    return false;
}

void* cJumpOrder::getClassId() {
    return &gJumpOrderMsgClassId;
}

bool cJumpOrder::mayRecordPosition() {
    return false;
}

bool cJumpOrder::runsLocalMovement() {
    return true;
}

bool cJumpOrder::isFalling() {
    return mMoving;
}

bool cJumpOrder::isInJump() {
    return true;
}

int cJumpOrder::getOrderType() const {
    return 0x13;
}

cJumpOrder::~cJumpOrder() {}

// The type id of message class M (a specialisation per class, below).
template <class M>
s32 msgTypeId();

// The node form that takes its type id from M itself (as cDefeatLamentOrder's nodes).
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

template <> inline s32 msgTypeId<cDamagedMessage>() { return cDamagedMessage::typeId(); }
template <> inline s32 msgTypeId<cPushMessage>() { return getMsgTypeId(gPushMessageTypeIdGuard, gPushMessageTypeId); }
template <> inline s32 msgTypeId<cDrowningMessage>() { return getMsgTypeId(gDrowningMessageTypeIdGuard, gDrowningMessageTypeId); }
template <> inline s32 msgTypeId<cIncomingProjectileMessage>() { return getMsgTypeId(gIncomingProjectileMessageTypeIdGuard, gIncomingProjectileMessageTypeId); }
template <> inline s32 msgTypeId<cFallingMessage>() { return getMsgTypeId(gFallingMessageTypeIdGuard, gFallingMessageTypeId); }

// the handler list and the five message nodes
cMsgClassId gJumpOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cJumpOrder, cDamagedMessage> sDamagedMessageNode(gJumpOrderMsgClassId, &cJumpOrder::onMessage);
static cMsgNode<cJumpOrder, cPushMessage> sPushMessageNode(gJumpOrderMsgClassId, &cJumpOrder::onMessage);
static cMsgNode<cJumpOrder, cDrowningMessage> sDrowningMessageNode(gJumpOrderMsgClassId, &cJumpOrder::onMessage);
static cMsgNode<cJumpOrder, cIncomingProjectileMessage> sIncomingProjectileMessageNode(gJumpOrderMsgClassId, &cJumpOrder::onMessage);
static cMsgNode<cJumpOrder, cFallingMessage> sFallingMessageNode(gJumpOrderMsgClassId, &cJumpOrder::onMessage);
