// cTroopAnimationStateMachine: the soldier animation controller (the old unit's last file, with its static initialiser).
#include "game/sUnitGroup.h"
#include "game/cUnitGroupItem.h"
#include "game/cUnitGroupFilter.h"
#include "game/cUnit.h"
#include "game/cFollowLink.h"
#include "game/cFollowerList.h"
#include "game/cMovementController.h"
#include "game/cOrderPoolLists.h"
#include "game/net/cGame.h"
#include "game/net/cOrderLinkManager.h"
#include "game/net/placement_new.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/cTroopAnimationSet.h"
#include "game/net/cFollowLeaderOrderMessage.h"
#include "game/net/cPlayerJumpOrder.h"
#include "game/net/event_ids.h"
#include "game/net/relation_calls.h"
#include "game/cAnimatedModel.h"
#include "game/sNodeTagQuery.h"
#include "game/cPhysicsObject.h"
#include "game/cLog.h"
#include "game/kuju_ps.h"
#include "game/frame_time.h"
#include "game/cMovingUnit.h"
#include "game/net/cObjectPoolList.h"
#include "game/cCharacter.h"
#include "game/cSurfaceVehicle.h"
#include "game/cWaterVehicle.h"
#include "game/cUnitCarrier.h"
#include "game/cJoint.h"
#include "game/net/cActionStack.h"
#include "game/msl_math_calls.h"
#include "game/cAnimationTriggeredEffectManager.h"
#include "game/net/cOrderUnit.h"
#include "game/cPathWorldQuery.h"
#include "game/cMemTag.h"
#include "game/sHeapArena.h"
#include "game/collision_box_calls.h"
#include "game/vector_matrix_calls.h"
#include "game/turn_rate.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/cBlendNode.h"
#include "game/cCutsceneSkip.h"

struct sIdleContext;

extern "C" {

void* unitGetMovement(cUnit* unit);

void animTurnNodeTowardsPoint(cTroopAnimationStateMachine* animation);
void slotSetBlendTrackMovements(sSlotSet* set, u32 node, u32 count, const u32* ids, const f32* times, const f32* weights, sVector4* out);
sVector4* vectorRotateY(sVector4* v, f32 angle);
sCollisionShape* collisionShapeIdentity(sCollisionShape* shape);        // returns its argument (cCamera)
bool unitIsRemote(cUnit* unit);

// the vector class's out-of-line operators (as physics_calls.h, which this file cannot include: unitGetActions differs)
sVector4 vec3Add(const sVector4& a, const sVector4& b);
sVector4 vec4ScaleInto(const sVector4& v, f32 s);
void vec4ScaleInPlace(sVector4* v, f32 s);
sMatrix* objectGetMatrix(void* object);
f32 physicsGetGravityStep();
f32 mathFastSqrt(f32 x);

void* unitGetActions(cUnit* unit);                              // the unit's actions (script_calls.h)

int animJointPoseFromClip(sAnimPose* pose, u32 node, int id, f32 time, u32 first, u8* blockA, u8* blockB);   // (cAnimatedModel)
// the key times of a clip
void keyTimesFindFirstAfter(sKeyTimes* keys, u32* index, f32 time);
void keyTimesAdvanceTime(sKeyTimes* keys, int loop, u8* pending, u32* index, f32* time, void (*callback)(void*, void*, u32), void* data,
                         void* owner, f32 delta);
// the animation library
f32 mathAsinClamped(f32 value);
f32 mathAcosClamped(f32 cosine);
void matrixLayOnSurface(sVector4* matrix, const sVector4* normal);
void animEnterWalk(cTroopAnimationStateMachine* controller);
void animEnterStandingClip(cTroopAnimationStateMachine* controller);
void animEnterTurnOnSpot(cTroopAnimationStateMachine* controller);
void animEnterCharge(cTroopAnimationStateMachine* controller);
void animEnterIdle(cTroopAnimationStateMachine* controller);
void animEnterIdleB(cTroopAnimationStateMachine* controller);
void animEnterCombatDive(cTroopAnimationStateMachine* controller);
void animEnterStop(cTroopAnimationStateMachine* controller);
void animEnterVictory(cTroopAnimationStateMachine* controller);
}
extern struct cTileGrid* gTileGrid;                  // the tile grid (pathTileGrid)
extern cLog* gActiveLog;
// the animation tuning values
f32 kLeanTurnRate = 12.0f;
f32 kTurnSpinRateOnSpot = 2.0f;
f32 kTurnSpinRateQueued = 1.5f;
f32 kTurnSpinRateMoving = 2.0f;
f32 kLookTurnMaxRate = 3.0f;
f32 kLookTurnAccel = 0.1f;
f32 gTroopMoveAnimMinSpeed = 0.9f;
u32 gMoveSpeedMaxHalvings;                                            // how often a stopped speed halves (animSetMoveSpeed)

// the variant of each of the 25 animations cLevelLoader loads
struct sAnimVariant {
    int mAnim;
    int mVariant;
};

sAnimVariant sAnimVariantTable[25] = {
    {0, 0x7E}, {1, 0x7F}, {2, 0x80}, {3, 0x7F}, {4, 0x81}, {5, 0x82}, {6, 0x83}, {7, 0x84}, {8, 0x85}, {9, 0x86},
    {10, 0x87}, {11, 0x88}, {12, 0x8B}, {13, 0x8C}, {14, 0x89}, {15, 0x8A}, {16, 0x8B}, {17, 0x8C}, {18, 0x8D}, {19, 0x8D},
    {20, 0x8D}, {21, 0x8D}, {22, 0x8D}, {23, 0x8D}, {24, 0x8D},
};

// the list and vector inlines of cFollowLink.cpp
// list A ends at the list object itself: a node whose links are mListA's is the end
inline sTargetNode* cFollowerList::getFirstA() {
    sTargetNode* node = mListA.mpNext;
    return &node->mpNext == &mListA.mpNext ? 0 : node;
}

inline sTargetNode* cFollowerList::getNextA(sTargetNode* node) {
    sTargetNode* next = node->mpNext;
    return &next->mpNext == &mListA.mpNext ? 0 : next;
}

inline sTargetNode* cFollowerList::getPrevA(sTargetNode* node) {
    sTargetNode* prev = node->mpPrev;
    return &prev->mpNext == &mListA.mpNext ? 0 : prev;
}

inline sTargetNode* cFollowerList::getLastA() {
    sTargetNode* last = mListA.mpPrev;
    return &last->mpNext == &mListA.mpNext ? 0 : last;
}

// the order after node in a ring of orders, 0 at the ring's end
static inline cFollowLink* nextOrderIn(sOrderList* ring, cFollowLink* node) {
    cFollowLink* next = node->mLinks.mpNext;
    return &next->mLinks == ring ? 0 : next;
}
inline cFollowLink* cFollowerList::getNextB(cFollowLink* node) {
    return nextOrderIn(&mListB, node);
}

// the vector library's inline max and min
static inline f32 maxf(f32 a, f32 b) {
    f32 d = a - b;
    return (d >= 0.0f) ? a : b;
}

static inline f32 minf(f32 a, f32 b) {
    f32 d = b - a;
    return (d >= 0.0f) ? a : b;
}

// the first order of list B, read through the list's own member
static inline cFollowLink* firstOrderOf(cFollowerList* list) {
    cFollowLink* order = list->mListB.mpNext;
    return &order->mLinks == &list->mListB ? 0 : order;
}

// the xz arithmetic of the vector library, as the order code uses it
static inline sVectorXZ operator-(const sVectorXZ& a, const sVectorXZ& b) {
    sVectorXZ r;
    r.x = a.x - b.x;
    r.z = a.z - b.z;
    return r;
}

// a ground point built from two floats
struct sFlatPoint : public sVectorXZ {
    sFlatPoint(f32 px, f32 pz) {
        x = px;
        z = pz;
    }
};

static inline sVectorXZ operator+(const sVectorXZ& a, const sVectorXZ& b) {
    sVectorXZ r;
    r.x = a.x + b.x;
    r.z = a.z + b.z;
    return r;
}

// ---- cTroopAnimationStateMachine: the soldier animation controller ----

// the speed classes that walk sideways
static inline bool isSidewaysDirection(u32 direction) {
    bool result = true;
    if (direction != 1 && direction != 3) {
        result = false;
    }
    return result;
}

// the two turn states
static inline bool isTurnState(int state) {
    bool result = true;
    if (state != 0x1C && state != 0x1D) {
        result = false;
    }
    return result;
}

// the parameters are the troop's cTroopAnimationSet (cCharacterBase::mAnimationSet; sAnimParams is its layout as seen here)
static inline cTroopAnimationSet* animationSetOf(sAnimParams* params) {
    return reinterpret_cast<cTroopAnimationSet*>(params);
}

// the parameter and table reads the state ticks make through inlines
static inline f32 turnLimitOf(const sAnimParams* params) {
    return params->mTurnLimit;
}

static inline f32 turnStartSpeed(const cTroopAnimationStateMachine* animation) {
    return animation->mWalkSpeed[animation->mDirection];
}

static inline f32 walkSpeedOf(const cTroopAnimationStateMachine* animation) {
    return animation->mRunSpeed[animation->mDirection];
}

// m turned about y by angle
static inline void turnAboutY(void* m, f32 angle) {
    psMatrixRotateYRow0First(m, angle);
}

// turns the pose item of a model node about y (the item's matrix rows, then its flag cleared)
static inline void turnPoseItemY(cTroopAnimationStateMachine* controller, u32 node, f32 angle) {
    sAnimPoseItem* item = &controller->mpPoseItems[node];
    turnAboutY(item, angle);
    controller->mpPoseItems[node].mbUnrotated = 0;
}

#pragma sym on
#include "game/cTroopAnimationStateMachineImpl.h"

// expands cAnimChannel() and cBlendSource()
sAnimChannel::sAnimChannel()
    : mpState(0), mAnim(0), mNextAnim(0), mQueuedAnim(0), mNextEntryIndex(0), mQueuedEntryIndex(0), mWeight(0.0f), mAnimTime(0.0f), mAnimLength(0.0f),
      mAnimSpeed(0.0f) {}

void sAnimChannel::init(void* table, void* set, int index, u32* flags) {
    mpState = &mObject.mState;
    animStateInit(&mObject.mState, table, flags, this);
    animChannelSetWeightNow(this, 0.0f);
    animBlendSetChannel(set, index, this);
    mAnim = 0xA2;
    mNextAnim = 0xA2;
    mQueuedAnim = 0xA2;
    mNextEntryIndex = 0;
    mQueuedEntryIndex = 0;
    mWeight = 1.0f;
    mAnimTime = 0.0f;
    mAnimLength = 0.0f;
    mAnimSpeed = 0.0f;
}

void sAnimChannel::clearNext() {
    mNextAnim = 0xA2;
    mQueuedAnim = 0xA2;
}

// everything cleared, the four vectors at gOrigin (the direction mMoveDirX..W then forward: z 1), the node ids -1,
// mTimeScale 1, idle animation 0xA
cTroopAnimationStateMachine::cTroopAnimationStateMachine() : mHandleCount(0), mpHandles(0) {
    mState = 0;
    mPendingState = 0;
    mOverlayKind = 0;
    mIdleAnim = 0;
    mpModel = 0;
    u32* id = mNodeIds;
    *id++ = 0xFFFFFFFF;
    *id++ = 0xFFFFFFFF;
    *id++ = 0xFFFFFFFF;
    *id++ = 0xFFFFFFFF;
    *id++ = 0xFFFFFFFF;
    *id++ = 0xFFFFFFFF;
    *id++ = 0xFFFFFFFF;
    *id++ = 0xFFFFFFFF;
    *id++ = 0xFFFFFFFF;
    *id++ = 0xFFFFFFFF;
    *id++ = 0xFFFFFFFF;
    f32* a = mWalkSpeed;
    f32* b = mRunSpeed;
    f32* c = &mSwimSpeed;
    f32* d = mMeleeBlockWalkSpeed;
    for (int i = 0; i < 4; i++) {
        *a++ = 0.0f;
        *b++ = 0.0f;
        *c++ = 0.0f;
        *d++ = 0.0f;
    }
    mMeleeEvasionLeftSpeed = 0.0f;
    mMeleeEvasionRightSpeed = 0.0f;
    mChargeSpeed = 0.0f;
    mMode = 0;
    mbTwistRequested = 0;
    mOverlayTimeLeft = 0.0f;
    mTorsoTwist = 0.0f;
    mTwistTarget = 0.0f;
    psCopyVec4(&mMoveDirX, &gOrigin);
    mMoveSpeed = 0.0f;
    mSpeedHalvings = 0;
    mSmoothedTwist = 0.0f;
    mDirection = 0;
    mbRootMotion = 0;
    psCopyVec4(&mRootMoveX, &gOrigin);
    psCopyVec4(&mRootVelX, &gOrigin);
    f32* time = &mTurnPerFrame;
    for (int i = 0; i < 7; i++) {
        *time++ = 0.0f;
    }
    mLeanTarget = 0.0f;
    mTimeScale = 1.0f;
    mFrameTime = 0.0f;
    mMoveSign = 0.0f;
    mTurnInput = 0.0f;
    mbDiveRight = 0;
    mbResumeCrouch = 0;
    mDeathClip = 0;
    mTiltPitch = 0.0f;
    mTiltRoll = 0.0f;
    psCopyVec4(&mLookAtPoint, &gOrigin);
    mbLookAtSet = 0;
    mHeadLook[0] = 0.0f;
    mHeadLook[1] = 0.0f;
    mHeadLook[2] = 0.0f;
    mHeadLook[3] = 0.0f;
    mHeadLook[4] = 0.0f;
    mMoveDirZ = 1.0f;
    mIdleAnim = 0xA;
    mbUseAnimVariants = 0;
    mpEffectManager = 0;
    mSkippedPoseFrames = 0;
    mFullPoseTimeLeft = 0.01f;
    mbPoolFull = 0;
    mKeysOther.mId = 0;
    mKeysOther.mPending = 0;
    mKeysOther.mKeyIndex = 0;
    mKeysOther.mClipTime = 0.0f;
    mKeysOther.mKeyTime = 0.0f;
    mKeysSpecial.mId = 0;
    mKeysSpecial.mPending = 0;
    mKeysSpecial.mKeyIndex = 0;
    mKeysSpecial.mClipTime = 0.0f;
    mKeysSpecial.mKeyTime = 0.0f;
}

void cTroopAnimationStateMachine::init() {
    initChannels();
    findNodes();
    initSpeeds();
    mMoveYaw = 0.0f;
    mLeanTarget = 0.0f;
    mLean = 0.0f;
    mMoveSign = 1.0f;
    mState = 0;
    mPendingState = 0;
    mOverlayKind = 0;
    mbTwistRequested = 0;
    setOverlay(1);
    mTorsoTwist = 0.0f;
    mSmoothedTwist = 0.0f;
    mRootVelX = 0.0f;
    mRootVelY = 0.0f;
    mRootVelZ = 0.0f;
    mTiltPitch = 0.0f;
    mTiltRoll = 0.0f;
    psCopyVec4(&mLookAtPoint, &gOrigin);
    mbLookAtSet = 0;
    mHeadLook[0] = 0.0f;
    mHeadLook[1] = 0.0f;
    mHeadLook[2] = 0.0f;
    mHeadLook[3] = 0.0f;
    mHeadLook[4] = 0.0f;
}

void cTroopAnimationStateMachine::initChannels() {
    mChannel0.init(mItemList, &mBlend, 0, &mPose.mFlags);
    mChannel1.init(mItemList, &mBlend, 1, &mPose.mFlags);
    mChannel2.init(mItemList, &mBlend, 2, &mPose.mFlags);
}

int sAnimState::getStatus() {
    return mStatus;
}

int cTroopAnimationStateMachine::getSecondChannelStatus() {
    return mChannel1.mpState->mStatus;
}

extern "C" sVecXZ vectorGetXZ(const sVector4* v) {
    sVecXZ result;
    result.z = v->z;
    result.x = v->x;
    return result;
}

// scales an xz vector to length 1 (0 when it has none)
static inline void normalizeXZ(sVecXZ* v) {
    f32 length = squareRoot(v->x * v->x + v->z * v->z);
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v->x *= scale;
        v->z *= scale;
    } else {
        v->z = 0.0f;
        v->x = 0.0f;
    }
}

// the angle from direction to target (the copies normalised), negative when side points away from direction; the
// three xz vectors are passed by value (pointers to the caller's copies)
extern "C" f32 vectorSignedAngleXZ(sVecXZ direction, sVecXZ target, sVecXZ side) {
    f32 result = 0.0f;
    if (target.x != result || target.z != result) {
        normalizeXZ(&target);
        normalizeXZ(&direction);
        f32 angle = mathAcosClamped(target.x * direction.x + target.z * direction.z);
        result = side.x * direction.x + side.z * direction.z >= 0.0f ? angle : -angle;
    }
    return result;
}

void animTurnTwoNodesY(cTroopAnimationStateMachine* controller, f32 angle) {
    if (controller->mState != 0x1D && controller->mState != 0x1C) {
        turnPoseItemY(controller, controller->mNodeIds[2], 0.5f * angle);
        f32 half = 0.5f * angle;
        turnPoseItemY(controller, controller->mNodeIds[3], half);
    }
}

// the speed of motion; forward picks the direction vector (0, 0, +-1, 1) and its angle (0 / pi); without a speed the
// old one halves gMoveSpeedMaxHalvings times before it stops
extern "C" void animSetMoveSpeed(cTroopAnimationStateMachine* animation, int forward, f32 speed, f32 side) {
    animation->mLeanTarget = 0.0f;
    if (speed > 0.0f) {
        animation->mMoveSpeed = animation->clampMoveSpeed(speed);
        if (forward) {
            animation->mMoveDirX = 0.0f;
            animation->mMoveDirY = 0.0f;
            animation->mMoveDirZ = 1.0f;
            animation->mMoveDirW = 1.0f;
            animation->mMoveAngle = 0.0f;
            animation->mMoveSign = 1.0f;
        } else {
            animation->mMoveDirX = 0.0f;
            animation->mMoveDirY = 0.0f;
            animation->mMoveDirZ = -1.0f;
            animation->mMoveDirW = 1.0f;
            animation->mMoveAngle = 3.1415927f;
            animation->mMoveSign = -1.0f;
        }
        animation->mSpeedHalvings = 0;
        if (animation->mState == 1) {
            animation->mLeanTarget = animation->mMoveSpeed * (animation->mMoveSign * (side * animation->mpParams->mMaxLean))
                / walkSpeedOf(animation);
        }
    } else if (animation->mSpeedHalvings < gMoveSpeedMaxHalvings && animation->mMoveSpeed > 0.0f) {
        animation->mSpeedHalvings++;
        animation->mMoveSpeed *= 0.5f;
    } else {
        animation->mMoveSpeed = 0.0f;
        animation->mMoveSign = 1.0f;
    }
    animation->mTurnInput = side;
}

void cTroopAnimationStateMachine::addRootVelocityY(f32 delta) {
    mRootVelY += delta;
}

void cTroopAnimationStateMachine::updateMoveYaw() {
    f32 target;
    if (mState == 1) {
        switch (mDirection) {
        case 0:
            target = mMoveAngle;
            break;
        case 1:
            target = mMoveAngle - 1.5707964f;
            break;
        case 3:
            target = 1.5707964f + mMoveAngle;
            break;
        case 2:
            if (mMoveAngle > 0.0f) {
                target = mMoveAngle - 3.1415927f;
            } else {
                target = 3.1415927f + mMoveAngle;
            }
            break;
        default:
            target = mMoveAngle;
            break;
        }
    } else {
        target = 0.0f;
    }
    f32 delta = target - mMoveYaw;
    f32 limit = 5.0f * mFrameTime;
    if (delta > limit) {
        delta = limit;
    } else if (delta < -limit) {
        delta = -limit;
    }
    mMoveYaw = mMoveYaw + delta;
}

// The animation states that wait for mTimer to run out share this ending: stand still, or turn when the heading is off.
void cTroopAnimationStateMachine::tick(f32 dt) {
    switch (mState) {
    case 1:
        tickMoving();
        break;
    case 2:
        tickMoveA(dt);
        break;
    case 3:
        tickSpecialIdle();
        break;
    case 9:
        tickMove4A_4B(dt);
        break;
    case 0xA:
        tickState0A(dt);
        break;
    case 0xB:
        tickMove13_16(dt);
        break;
    case 0xC:
        tickQueue0A_0B(dt);
        break;
    case 0xD:
        tickMoveB();
        break;
    case 0xE:
        queueAnim2D2E30();
        break;
    case 0x10:
    case 0x11:
    case 0x12:
        tickIdleTurnAlt(dt);
        break;
    case 0x52:
        tickIdleTurnB(dt);
        break;
    case 0x13:
        tickToAnim15(dt);
        break;
    case 0x14:
        tickIdleTurnC(dt);
        break;
    case 0xF:
        tickToAnimE(dt);
        break;
    case 0x15:
        tickToAnim16(dt);
        break;
    case 0x17:
        tickWalk(dt);
        break;
    case 0x19:
        tickToIdle(dt);
        break;
    case 0x20:
        tickBlend99(dt);
        break;
    case 0x1F:
        tickBlend97(dt);
        break;
    case 0x21:
        tickClip42(dt);
        break;
    case 0x1A:
        tickTurn(dt);
        break;
    case 0x1B:
        tickIdleTurn(dt);
        break;
    case 0x1D:
        tickQueue35_36(dt);
        break;
    case 0x1C:
        tickBlend9B_9C(dt);
        break;
    case 0x27:
        tickMoveC(dt);
        break;
    case 0x28:
        tickEmote();
        break;
    case 0x29:
    case 0x2A:
    case 0x2B:
    case 0x2C:
    case 0x2D:
    case 0x2E:
    case 0x2F:
    case 0x30:
    case 0x31:
    case 0x32:
    case 0x33:
    case 0x34:
    case 0x35:
    case 0x3F:
    case 0x40:
    case 0x41:
    case 0x42:
    case 0x43:
    case 0x48:
    case 0x49:
    case 0x4A:
    case 0x4B:
    case 0x4C:
    case 0x4D:
    case 0x4E:
    case 0x4F:
    case 0x50:
        mTimer -= dt;
        break;
    case 0x44:
    case 0x45:
    case 0x46:
    case 0x47:
        mTimer -= dt;
        break;
    case 0x36:
    case 0x37:
    case 0x38:
    case 0x39:
    case 0x3A:
    case 0x3B:
    case 0x3C:
    case 0x3D:
        mTimer -= dt;
        if (mTimer <= 0.0f) {
            play(0xA, 1.0f);
        }
        break;
    }
    updateOverlayTimer(dt);
}

void cTroopAnimationStateMachine::tickBlend9B_9C(f32 dt) {
    if (mOverlayKind == 1) {
        if (mChannel1.mAnim != 0x37) {
            animEnterClipStateBlended(this, 0x1C, 0x37, 0, 0, 0.05f, 0.3f);
        }
        if (mbTwistRequested) {
            f32 target = mTwistTarget;
            f32 delta = target - mSmoothedTwist;
            f32 rate = 5.0f * dt;
            mSmoothedTwist = mSmoothedTwist + delta * rate;
            if (mChannel2.mNextAnim == 0xA2) {
                mChannel2.mWeight = std::fabs(2.0f * mSmoothedTwist);
                if (mChannel2.mWeight > 1.0f) {
                    mChannel2.mWeight = 1.0f;
                }
                if (mSmoothedTwist < 0.0f) {
                    setNextAnim2(0x9C);
                } else {
                    setNextAnim2(0x9B);
                }
                sAnimHandle* handle = mpHandles[mChannel2.mAnim];
                mChannel2.mNextEntryIndex = 0;
                animClipPlayInit(handle->mpEntries, 0, mChannel2.mNextAnim, 0.05f, 0.0f, 1.0f);
                mPendingState = 0x1C;
            }
        }
    }
    if (mTurnInput <= -turnLimitOf(mpParams) || mTurnInput >= turnLimitOf(mpParams)) {
        play(0x1D, 1.0f);
    }
}

void cTroopAnimationStateMachine::tickQueue35_36(f32) {
    int id = 0xA2;
    if (mMoveSpeed > 0.0f) {
        play(0x1B, 1.0f);
    } else if (mTurnInput <= turnLimitOf(mpParams) && mTurnInput >= -turnLimitOf(mpParams)) {
        play(0x1C, 1.0f);
    } else {
        if (mTurnInput >= turnLimitOf(mpParams) && mChannel1.mAnim != 0x36) {
            id = 0x36;
        } else if (mTurnInput < -turnLimitOf(mpParams) && mChannel1.mAnim != 0x35) {
            id = 0x35;
        }
        if (id != 0xA2) {
            sAnimHandle* handle = mpHandles[mChannel1.mAnim];
            setNextAnim1(id);
            mChannel1.mNextEntryIndex = 0;
            animClipPlayInit(handle->mpEntries, 0x200, mChannel1.mNextAnim, 0.3f, 0.0f, 1.0f);
        }
    }
}

void cTroopAnimationStateMachine::tickIdleTurn(f32 dt) {
    mTimer -= dt;
    if (mTimer < 0.0f) {
        if (mMoveSpeed > 0.0f) {
            play(1, 1.0f);
        } else if (mTurnInput >= -turnLimitOf(mpParams) && mTurnInput <= turnLimitOf(mpParams)) {
            play(mIdleAnim, 1.0f);
            setDirection(0);
        } else {
            play(0xC, 1.0f);
        }
    }
}

void cTroopAnimationStateMachine::tickTurn(f32 dt) {
    mTimer -= dt;
    if (mTimer < 0.0f) {
        if (mTurnInput <= -turnLimitOf(mpParams) || mTurnInput >= turnLimitOf(mpParams)) {
            play(0x1D, 1.0f);
        } else {
            play(0x1C, 1.0f);
        }
    }
}

void cTroopAnimationStateMachine::updateOverlayTimer(f32 dt) {
    if (mOverlayKind != 9 && mOverlayKind != 1 && mOverlayKind != 0xA) {
        mOverlayTimeLeft -= dt;
        if (mOverlayTimeLeft < 0.0f) {
            int state = mState;
            if (isTurnState(state)) {
                setNextAnim2(0x33);
            } else {
                setNextAnim2(0x1A);
            }
            sAnimHandle* handle = mpHandles[mChannel2.mAnim];
            mChannel2.mNextEntryIndex = 0;
            f32 blend = mpParams->mAimBlendInTime;
            animClipPlayInit(handle->mpEntries, 0, mChannel2.mNextAnim, blend, 0.0f, 1.0f);
            mOverlayKind = 1;
            bool walking = false;
            if (mState == 1) {
                int direction = mDirection;
                if (isSidewaysDirection(direction)) {
                    walking = true;
                }
            }
            if (!mbTwistRequested || walking) {
                animChannelRampWeight(&mChannel2, 0.0f, mpParams->mAimBlendOutTime);
            }
        }
    }
}

void cTroopAnimationStateMachine::tickClip42(f32 dt) {
    mTimer -= dt;
    if (mTimer < 0.0f) {
        if (mChannel1.mAnim == 0x42) {
            animEnterClipStateBlended(this, 0x21, 0x40, 0, 0, 0.3f, 0.3f);
            mTimerStart = 0.8f * getAnimLength(0x40);
        } else {
            animEnterClipStateBlended(this, 0x21, 0x42, 0, 0, 0.3f, 0.3f);
            startTimerFromParams();
        }
    }
}

void cTroopAnimationStateMachine::tickBlend99(f32 dt) {
    f32 target = mTwistTarget;
    f32 delta = target - mSmoothedTwist;
    f32 rate = 5.0f * dt;
    mSmoothedTwist = mSmoothedTwist + delta * rate;
    if (mChannel1.mNextAnim == 0xA2) {
        mChannel1.mWeight = std::fabs(1.25f * mSmoothedTwist);
        if (mChannel1.mWeight > 1.0f) {
            mChannel1.mWeight = 1.0f;
        }
        if (mSmoothedTwist < 0.0f) {
            animEnterClipStateBlended(this, 0x20, 0x99, 0, 0, 0.05f, 0.05f);
        } else {
            animEnterClipStateBlended(this, 0x20, 0x9A, 0, 0, 0.05f, 0.05f);
        }
    }
}

void cTroopAnimationStateMachine::tickBlend97(f32 dt) {
    f32 target = mTwistTarget;
    f32 delta = target - mSmoothedTwist;
    f32 rate = 5.0f * dt;
    mSmoothedTwist = mSmoothedTwist + delta * rate;
    if (mChannel1.mNextAnim == 0xA2) {
        mChannel1.mWeight = std::fabs(2.0f * mSmoothedTwist);
        if (mChannel1.mWeight > 1.0f) {
            mChannel1.mWeight = 1.0f;
        }
        if (mSmoothedTwist < 0.0f) {
            animEnterClipStateBlended(this, 0x1F, 0x98, 0, 0, 0.05f, 0.05f);
        } else {
            animEnterClipStateBlended(this, 0x1F, 0x97, 0, 0, 0.05f, 0.05f);
        }
    }
}

void cTroopAnimationStateMachine::tickToIdle(f32 dt) {
    mTimer -= dt;
    if (mTimer < 0.0f) {
        play(mIdleAnim, 1.0f);
    }
}

void cTroopAnimationStateMachine::tickWalk(f32 dt) {
    mTimer -= dt;
    if (mMoveSpeed > 0.0f && mChannel1.mAnim == 0x26) {
        play(1, 1.0f);
    }
    if (mbTwistRequested) {
        play(1, 1.0f);
    }
    if (mTimer < 0.0f) {
        if (mMoveSpeed > 0.0f) {
            play(1, 1.0f);
        } else if (mTurnInput >= -turnLimitOf(mpParams) && mTurnInput <= turnLimitOf(mpParams)) {
            play(mIdleAnim, 1.0f);
        } else {
            play(0xC, 1.0f);
        }
    }
}

void cTroopAnimationStateMachine::tickToAnim16(f32 dt) {
    mTimer -= dt;
    if (mTimer < 0.0f) {
        play(0x16, 1.0f);
    }
}

void cTroopAnimationStateMachine::tickToAnim15(f32 dt) {
    mTimer -= dt;
    if (mTimer < 0.0f) {
        play(0x15, 1.0f);
    }
}

void cTroopAnimationStateMachine::tickToAnimE(f32 dt) {
    mTimer -= dt;
    if (mTimer < 0.0f) {
        play(0xE, 1.0f);
    }
}

void cTroopAnimationStateMachine::tickIdleTurnAlt(f32 dt) {
    mTimer -= dt;
    if (mTimer < 0.0f) {
        if (mbResumeCrouch) {
            play(0x1C, 1.0f);
        } else if (mMoveSpeed > 0.0f) {
            play(1, 1.0f);
        } else if (mTurnInput >= -turnLimitOf(mpParams) && mTurnInput <= turnLimitOf(mpParams)) {
            play(mIdleAnim, 1.0f);
            setDirection(0);
        } else {
            play(0xC, 1.0f);
        }
    }
}

void cTroopAnimationStateMachine::tickIdleTurnB(f32 dt) {
    mTimer -= dt;
    if (mTimer < 0.0f) {
        if (mMoveSpeed > 0.0f) {
            play(1, 1.0f);
        } else if (mTurnInput >= -turnLimitOf(mpParams) && mTurnInput <= turnLimitOf(mpParams)) {
            play(mIdleAnim, 1.0f);
            setDirection(0);
        } else {
            play(0xC, 1.0f);
        }
    }
}

void cTroopAnimationStateMachine::tickIdleTurnC(f32 dt) {
    mTimer -= dt;
    if (mTimer < 0.0f) {
        if (mMoveSpeed > 0.0f) {
            play(1, 1.0f);
        } else if (mTurnInput >= -turnLimitOf(mpParams) && mTurnInput <= turnLimitOf(mpParams)) {
            play(mIdleAnim, 1.0f);
            setDirection(0);
        } else {
            play(0xC, 1.0f);
        }
    }
}

void cTroopAnimationStateMachine::queueAnim2D2E30() {
    int id = 0xA2;
    bool fast = mMoveSpeed > 2.5f;
    if (!fast && mChannel1.mAnim != 0x30) {
        id = 0x30;
    } else if (fast) {
        int want = (mMoveDirZ > 0.0f) ? 0x2D : 0x2E;
        if (mChannel1.mAnim != want) {
            id = want;
        }
    }
    if (id != 0xA2 && mChannel1.mNextAnim == 0xA2) {
        setNextAnim1(id);
        sAnimHandle* handle = mpHandles[mChannel1.mAnim];
        mChannel1.mNextEntryIndex = 0;
        animClipPlayInit(handle->mpEntries, 0x200, mChannel1.mNextAnim, 0.6f, 0.0f, 1.0f);
    }
}

void cTroopAnimationStateMachine::tickQueue0A_0B(f32) {
    int id = 0xA2;
    if (mMoveSpeed >= turnStartSpeed(this)) {
        play(1, 1.0f);
    } else if (mTurnInput >= -turnLimitOf(mpParams) && mTurnInput <= turnLimitOf(mpParams)) {
        play(mIdleAnim, 1.0f);
    } else {
        if (mTurnInput >= turnLimitOf(mpParams) && mChannel1.mAnim != 0xB) {
            id = 0xB;
        } else if (mTurnInput < -turnLimitOf(mpParams) && mChannel1.mAnim != 0xA) {
            id = 0xA;
        }
        if (id != 0xA2) {
            sAnimHandle* handle = mpHandles[mChannel1.mAnim];
            setNextAnim1(id);
            mChannel1.mNextEntryIndex = 0;
            animClipPlayInit(handle->mpEntries, 0x200, mChannel1.mNextAnim, 0.3f, 0.0f, 1.0f);
        }
    }
}

static inline f32 startSpeedOf(const cTroopAnimationStateMachine* animation, int direction) {
    return animation->mWalkSpeed[direction];
}

void cTroopAnimationStateMachine::tickMoving() {
    int direction = mDirection;
    if (mMoveSpeed < startSpeedOf(this, direction)) {
        f32 limit = turnLimitOf(mpParams);
        if (mTurnInput <= -limit || mTurnInput >= limit) {
            play(0xC, 1.0f);
        } else if (mChannel1.mWeight > 0.5f && mpParams->mRunStopAnimation && direction == 0) {
            play(2, 1.0f);
        } else {
            play(mIdleAnim, 1.0f);
        }
        return;
    }
    u32 motion = getDirectionOfMotion();
    u32 opposite = mDirection + 2;
    if (opposite > 3) {
        opposite -= 4;
    }
    if (motion == mDirection) {
        restartBlend();
    } else if (motion == opposite) {
        setDirection(motion);
    } else {
        switch (mDirection) {
        case 0:
            if (mMoveDirZ < 0.4f) {
                setDirection(motion);
            }
            break;
        case 1:
            if (mMoveDirX < 0.4f) {
                setDirection(motion);
            }
            break;
        case 2:
            if (mMoveDirZ > -0.4f) {
                setDirection(motion);
            }
            break;
        case 3:
            if (mMoveDirX > -0.4f) {
                setDirection(motion);
            }
            break;
        }
    }
}

int cTroopAnimationStateMachine::getDirectionOfMotion() {
    if (mMoveDirX >= 0.707f) {
        return 1;
    }
    if (mMoveDirX <= -0.707f) {
        return 3;
    }
    if (mMoveDirZ >= 0.707f) {
        return 0;
    }
    if (mMoveDirZ <= -0.707f) {
        return 2;
    }
    return 0;
}

void cTroopAnimationStateMachine::tickSpecialIdle() {}

// mOverlayKind's values 1 and 0xA
static inline bool isAimOverlay(int value) {
    bool result = true;
    if (value != 1 && value != 0xA) {
        result = false;
    }
    return result;
}

// standing (state 0xA): walk or turn when needed; with mbTwistRequested and mOverlayKind 1 or 0xA hold clip 0x12 (0x1B with
// mpParams->mFullForwardFireAnimation) on the first channel, else count the idle time and, when the timer runs out, queue the
// context-sensitive idle that cTroopAnimationSet::pickIdle picks from the owner's idle context
void cTroopAnimationStateMachine::tickState0A(f32 dt) {
    if (mMoveSpeed >= turnStartSpeed(this)) {
        play(1, 1.0f);
        return;
    }
    if (mTurnInput <= -turnLimitOf(mpParams) || mTurnInput >= turnLimitOf(mpParams)) {
        play(0xC, 1.0f);
        return;
    }
    bool held = false;
    if (mbTwistRequested) {
        int value = mOverlayKind;
        if (isAimOverlay(value)) {
            held = true;
        }
    }
    bool idle = !held;
    if (!idle) {
        mIdleTime = 0.0f;
        int id = 0x12;
        if (mpParams->mFullForwardFireAnimation) {
            id = 0x1B;
        }
        sAnimState* state = mChannel0.mpState;
        if (id != state->mClip) {
            if (state->mClip == 0x12) {
                if (state->mStatus == 3) {
                    startOnChannel(&mChannel0, id, &mChannel0.mWeight, 0.0f);
                } else {
                    setNextAnim0(id);
                    sAnimHandle* handle = mpHandles[mChannel0.mAnim];
                    if (!findEntry(handle, mChannel0.mNextAnim, &mChannel0.mNextEntryIndex)) {
                        mChannel0.mNextEntryIndex = 0;
                        f32 blend = mpParams->mAimBlendInTime;
                        animClipPlayInit(handle->mpEntries, 0, mChannel0.mNextAnim, blend, 0.0f, 1.0f);
                    }
                }
            } else {
                setNextAnim0(id);
                sAnimHandle* handle = mpHandles[mChannel0.mAnim];
                if (!findEntry(handle, mChannel0.mNextAnim, &mChannel0.mNextEntryIndex)) {
                    mChannel0.mNextEntryIndex = 0;
                    f32 blend = mpParams->mAimBlendInTime;
                    animClipPlayInit(handle->mpEntries, 0, mChannel0.mNextAnim, blend, 0.0f, 1.0f);
                }
            }
        } else {
            startOnChannel(&mChannel0, id, &mChannel0.mWeight, 0.0f);
        }
    } else {
        mIdleTime += dt;
        if (mChannel0.mpState->mClip == 0x1B) {
            setNextAnim0(0x12);
            sAnimHandle* handle = mpHandles[mChannel0.mAnim];
            if (!findEntry(handle, mChannel0.mNextAnim, &mChannel0.mNextEntryIndex)) {
                mChannel0.mNextEntryIndex = 0;
                f32 blend = mpParams->mAimBlendOutTime;
                animClipPlayInit(handle->mpEntries, 0, mChannel0.mNextAnim, blend, 0.0f, 1.0f);
            }
        }
    }
    if (idle && mChannel0.mpState->mClip != 0x12 && mChannel0.mObject.mpNode->mPhase > 0.9f) {
        setNextAnim0(0x12);
        sAnimHandle* handle = mpHandles[mChannel0.mAnim];
        if (!findEntry(handle, mChannel0.mNextAnim, &mChannel0.mNextEntryIndex)) {
            mChannel0.mNextEntryIndex = 0;
            f32 blend = mpParams->mAimBlendOutTime;
            animClipPlayInit(handle->mpEntries, 0, mChannel0.mNextAnim, blend, 0.0f, 1.0f);
        }
    }
    mTimer -= dt;
    if (mTimer < 0.0f) {
        if (idle && mChannel0.mpState->mClip == 0x12) {
            // cCharacter's idle context (from mSurfaceType on), which its onUpdate fills each frame
            int id = animationSetOf(mpParams)->pickIdle(reinterpret_cast<const sIdleContext*>(&mpOwner->mSurfaceType), mIdleTime);
            if (id != -1) {
                setNextAnim0(id);
                sAnimHandle* handle = mpHandles[mChannel0.mAnim];
                if (!findEntry(handle, mChannel0.mNextAnim, &mChannel0.mNextEntryIndex)) {
                    mChannel0.mNextEntryIndex = 0;
                    animClipPlayInit(handle->mpEntries, 0, mChannel0.mNextAnim, 0.2f, 0.0f, 1.0f);
                }
            }
        }
        startTimerFromParams();
    }
}

cBlendNode* sAnimChannel::getNode() {
    return mObject.mpNode;
}

void cTroopAnimationStateMachine::tickMove4A_4B(f32 dt) {
    if (mMoveSpeed >= turnStartSpeed(this)) {
        play(1, 1.0f);
        return;
    }
    if (mTurnInput <= -turnLimitOf(mpParams) || mTurnInput >= turnLimitOf(mpParams)) {
        play(0xC, 1.0f);
        return;
    }
    mTimer -= dt;
    if (mTimer < 0.0f) {
        setNextAnim0(0x4B);
        sAnimHandle* handle = mpHandles[mChannel0.mAnim];
        if (!findEntry(handle, mChannel0.mNextAnim, &mChannel0.mNextEntryIndex)) {
            mChannel0.mNextEntryIndex = 0;
            animClipPlayInit(handle->mpEntries, 0, mChannel0.mNextAnim, 0.2f, 0.0f, 1.0f);
        }
        setNextAnim0(0x4A);
        handle = mpHandles[mChannel0.mNextAnim];
        if (!findEntry(handle, 0x4A, &mChannel0.mQueuedEntryIndex)) {
            mChannel0.mQueuedEntryIndex = 0;
            animClipPlayInit(handle->mpEntries, 0x100, 0x4A, 0.3f, 0.9f, 1.0f);
        }
        startTimerFromParams();
    }
}

void cTroopAnimationStateMachine::tickMoveA(f32 dt) {
    mTimer -= dt;
    if (mMoveSpeed >= turnStartSpeed(this)) {
        if (std::fabs(mMoveDirZ) > 0.0f || std::fabs(mMoveDirX) > 0.0f || mTimer < 0.2f) {   // <cmath>'s float fabs
            play(1, 1.0f);
            return;
        }
    }
    if (std::fabs(mTurnInput) >= turnLimitOf(mpParams)) {
        play(0xC, 1.0f);
        return;
    }
    if (mbTwistRequested || mTimer < 0.0f) {
        play(mIdleAnim, 1.0f);
    }
}

void cTroopAnimationStateMachine::tickMove13_16(f32 dt) {
    if (mMoveSpeed >= turnStartSpeed(this)) {
        play(1, 1.0f);
        return;
    }
    if (mTurnInput <= -turnLimitOf(mpParams) || mTurnInput >= turnLimitOf(mpParams)) {
        play(0xC, 1.0f);
        return;
    }
    mTimer -= dt;
    if (mOverlayKind == 0 && mTimer < 0.0f) {
        setNextAnim0(0x16);
        sAnimHandle* handle = mpHandles[mChannel0.mAnim];
        if (!findEntry(handle, 0x16, &mChannel0.mNextEntryIndex)) {
            mChannel0.mNextEntryIndex = 0;
            animClipPlayInit(handle->mpEntries, 0, 0x16, 0.2f, 0.0f, 1.0f);
        }
        mChannel0.mQueuedAnim = 0x13;
        handle = mpHandles[0x16];
        if (!findEntry(handle, 0x13, &mChannel0.mQueuedEntryIndex)) {
            mChannel0.mQueuedEntryIndex = 0;
            animClipPlayInit(handle->mpEntries, 0x100, 0x13, 0.3f, 0.9f, 1.0f);
        }
        startTimerFromParams();
    }
}

void cTroopAnimationStateMachine::tickMoveB() {
    if (mMoveSpeed >= turnStartSpeed(this)) {
        play(1, 1.0f);
        return;
    }
    if (mTurnInput <= -turnLimitOf(mpParams) || mTurnInput >= turnLimitOf(mpParams)) {
        play(0xC, 1.0f);
    }
}

void cTroopAnimationStateMachine::tickMoveC(f32 dt) {
    if (mMoveSpeed >= turnStartSpeed(this)) {
        play(1, 1.0f);
        return;
    }
    if (mTurnInput <= -turnLimitOf(mpParams) || mTurnInput >= turnLimitOf(mpParams)) {
        play(0xC, 1.0f);
        return;
    }
    mTimer -= dt;
    if (mTimer < 0.0f) {
        play(0xA, 1.0f);
    }
}

void cTroopAnimationStateMachine::tickEmote() {}

// enters state id (unless it is the state already or the freelist ran full): the start of each state, or for the
// timed states 0x29 .. 0x50 clip id + 0x2D with mTimer at its length
void animSetState(cTroopAnimationStateMachine* controller, int id, f32 blend) {
    controller->mTimeScale = blend;
    if (id == controller->mState || controller->mbPoolFull) {
        return;
    }
    switch (id) {
    case 1:
        controller->enterWalk();
        break;
    case 0xA:
        controller->enterState0A();
        break;
    case 0xB:
        controller->enterState0B();
        break;
    case 0xC:
        controller->startAnimAB();
        break;
    case 0xD:
        controller->startAnim4C();
        break;
    case 0xE:
        controller->startAnim2D30();
        break;
    case 0x10:
        controller->startAnim10_11();
        break;
    case 0x52:
        controller->startAnim91();
        break;
    case 0x11:
        controller->startAnimE();
        break;
    case 0x13:
        controller->startAnim24();
        break;
    case 0x14:
        controller->startAnim29();
        break;
    case 0xF:
        controller->startAnim2F();
        break;
    case 0x15:
        controller->startAnim25();
        break;
    case 0x16:
        controller->startAnim2A();
        break;
    case 0x17:
        controller->startAnim26();
        f32 length = controller->getAnimLength(0x26);
        f32 scale = controller->mpParams->mLandWalkTime;
        controller->mTimer = length * scale;
        break;
    case 0x18:
        controller->startAnim2B();
        break;
    case 0x19:
        controller->startAnim1D();
        break;
    case 0x23:
        controller->startAnim43();
        break;
    case 0x24:
        controller->startAnim44();
        break;
    case 0x20:
        controller->startAnim3D();
        break;
    case 0x1F:
        controller->startAnim3A();
        break;
    case 0x21:
        controller->startAnim42();
        break;
    case 0x22:
        controller->startAnim41();
        break;
    case 0x1C:
        controller->startAnim37();
        break;
    case 5:
        controller->startClipTimed(0x20, 5, 0.5f, 0.3f);
        break;
    case 7:
        controller->startClipTimed(0x22, 7, 0.5f, 0.3f);
        break;
    case 6:
        controller->startClipTimed(0x21, 6, 0.5f, 0.3f);
        break;
    case 8:
        controller->startClipTimed(0x23, 8, 0.5f, 0.3f);
        break;
    case 0x27:
        controller->startAnim4D();
        break;
    case 0x26:
        controller->startAnim49();
        break;
    case 0x51:
        controller->startAnim90();
        break;
    case 0x28:
        controller->startClipTimed(0x55, 0x28, controller->getAnimLength(0x55), 0.2f);
        break;
    case 0x29:
    case 0x2A:
    case 0x2B:
    case 0x2C:
    case 0x2D:
    case 0x2E:
    case 0x2F:
    case 0x30:
    case 0x31:
    case 0x32:
    case 0x33:
    case 0x34:
    case 0x35:
    case 0x36:
    case 0x37:
    case 0x38:
    case 0x39:
    case 0x3A:
    case 0x3B:
    case 0x3C:
    case 0x3D:
    case 0x3E:
    case 0x3F:
    case 0x40:
    case 0x41:
    case 0x42:
    case 0x43:
    case 0x44:
    case 0x45:
    case 0x46:
    case 0x47:
    case 0x48:
    case 0x49:
    case 0x4A:
    case 0x4B:
    case 0x4C:
    case 0x4D:
    case 0x4E:
    case 0x4F:
    case 0x50:
        if (controller->mOverlayKind == 9) {
            controller->setOverlay(1);
            animChannelSetWeightNow(&controller->mChannel2, 0.0f);
        }
        int anim = id + 0x2D;
        controller->startClipTimed(anim, id, 0.0f, 0.001f);
        controller->mTimer = controller->getAnimLength(anim);
        break;
    }
}

void cTroopAnimationStateMachine::startAnim26() {
    mChannel0.clearNext();
    startOnChannel(&mChannel1, 0x26, &mChannel1.mWeight, 0.0f);
    setNextAnim1(0xA2);
    mChannel1.mAnim = 0x26;
    animChannelSetWeightNow(&mChannel0, 1.0f);
    animChannelRampWeight(&mChannel1, 1.0f, 0.2f);
    f32 length = getAnimLength(mChannel1.mAnim);
    mState = 0x17;
    mTimer = 0.8f * length;
}

void cTroopAnimationStateMachine::startAnim10_11() {
    int id = 0x10;
    if (mbDiveRight) {
        id = 0x11;
    }
    startClipTimed(id, 0x10, 0.7f * getAnimLength(mChannel1.mAnim), 0.3f);
}

void cTroopAnimationStateMachine::startAnim91() {
    startClipTimed(0x91, 0x52, getAnimLength(mChannel1.mAnim), 0.3f);
}

void cTroopAnimationStateMachine::startClip(int id, f32 blend) {
    int anim = resolveAnim(id);
    startOnChannel(&mChannel1, anim, &mChannel1.mWeight, 0.0f);
    setNextAnim1(0xA2);
    mChannel1.mAnim = anim;
    animChannelSetWeightNow(&mChannel0, 1.0f);
    animChannelRampWeight(&mChannel1, 1.0f, blend);
}

void cTroopAnimationStateMachine::startClipState(int id, f32 blend, int state) {
    startClip(id, blend);
    mState = state;
}

void cTroopAnimationStateMachine::startClipReset(int id, f32 blend, int state) {
    mChannel0.clearNext();
    startClipState(id, blend, state);
}

void cTroopAnimationStateMachine::startClipTimed(int id, int state, f32 timer, f32 blend) {
    startClipReset(id, blend, state);
    mTimer = timer;
}

void cTroopAnimationStateMachine::startAnimE() {
    startClipTimed(0xE, 0x11, 0.7f * getAnimLength(mChannel1.mAnim), 0.3f);
}

void cTroopAnimationStateMachine::startAnim29() {
    f32 length = getAnimLength(mChannel1.mAnim);
    f32 factor = mpParams->mWalkHopBackWalkTime;
    startClipTimed(0x29, 0x14, length * factor, 0.3f);
}

void cTroopAnimationStateMachine::startAnim24() {
    f32 length = getAnimLength(0x24);
    f32 factor = mpParams->mJumpFallTime;
    startClipTimed(0x24, 0x13, length * factor, 0.3f);
}

void cTroopAnimationStateMachine::startAnim2F() {
    f32 length = getAnimLength(0x2F);
    f32 factor = mpParams->mJumpFallTime;
    startClipTimed(0x2F, 0xF, length * factor, 0.3f);
}

void cTroopAnimationStateMachine::startAnim25() {
    startClipTimed(0x25, 0x15, 0.5f, 0.3f);
}

void cTroopAnimationStateMachine::startAnim2A() {
    startClipReset(0x2A, 0.3f, 0x16);
}

void cTroopAnimationStateMachine::startAnim2B() {
    startClipReset(0x2B, 0.3f, 0x18);
}

void cTroopAnimationStateMachine::startAnim37() {
    startClipReset(0x37, 0.3f, 0x1C);
}

void cTroopAnimationStateMachine::startAnim1D() {
    startClipReset(0x1D, 0.3f, 0x19);
}

void cTroopAnimationStateMachine::startAnim43() {
    startClipReset(0x43, 0.3f, 0x23);
}

void cTroopAnimationStateMachine::startAnim44() {
    startClipReset(0x44, 0.3f, 0x24);
}

void cTroopAnimationStateMachine::startAnim49() {
    startClipReset(0x49, 0.3f, 0x26);
}

void cTroopAnimationStateMachine::startAnim90() {
    startClipReset(0x90, 0.3f, 0x51);
}

void cTroopAnimationStateMachine::startAnim2D30() {
    int id = (0.0f == mMoveSpeed) ? 0x30 : 0x2D;
    startClipState(id, 0.3f, 0xE);
}

void cTroopAnimationStateMachine::startAnimAB() {
    int id = (mTurnInput >= 0.0f) ? 0xB : 0xA;
    startClip(id, 0.3f);
}

void cTroopAnimationStateMachine::startAnim4C() {
    startClipReset(0x4C, 0.3f, 0xD);
}

void cTroopAnimationStateMachine::startAnim4D() {
    int id = animationSetOf(mpParams)->pickVictoryAnimation() + 0x4D;
    startClipReset(id, 0.3f, 0x27);
}

void cTroopAnimationStateMachine::startAnim3D() {
    mFullPoseTimeLeft = 0.01f;
    startClipReset(0x3D, 0.3f, 0x20);
}

void cTroopAnimationStateMachine::startAnim3A() {
    mFullPoseTimeLeft = 0.01f;
    startClipReset(0x3A, 0.3f, 0x1F);
}

void cTroopAnimationStateMachine::startAnim42() {
    mFullPoseTimeLeft = 0.01f;
    startClipReset(0x42, 0.3f, 0x21);
}

void cTroopAnimationStateMachine::startAnim41() {
    mFullPoseTimeLeft = 0.01f;
    startClipReset(0x41, 0.3f, 0x22);
}

void cTroopAnimationStateMachine::enterWalk() {
    int direction = 0;
    if (0.0f == mMoveSpeed) {
        animSetState(this, mIdleAnim, 1.0f);
    } else {
        animChannelSetWeightNow(&mChannel0, 1.0f);
        animChannelRampWeight(&mChannel1, 1.0f, 0.3f);
        if (mMoveDirX >= 0.5f) {
            direction = 1;
        } else if (mMoveDirX <= -0.5f) {
            direction = 3;
        } else if (mMoveDirZ >= 0.5f) {
            direction = 0;
        } else if (mMoveDirZ <= -0.5f) {
            direction = 2;
        }
        mChannel1.mWeight = 1.0f;
        startMove(direction);
        mState = 1;
    }
}

// A clip number as an enum (the other numbers stay literal).
enum eTroopClip { TROOP_CLIP_NONE = 0xA2 };

void cTroopAnimationStateMachine::enterState0A() {
    if (mMoveSpeed > 0.0f) {
        play(1, 1.0f);
    } else {
        animChannelSetWeightNow(&mChannel0, 1.0f);
        animChannelSetWeightNow(&mChannel1, 0.0f);
        mChannel0.mWeight = 1.0f;
        bool sneak = false;
        if (mbTwistRequested) {
            if (mpParams->mFullForwardFireAnimation) {
                sneak = true;
            }
        }
        int anim = sneak ? 0x1B : 0x12;
        eTroopClip clip = (eTroopClip)anim;
        startOnChannel(&mChannel0, clip, &mChannel0.mWeight, 0.0f);
        setNextAnim0(TROOP_CLIP_NONE);
        mChannel0.mQueuedAnim = TROOP_CLIP_NONE;
        mChannel0.mAnim = anim;
        mState = 0xA;
        startTimerFromParams();
    }
}

void cTroopAnimationStateMachine::enterState0B() {
    if (mMoveSpeed > 0.0f) {
        play(1, 1.0f);
    } else {
        animChannelSetWeightNow(&mChannel0, 1.0f);
        animChannelSetWeightNow(&mChannel1, 0.0f);
        mChannel0.mWeight = 1.0f;
        bool sneak = false;
        if (mbTwistRequested) {
            if (mpParams->mFullForwardFireAnimation) {
                sneak = true;
            }
        }
        int anim = sneak ? 0x1B : 0x13;
        eTroopClip clip = (eTroopClip)anim;
        startOnChannel(&mChannel0, clip, &mChannel0.mWeight, 0.0f);
        setNextAnim0(TROOP_CLIP_NONE);
        mChannel0.mQueuedAnim = TROOP_CLIP_NONE;
        mChannel0.mAnim = anim;
        mState = 0xB;
        startTimerFromParams();
    }
}

void cTroopAnimationStateMachine::startTimerFromParams() {
    mTimer = animationSetOf(mpParams)->randomActiveIdleDelay();
    mTimerStart = mTimer;
}

// a channel's transition to its queued clip; when the library's freelist ran full, says so and stops the controller
static inline void transitionChannel(cTroopAnimationStateMachine* animation, sAnimChannel* channel) {
    animStateStartTransition(channel->mpState, channel->mNextEntryIndex, &channel->mWeight, 1, 0.0f);
    if (channel->mpState->mClip == -1) {
        gActiveLog->print("Animation freelist is full, all items allocated, cannot allocate item");
        animation->mbPoolFull = 1;
    }
}

// the controller's frame: the state tick, the channels' queued clips, the blend, the model's pose and the clip keys
void animUpdate(cTroopAnimationStateMachine* animation, f32 time) {
    if (animation->mbPoolFull) {
        return;
    }
    f32 dt = time * animation->mTimeScale;
    animation->mFrameTime = dt;
    if (animation->mPendingState) {
        animation->mState = animation->mPendingState;
        animation->mTimer = animation->mTimerStart;
        animation->mPendingState = 0;
    }
    animation->tick(dt);
    int state = animation->mState;
    if ((state == 0x22 || state == 0x1F || state == 0x20) && animation->mFullPoseTimeLeft < 0.0f) {
        return;
    }
    if (animation->mChannel0.mNextAnim != 0xA2 && animation->mChannel0.mpState->mStatus == 2) {
        transitionChannel(animation, &animation->mChannel0);
        animation->mChannel0.mAnim = animation->mChannel0.mNextAnim;
        animation->setNextAnim0(animation->mChannel0.mQueuedAnim);
        animation->mChannel0.mQueuedAnim = 0xA2;
        animation->mChannel0.mNextEntryIndex = animation->mChannel0.mQueuedEntryIndex;
        animation->mTimer = animation->mTimerStart;
    }
    if (animation->mChannel1.mNextAnim != 0xA2 && animation->mChannel1.mpState->mStatus == 2) {
        transitionChannel(animation, &animation->mChannel1);
        animation->mChannel1.mAnim = animation->mChannel1.mNextAnim;
        animation->setNextAnim1(0xA2);
        animation->mTimer = animation->mTimerStart;
    }
    if (animation->mChannel2.mNextAnim != 0xA2 && animation->mChannel2.mpState->mStatus == 2) {
        transitionChannel(animation, &animation->mChannel2);
        animation->mChannel2.mAnim = animation->mChannel2.mNextAnim;
        animation->setNextAnim2(animation->mChannel2.mQueuedAnim);
        animation->mChannel2.mQueuedAnim = 0xA2;
        animation->mChannel2.mNextEntryIndex = animation->mChannel2.mQueuedEntryIndex;
    }
    animBlendAdvanceChannels(&animation->mBlend, dt);
    animBlendEvaluate(&animation->mBlend);
    bool walking = false;
    if (animation->mState == 1) {
        int direction = animation->mDirection;
        if (isSidewaysDirection(direction)) {
            walking = true;
        }
    }
    if ((!animation->mbTwistRequested || walking) && animation->mOverlayKind == 1) {
        animChannelRampWeight(&animation->mChannel2, 0.0f, animation->mpParams->mAimBlendOutTime);
    }
    if (animation->mPendingState) {
        animation->mState = animation->mPendingState;
        animation->mPendingState = 0;
    }
    u32 mode = animation->mMode;
    if (mode < 2 || animation->mFullPoseTimeLeft > 0.0f) {
        modelPoseFwAnimJoints(static_cast<cAnimatedModel*>(animation->mpModel), 1);
        animation->mSkippedPoseFrames = 0;
        animation->mFullPoseTimeLeft -= dt;
    } else {
        if (mode == 2) {
            modelPoseFirstThreeJointsFromClip(static_cast<cAnimatedModel*>(animation->mpModel));
        }
        animation->mSkippedPoseFrames++;
    }
    animation->updateHeadingPose();
    if (animation->mMode == 0) {
        animation->updateTurnPose();
        animation->updateTwist();
        animation->applyAimTurn(animation->mTiltPitch, animation->mTiltRoll, dt);
        animTurnNodeTowardsPoint(animation);
    }
    animUpdateRootMovement(animation);
    animRunClipKeys(animation);
}

// the vectors from mMoveDirX, mRootMoveX and mRootVelX (the header names their floats: other files read mRootMoveY and mRootVelY)
static inline sVector4* vectorAt(f32* x) {
    return reinterpret_cast<sVector4*>(x);
}

// the model's placement matrix (collisionShapeIdentity returns the model it is given)
static inline const sMatrix* placementOf(cAnimatedModelBase* model) {
    return reinterpret_cast<const sMatrix*>(collisionShapeIdentity(reinterpret_cast<sCollisionShape*>(model)));
}

extern sVector4 kPoseOriginPosition;

void cTroopAnimationStateMachine::findMaxWeightClips(int* idOther, f32* timeOther, int* idSpecial, f32* timeSpecial) {
    u32 id;
    f32 bestSpecial = 0.0f;
    f32 bestOther = 0.0f;
    *idOther = -1;
    *idSpecial = -1;
    for (u32 i = 0; i < mBlend.mCount; i++) {
        id = mBlend.mIds[i];
        if (id == 0x19 || id == 0x1A || id == 0x1C || id == 0x1E || id == 0x33) {
            if (mBlend.mWeights[i] > bestSpecial) {
                if (*idSpecial != id) {
                    *idSpecial = id;
                }
                bestSpecial = mBlend.mWeights[i];
                *timeSpecial = mBlend.mTimes[i];
            }
        } else if (mBlend.mWeights[i] > bestOther) {
            if (*idOther != id) {
                *idOther = id;
            }
            bestOther = mBlend.mWeights[i];
            *timeOther = mBlend.mTimes[i];
        }
    }
}

// the root's movement this frame (mRootMoveX.., per second mRootVelX..) from the blended clips, or from the direction
// mMoveDirX.. at mpZone in the moving states; the turn rate mTurnPerFrame
void animUpdateRootMovement(cTroopAnimationStateMachine* animation) {
    sVector4 direction;
    slotSetBlendTrackMovements(reinterpret_cast<sSlotSet*>(&animation->mPose), animation->mNodeIds[1], animation->mBlend.mCount,
                               animation->mBlend.mIds, animation->mBlend.mTimes, &animation->mBlend.mFractions[1],
                               vectorAt(&animation->mRootMoveX));
    int state = animation->mState;
    animation->mbRootMotion = (u32)animation->mMode < 2;
    if (state == 0x15 || state == 0x16 || state == 0x23) {
        cUnit* owner = static_cast<cUnit*>(animation->mpModel->mpOwner);
        if (!owner || !unitIsRemote(owner) || characterOrderInJump(static_cast<cCharacter*>(owner))) {
            animation->mRootVelY += physicsGetGravityStep();
        }
        vec4Copy(vectorAt(&animation->mRootMoveX), &vec4ScaleInto(*vectorAt(&animation->mRootVelX), animation->mFrameTime));
        animation->mbRootMotion = 1;
        animPoseSetItemVector(reinterpret_cast<sAnimPose*>(&animation->mPose), animation->mNodeIds[1], &kPoseOriginPosition);
    } else {
        vectorRotateY(vectorAt(&animation->mRootMoveX), animation->mMoveYaw);
        matrixTransformDirection(vectorAt(&animation->mRootMoveX), placementOf(animation->mpModel), vectorAt(&animation->mRootMoveX));
        if (animation->mChannel1.mpState->getStatus() == 3) {
            f32 phase = 1.0f;
            cBlendNode* node = animation->mChannel1.getNode();
            if (node) {
                phase = node->getWeightB();
            }
            if (0.0f == objectGetMatrix(animation->mpModel->mpOwner)->mRow[2].y) {
                animation->mRootVelY = 0.0f;
            }
            vec4Copy(vectorAt(&animation->mRootVelX),
                     &vec3Add(vec4ScaleInto(*vectorAt(&animation->mRootVelX), 1.0f - phase),
                              vec4ScaleInto(vec4ScaleInto(*vectorAt(&animation->mRootMoveX), 1.0f / animation->mFrameTime), phase)));
            vec4Copy(vectorAt(&animation->mRootMoveX), &vec4ScaleInto(*vectorAt(&animation->mRootVelX), animation->mFrameTime));
        } else {
            vec4Copy(vectorAt(&animation->mRootVelX), &vec4ScaleInto(*vectorAt(&animation->mRootMoveX), 1.0f / animation->mFrameTime));
        }
        animPoseSetItemVector(reinterpret_cast<sAnimPose*>(&animation->mPose), animation->mNodeIds[1], &kPoseOriginPosition);
        animation->mTurnPerFrame = kLeanTurnRate * (animation->mLean * animation->mFrameTime);
        int turnState = animation->mState;
        if (turnState == 0xC) {
            if (animation->mTurnInput > animation->mpParams->getTurnLimit()) {
                animation->mTurnPerFrame += kTurnSpinRateOnSpot * animation->mFrameTime;
            } else if (animation->mTurnInput < -animation->mpParams->getTurnLimit()) {
                animation->mTurnPerFrame -= kTurnSpinRateOnSpot * animation->mFrameTime;
            }
        } else if (turnState == 0x1D) {
            if (animation->mTurnInput > animation->mpParams->getTurnLimit()) {
                animation->mTurnPerFrame += kTurnSpinRateQueued * animation->mFrameTime;
            } else if (animation->mTurnInput < -animation->mpParams->getTurnLimit()) {
                animation->mTurnPerFrame -= kTurnSpinRateQueued * animation->mFrameTime;
            }
        } else if (turnState == 0xE) {
            if (animation->mTurnInput > animation->mpParams->getTurnLimit()) {
                animation->mTurnPerFrame += kTurnSpinRateMoving * animation->mFrameTime;
            } else if (animation->mTurnInput < -animation->mpParams->getTurnLimit()) {
                animation->mTurnPerFrame -= kTurnSpinRateMoving * animation->mFrameTime;
            }
        }
    }
    int moveState = animation->mState;
    if (moveState == 0x15 || moveState == 0x13 || moveState == 0x16 || moveState == 0x23 || moveState == 0xF || moveState == 5 ||
        moveState == 0x3E || moveState == 0x49 || moveState == 0x4A || moveState == 0x4B || moveState == 0x4C || moveState == 0x4D ||
        moveState == 0x4E) {
        __ct__8sVector4Fv(&direction);
        matrixTransformDirection(vectorAt(&animation->mMoveDirX), placementOf(animation->mpModel), &direction);
        animation->mbRootMotion = 1;
        f32 speed = animation->mMoveSpeed;
        animation->mRootVelX = direction.x * speed;
        animation->mRootVelZ = direction.z * speed;
        animation->mRootMoveX = animation->mRootVelX * animation->mFrameTime;
        animation->mRootMoveZ = animation->mRootVelZ * animation->mFrameTime;
    }
    if (animation->mState == 0xE || animation->mState == 0xF) {
        f32 maxSpeed = 6.0f;
        f32 lengthSq = vec3SquaredLength(vectorAt(&animation->mRootVelX));
        if (lengthSq > maxSpeed * maxSpeed) {
            vec4ScaleInPlace(vectorAt(&animation->mRootVelX), maxSpeed / mathFastSqrt(lengthSq));
            vec4Copy(vectorAt(&animation->mRootMoveX), &vec4ScaleInto(*vectorAt(&animation->mRootVelX), animation->mFrameTime));
        }
    }
}

int cTroopAnimationStateMachine::getMoveAnimation(int direction) {
    switch (direction) {
    case 0:
        return 0x92;
    case 1:
        return 0x93;
    case 2:
        return 0x95;
    case 3:
        return 0x94;
    default:
        return 0xA2;
    }
}

void cTroopAnimationStateMachine::startMove(int direction) {
    int anim = getMoveAnimation(direction);
    startOnChannel(&mChannel1, anim, &mChannel1.mWeight, 0.0f);
    mDirection = direction;
    setNextAnim1(0xA2);
    mChannel1.mAnim = anim;
}

void cTroopAnimationStateMachine::restartBlend() {
    if (mChannel1.mNextAnim == 0xA2) {
        setNextAnim1(mChannel1.mAnim);
        sAnimHandle* handle = mpHandles[mChannel1.mAnim];
        mChannel1.mNextEntryIndex = 0;
        animClipPlayInit(handle->mpEntries, 0x200, mChannel1.mNextAnim, 0.05f, 0.0f, 1.0f);
        updateWalkBlend();
    }
}

void cTroopAnimationStateMachine::setDirection(int direction) {
    if (mChannel1.mAnim == 0xA2) {
        startMove(direction);
    } else {
        setNextAnim1(getMoveAnimation(direction));
        sAnimHandle* handle = mpHandles[mChannel1.mAnim];
        if (!findEntry(handle, mChannel1.mNextAnim, &mChannel1.mNextEntryIndex)) {
            mChannel1.mNextEntryIndex = 0;
            int flags = 0;
            int anim = mChannel1.mAnim;
            if (anim <= 0xB || (anim >= 0x92 && anim <= 0x95)) {
                flags |= 0x200;
            }
            f32 blend = (anim == 0x27) ? 0.01f : 0.3f;
            animClipPlayInit(handle->mpEntries, flags, mChannel1.mNextAnim, blend, 0.0f, 1.0f);
        }
        mDirection = direction;
        updateWalkBlend();
    }
}

void cTroopAnimationStateMachine::updateWalkBlend() {
    f32 low = mWalkSpeed[mDirection];
    f32 high = mRunSpeed[mDirection];
    f32 t;
    if (mMoveSpeed <= low) {
        t = 0.0f;
    } else if (mMoveSpeed >= high) {
        t = 1.0f;
    } else {
        t = (mMoveSpeed - low) / (high - low);
    }
    f32 delta = t - mChannel1.mWeight;
    mChannel1.mWeight += clampByOd(delta, -0.2f, 0.2f);
}

bool cTroopAnimationStateMachine::findEntry(sAnimHandle* handle, u32 id, int* index) {
    for (u32 i = 1; i < handle->mCount; i++) {
        if (id == handle->mpEntries[i].mId) {
            *index = i;
            return true;
        }
    }
    return false;
}

void cTroopAnimationStateMachine::startTwist() {
    bool walking;
    int direction;
    mbTwistRequested = 1;
    walking = false;
    int state = mState;
    if (state == 1) {
        direction = mDirection;
        if (isSidewaysDirection(direction)) {
            walking = true;
        }
    }
    bool turning = true;
    if (mbTwistRequested && !walking && mOverlayKind == 1) {
        switch (state) {
        case 1:
        case 0xA:
        case 0xB:
        case 0xC:
        case 0x21:
        case 0x22:
            turning = false;
        case 0x1C:
        case 0x1D:
            if (turning) {
                setNextAnim2(0x33);
            } else {
                setNextAnim2(0x1A);
            }
            mChannel2.mNextEntryIndex = 0;
            sAnimHandle* handle = mpHandles[mChannel2.mAnim];
            f32 blend = mpParams->mAimBlendInTime;
            animClipPlayInit(handle->mpEntries, 0, mChannel2.mNextAnim, blend, 0.0f, 1.0f);
            animChannelRampWeight(&mChannel2, 0.99f, mpParams->mAimBlendInTime);
            break;
        }
    }
}

void cTroopAnimationStateMachine::setOverlay(int value) {
    if (value == mOverlayKind || mbPoolFull) {
        return;
    }
    mOverlayKind = value;
    int anim = 0xA2;
    switch (value) {
    case 1:
        anim = 0x1A;
        break;
    case 10:
        anim = 0x8F;
        break;
    case 2:
        anim = 0x19;
        break;
    case 3:
        anim = 0x1C;
        break;
    case 4:
        anim = 0x1E;
        break;
    case 5:
        anim = 0x50;
        break;
    case 7:
        anim = 0x52;
        break;
    case 9:
        anim = 0x6B;
        break;
    }
    startOnChannel(&mChannel2, anim, &mChannel2.mWeight, 0.0f);
    setNextAnim2(0xA2);
    mChannel2.mAnim = anim;
}

void cTroopAnimationStateMachine::changeOverlay(int value) {
    if (mbPoolFull) {
        return;
    }
    if (mOverlayKind == 0) {
        setOverlay(value);
        return;
    }
    if (value == mOverlayKind) {
        return;
    }
    switch (value) {
    case 10:
        animPlayOverlay(this, 10, 0x8F, 0.3f, 1.0f);
        break;
    case 2:
        animPlayOverlay(this, 2, 0x19, 0.3f, 1.0f);
        break;
    case 3:
        animPlayOverlay(this, 3, 0x1C, 0.3f, 1.0f);
        break;
    case 4:
        animPlayOverlay(this, 4, 0x1E, 0.3f, 1.0f);
        break;
    case 5:
        animPlayOverlay(this, 5, 0x50, 0.3f, 1.0f);
        break;
    case 7:
        animPlayOverlay(this, 7, 0x52, 0.3f, 1.0f);
        break;
    case 9:
        animPlayOverlay(this, 9, 0x6B, 0.1f, 1.0f);
        break;
    }
}

void cTroopAnimationStateMachine::finishOverlay() {
    setNextAnim2(0x1A);
    sAnimHandle* handle = mpHandles[mChannel2.mAnim];
    mChannel2.mNextEntryIndex = 0;
    f32 blend = mpParams->mAimBlendInTime;
    animClipPlayInit(handle->mpEntries, 0, mChannel2.mNextAnim, blend, 0.0f, 1.0f);
    mOverlayKind = 1;
    bool walking = false;
    if (mState == 1) {
        int direction = mDirection;
        if (isSidewaysDirection(direction)) {
            walking = true;
        }
    }
    if (!mbTwistRequested || walking) {
        animChannelRampWeight(&mChannel2, 0.0f, mpParams->mAimBlendOutTime);
    }
}

void animPlayOverlay(cTroopAnimationStateMachine* controller, int value, int anim, f32 blend, f32 weight) {
    int state = controller->mState;
    if (state == 1 || state == 0xA || state == 0xB || state == 0xC || state == 0x1C || state == 0x1D || state == 0x21 || state == 0x22) {
        controller->setNextAnim2(anim);
        controller->mChannel2.mNextEntryIndex = 0;
        f32 speed = 1.0f;
        if (value == 3) {
            speed = controller->getAnimLength(anim) / controller->mReloadTime;
        }
        sAnimHandle* handle = controller->mpHandles[controller->mChannel2.mAnim];
        animClipPlayInit(handle->mpEntries, 0, anim, blend, 0.0f, speed);
        if (value == 5) {
            controller->mOverlayTimeLeft = 999999.9f;
        } else if (anim < (int)controller->mpAnimSet->mCount) {
            controller->mOverlayTimeLeft = weight * controller->getAnimLength(anim) / speed;
            if ((u32)(controller->mState - 0x1C) <= 1) {
                f32 time = controller->mOverlayTimeLeft;
                f32 lead = controller->mpParams->mAimBlendOutTime;
                controller->mOverlayTimeLeft = time - lead;
            }
        } else {
            controller->mOverlayTimeLeft = 1.0f;
        }
        controller->mOverlayKind = value;
        animChannelRampWeight(&controller->mChannel2, 0.99f, blend);
    }
}

void cTroopAnimationStateMachine::setMode(int mode) {
    mMode = mode;
    u32 flags = 0;
    switch (mode) {
    case 0:
        break;
    case 1:
        flags |= 1;
        break;
    case 2:
        break;
    }
    mPose.mFlags = flags;
}

void cTroopAnimationStateMachine::setGroundTilt(const sVector4* normal, const sMatrix* matrix) {
    sMatrix copy;
    psCopyMtx44PairsZwFirst(copy, matrix);
    matrixLayOnSurface((sVector4*)&copy, normal);
    mTiltPitch = mathAsinClamped(copy.mRow[2].y);
    mTiltRoll = mathAsinClamped(copy.mRow[0].y);
}

void cTroopAnimationStateMachine::setLookAtPoint(const sVector4* v) {
    mbLookAtSet = 1;
    psCopyVec4(&mLookAtPoint, v);
}

void cTroopAnimationStateMachine::clearLookAt() {
    mbLookAtSet = 0;
}

int cTroopAnimationStateMachine::getVictoryDanceType() {
    return animationSetOf(mpParams)->pickVictoryType();
}

void cTroopAnimationStateMachine::setUseAnimVariants(u32 value) {
    if (mbUseAnimVariants != value) {
        int anim = mChannel1.mAnim;
        mbUseAnimVariants = value;
        if (anim != resolveAnim(anim) || (value == 0 && anim >= 0x7E && anim <= 0x8D) || (value == 0 && anim >= 0x9D && anim <= 0xA0)) {
            switch (mState) {
            case 1:
                animEnterWalk(this);
                break;
            case 2:
                animEnterStandingClip(this);
                break;
            case 0xC:
                animEnterTurnOnSpot(this);
                break;
            }
        }
    }
}

void cTroopAnimationStateMachine::startOnChannel(sAnimChannel* channel, int anim, f32* weight, f32 time) {
    animStateStartClip(channel->mpState, anim, weight, time);
    if (channel->mpState->mClip == -1) {
        gActiveLog->print("Animation freelist is full, all items allocated, cannot allocate item");
        mbPoolFull = 1;
    }
}

// the key times of animation id's clip, 0 when the set has none
static inline sKeyTimes* clipKeysOf(cTroopAnimationStateMachine* controller, u32 id) {
    sAnimClipSet* set = controller->mpAnimSet;
    if (id < set->mCount && set->mpSlots && set->mpSlots[id].mpClip) {
        return set->mpSlots[id].mpClip->mpKeys;
    }
    return 0;
}

// the key times of the two clips of the highest weight (findMaxWeightClips) run from where they were last read
// to the clips' times now (animClipKeyCallback for each key passed); a new clip or one that went back starts from 0
void animRunClipKeys(cTroopAnimationStateMachine* controller) {
    controller->mKeysOther.mKeyTime = controller->mKeysOther.mClipTime;
    int lastOther = controller->mKeysOther.mId;
    controller->mKeysSpecial.mKeyTime = controller->mKeysSpecial.mClipTime;
    int lastSpecial = controller->mKeysSpecial.mId;
    controller->findMaxWeightClips(&controller->mKeysOther.mId, &controller->mKeysOther.mClipTime, &controller->mKeysSpecial.mId,
                                   &controller->mKeysSpecial.mClipTime);
    if (controller->mKeysOther.mId != lastOther || controller->mKeysOther.mClipTime < controller->mKeysOther.mKeyTime) {
        controller->mKeysOther.mKeyIndex = 0;
        controller->mKeysOther.mKeyTime = 0.0f;
    }
    if (controller->mKeysSpecial.mId != lastSpecial || controller->mKeysSpecial.mClipTime < controller->mKeysSpecial.mKeyTime) {
        controller->mKeysSpecial.mKeyIndex = 0;
        controller->mKeysSpecial.mKeyTime = 0.0f;
    }
    if (controller->mKeysOther.mId != -1) {
        sKeyTimes* keys = clipKeysOf(controller, controller->mKeysOther.mId);
        if (keys) {
            f32 delta;
            if (lastOther != controller->mKeysOther.mId) {
                keyTimesFindFirstAfter(keys, &controller->mKeysOther.mKeyIndex, controller->mKeysOther.mKeyTime);
                delta = controller->mKeysOther.mClipTime - controller->mKeysOther.mKeyTime;
            } else {
                delta = controller->mKeysOther.mClipTime - controller->mKeysOther.mKeyTime;
            }
            if (controller->mKeysOther.mId < 0x92) {
                keyTimesAdvanceTime(keys, controller->getClipKind(controller->mKeysOther.mId) == 2, &controller->mKeysOther.mPending,
                                    &controller->mKeysOther.mKeyIndex, &controller->mKeysOther.mKeyTime, animClipKeyCallback,
                                    controller->mpModel, controller->mpEffectManager, delta);
            }
        }
    }
    if (controller->mKeysSpecial.mId != -1) {
        sKeyTimes* keys = clipKeysOf(controller, controller->mKeysSpecial.mId);
        if (keys) {
            f32 delta;
            if (lastSpecial != controller->mKeysSpecial.mId) {
                keyTimesFindFirstAfter(keys, &controller->mKeysSpecial.mKeyIndex, controller->mKeysSpecial.mKeyTime);
                delta = controller->mKeysSpecial.mClipTime - controller->mKeysSpecial.mKeyTime;
            } else {
                delta = controller->mKeysSpecial.mClipTime - controller->mKeysSpecial.mKeyTime;
            }
            keyTimesAdvanceTime(keys, controller->getClipKind(controller->mKeysSpecial.mId) == 2, &controller->mKeysSpecial.mPending,
                                &controller->mKeysSpecial.mKeyIndex, &controller->mKeysSpecial.mKeyTime, animClipKeyCallback,
                                controller->mpModel, controller->mpEffectManager, delta);
        }
    }
}

// the key callback of animRunClipKeys: the model's owner gets the key's value (slot 301), then the effect manager
void animClipKeyCallback(void* effects, void* model, u32 value) {
    static_cast<cOrderUnit*>(static_cast<cAnimatedModel*>(model)->mpOwner)->onAnimationKey(value);
    animEffectManagerTriggerChecked(static_cast<cAnimationTriggeredEffectManager*>(effects), static_cast<cAnimatedModel*>(model), value);
}

// __sinit
sVector4 kPoseOriginPosition(0.0f, 0.0f, 0.0f, 1.0f);
