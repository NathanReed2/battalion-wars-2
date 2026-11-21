// The troop's movement controller (cTroopMovementController: the ground, the slope and the water), the network state
// (cCharacterNetState) and the reflection of cTroopVoiceManagerBase (its messages by id), and at the end the static
// initialiser: the class's statics and its 37 registered messages.
#include "game/cTroopVoiceManagerBase.h"
#include "game/net/event_ids.h"

// defined before cCharacterNetState.h brings in cNetCharacterStateMessage
s32 gFallingMessageTypeId;                               // the type id of message (cFallingMessage::typeId)
s8 gFallingMessageTypeIdGuard;                                // its guard

// these three are defined before cTroopAnimationController (cTroop.h)
#include "game/cCharacterNetState.h"
#include "game/cTroopMovementController.h"
#include "game/net/cFallingMessage.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/cMovingUnit.h"
#include "game/cTroop.h"
#include "game/sTroopBase.h"
#include "game/cTroopAnimationSet.h"
#include "game/cContextSensitiveIdleList.h"
#include "game/cTroopAnimationController.h"
#include "game/cLog.h"
#include "game/cAnimatedModel.h"
#include "game/cNodeHierarchy.h"
#include "game/cGroundProbe.h"
#include "game/cWorld.h"
#include "game/cReflectionManager.h"
#include "game/sBounds.h"
#include "game/sChunkBox.h"
#include "game/sVector2.h"
#include "game/sWaterHit.h"
#include "game/ground_height_calls.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/fastSqrt.h"
#include "game/frame_time.h"
#include "game/net/cGame.h"
#include "game/net/cNetGame.h"
#include "game/net/cOrder.h"
#include "game/net/cNetCharacterStateMessage.h"
#include "MSL/math.h"
#include "game/msl_math_calls.h"
#include "game/ReflectObject.h"
#include "game/cObjectPropertyDef.h"
#include "game/cBlendNode.h"
#include "game/scalar_ops.h"
#include "game/cMovementController.h"
#include "game/cCharacter.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/cCharacterMovementController.h"
#include "game/cUnit.h"

struct sSlotSet;
struct sItemList;
class cAnimClipEntry;
class cAnimBlendEntry;

extern "C" {
int worldIsCellLoadedAt(cWorld* world, const sVector2* xz);                                 // nonzero once the ground at (x, z) is there
void* unitGetActions(cUnit* unit);                                                     // the unit's actions (a cActionStack)
int unitIsActive(cUnit* unit);
}

extern s32 gCurrentMemoryFrame;                        // heap of the level being set up (1 or 2)
extern cLog* gActiveLog;              // active log
extern const f32 kGroundProbeReach;                  // the probe's reach below the start of a unit on the ground
extern sVector4 gAxisX;
extern sVector4 gAxisZ;
extern s32 gNoObject[2];                        // word 0 is the "no object" id

// The table entries of the soldier's clips: the play records follow the entry's own one.
struct sAnimPlayRecord {
  u8 pad_00[0x14];
};
struct sAnimTrackView {
  u8 pad_00[0xC];
  sAnimPlayRecord* mpRecords;
};
static inline u32 flagsOf(const cCharacter* unit) { return unit->mCharacterFlags; }

// v scaled by s
static inline void scaleBy(sVector4& v, f32 s) {
    psScaleVec4(&v, &v, s);
}

// ---- cTroopMovementController: the troop's movement controller ----

cTroopMovementController::cTroopMovementController(cUnit* owner) : cCharacterMovementController(static_cast<cMovingUnit*>(owner)) {
}

cTroopMovementController::~cTroopMovementController() {
}

// the controller's troop
static inline cTroop* troopOf(cTroopMovementController* controller) {
    return static_cast<cTroop*>(static_cast<cCharacter*>(static_cast<cUnit*>(controller->mpUnit)));
}

// the ground probe of the controller
static inline cGroundProbe* probeOf(cTroopMovementController* controller) {
    return &controller->mProbe;
}

// from * (1 - t) + to * t
static inline f32 blendTo(const f32& from, const f32& to, f32 t) {
    f32 rest = 1.0f - t;
    return to * t + from * rest;
}

// the water level of the world
static inline f32 waterLevel(cWorld* world) {
    return world->mWaterLevel;
}

static inline bool isZero3(const sVector4* v) {
    if (v->x == 0.0f && v->y == 0.0f && v->z == 0.0f) {
        return true;
    }
    return false;
}

// (slot 4): the troop's vertical movement: the slope pushes a sliding unit down, the probe follows the predicted
// position, the unit falls and swims (mSwimState: 0 on land, 1 / 2 in water, 3 leaving it)
void cTroopMovementController::updateGroundContact() {
    if (!mGoal.mMode) {
        return;
    }
    bool moving = false;
    cTroop* unit = troopOf(this);
    sTroopBase* data = unit->mBase;
    if (mMoveVelocity.x || mMoveVelocity.y || mMoveVelocity.z) {
        moving = true;
        unit->mCharacterFlags &= ~0x20;
    }
    if (mProbe.mObjectId == gNoObject[0] && !moveIsUpdateFrame(this) &&
        (mpUnit->mUpdateLod != 1 || !(psDot3(&mProbe.mAim, &gAxisY) < 0.9f))) {
        if (moving && !isJumping() && !isSwimming() && mProbe.mStart.y >= 0.0f) {
            f32 slope = psDot3(&mProbe.mAim, &gAxisY);
            scaleBy(mMoveVelocity, slope);
            unit->mPosition.y -= psDot3(&mProbe.mAim, &mMoveVelocity) * frameTime();
        }
        return;
    }
    if (mProbe.mHit.mFlags & 0x10) {
        sVector2 xz(unit->mPosition.x, unit->mPosition.z);
        if (worldIsCellLoadedAt(gWorldInstance, &xz)) {
            moving = true;
        }
    }
    const sVector4* frame = reinterpret_cast<const sVector4*>(&unit->mRight);   // the unit's matrix rows
    sVector4 next = psAdd3(frame[3], scaled(mMoveVelocity, frameTime()));
    if (moving || (unit->mCharacterFlags & 0x10)) {
        psCopyVec4(&probeOf(this)->mStart, &next);
        if (isJumping()) {
            f32 zero = 0.0f;
            mProbe.mScale = zero;
            f32 dt = gFrameTime;
            f32 fall = mMoveVelocity.y * dt;
            if (fall < zero) {
                mProbe.mScale = zero - fall;
            }
        } else {
            mProbe.mScale = kGroundProbeReach;
        }
        mProbe.mStart.y = maxByDifference(mProbe.mStart.y, 0.0f);
        probeOf(this)->trace(unit);
    }
    if (isJumping() || isSwimming()) {
        unit->mCharacterFlags &= ~0x20;
    } else if (mProbe.mStart.y >= 0.0f) {
        if (mProbe.mStart.y < next.y - 2.0f) {
            cFallingMessage message;
            message.dispatch(&static_cast<cMsgQueue&>(*unit));
            return;
        }
        f32 slope = psDot3(&mProbe.mAim, &gAxisY);
        scaleBy(mMoveVelocity, slope);
        const sVector4& position = frame[3];
        psCutPad(&position);
        psCopyVec4(&next, &psAdd3(position, scaled(mMoveVelocity, frameTime())));
        if (flagsOf(unit) & 0x10) {
            unit->mCharacterFlags &= ~0x30;
        }
    } else {
        unit->mCharacterFlags |= 0x10;
    }
    if (unit->mCharacterFlags & 0x20) {
        return;
    }
    if (!(next.y >= 0.0f)) {
        return;
    }
    f32 water = waterLevel(gWorldInstance);
    cTroopAnimationStateMachine* animation = unit->getAnimationStateMachine();
    f32 weight = 1.0f;
    bool weighted = false;
    if (mbWaterTransition && animation->getSecondChannelStatus() == 3) {
        cBlendNode* node = animation->mChannel1.mObject.mpNode;
        if (node) {
            weight = node->getWeightB();
            weighted = true;
        }
    }
    switch (mSwimState) {
    case 0:
        if (mbWaterTransition) {
            unit->mPosition.y = blendTo(unit->mPosition.y, mProbe.mStart.y, weight);
            if (weight > 0.9f) {
                mbWaterTransition = 0;
            }
        } else {
            if (isJumping()) {
                if (characterOrderInJump(unit)) {
                    weight = maxByDifference(mProbe.mStart.y, gWorld->mWaterLevel);
                    if (characterOrderJumpFalling(unit) && mMoveVelocity.y < 0.0f && (unit->mPosition.y <= weight || next.y <= weight)) {
                        mbJumping = 0;
                        mbJustLanded = 1;
                        unit->mCharacterFlags |= 0x100;
                    }
                } else {
                    mbJumping = 0;
                    mbJustLanded = 1;
                    unit->mCharacterFlags |= 0x100;
                }
            }
            if (!isJumping()) {
                standOnGround();
            }
        }
        if (water > mProbe.mStart.y) {
            cNodeHierarchy* resource = unit->mpModel->mpResource;
            f32 size = absf(resource->mMax.y - resource->mMin.y);
            f32 depth = size * (0.9f - data->buoyancy);
            if (water > unit->mPosition.y + depth) {
                mbJumping = 0;
                unit->mbShowWeaponModel = 0;
                if (objectIsLive(unit)) {
                    mbWaterTransition = 1;
                    animEnterState(animation, 0xE, 1.0f);
                }
                mSwimState = 2;
            }
        }
        break;
    case 1:
        unit->mPosition.y = blendTo(unit->mPosition.y, water, weight);
        if (weight >= 0.9f) {
            mSwimState = 2;
        }
        break;
    case 2:
        if (objectIsLive(unit)) {
            cNodeHierarchy* resource = unit->mpModel->mpResource;
            f32 size = absf(resource->mMax.y - resource->mMin.y);
            f32 depth = size * (0.9f - data->buoyancy);
            if (water < 1.5f * depth + mProbe.mStart.y) {
                bool steep = false;
                if (mProbe.mStart.y > 0.0f && mProbe.mAim.y <= data->maxSlope) {
                    steep = true;
                }
                f32 along = psDot3(&mMoveVelocity, &mProbe.mAim);
                if (steep && along < 0.0f) {
                    psCopyVec4(&mMoveVelocity, &gOrigin);
                }
            }
            if (water < mProbe.mStart.y + depth) {
                unit->mbShowWeaponModel = 1;
                mbWaterTransition = 1;
                animEnterState(animation, 1, 1.0f);
                mSwimState = 0;
            } else if (animation->mState != 0xE && animation->mState != 0xF) {
                mbWaterTransition = 1;
                animSetState(animation, 0xE, 1.0f);
            }
        }
        if (mbWaterTransition) {
            if (weighted) {
                unit->mPosition.y = blendTo(unit->mPosition.y, water, weight);
                if (weight > 0.9f) {
                    mbWaterTransition = 0;
                }
            }
        } else if (objectIsLive(unit)) {
            unit->mPosition.y = water;
        }
        break;
    case 3:
        unit->mPosition.y = blendTo(unit->mPosition.y, mProbe.mStart.y, weight);
        if (weight >= 0.9f) {
            mSwimState = 0;
        }
        break;
    }
}

// x * x + y * y + z * z of a row
static inline void normaliseRow(sVector4& v) {
    f32 length = vecLength(&v);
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

// (slot 34): stands the unit upright (up = y, the right and forward rows from the facing) once, and puts it on the
// probe's ground (a remote unit on the nearer of the two hits when it is more than one unit off)
void cTroopMovementController::standOnGround() {
    cTroop* unit = troopOf(this);
    sTroopBase* data = unit->mBase;
    if (unit->mCharacterFlags & 0x20) {
        return;
    }
    psCopyVec4(&unit->mUp, &gAxisY);
    unit->mUp.w = 0.0f;
    unit->mRight.x = unit->mUp.y * unit->mForward.z - unit->mUp.z * unit->mForward.y;
    unit->mRight.y = unit->mUp.z * unit->mForward.x - unit->mUp.x * unit->mForward.z;
    unit->mRight.z = unit->mUp.x * unit->mForward.y - unit->mUp.y * unit->mForward.x;
    unit->mRight.w = 0.0f;
    if (psLengthSq3ZInC(&unit->mRight) > 0.5f) {
        normaliseRow(unit->mRight);
        unit->mForward.x = unit->mRight.y * unit->mUp.z - unit->mRight.z * unit->mUp.y;
        unit->mForward.y = unit->mRight.z * unit->mUp.x - unit->mRight.x * unit->mUp.z;
        unit->mForward.z = unit->mRight.x * unit->mUp.y - unit->mRight.y * unit->mUp.x;
        unit->mForward.w = unit->mRight.w;
    } else {
        psCopyVec4(&unit->mRight, &gAxisX);
        psCopyVec4(&unit->mForward, &gAxisZ);
    }
    unit->mCharacterFlags |= 0x20;
    if (unit->mRemote) {
        if (__fabsf(unit->mPosition.y - (mProbe.mStart.y + data->mYOffset)) > 1.0f && mProbe.mObjectId != gNoObject[0]) {
            f32 first = data->mYOffset + mProbe.mHit.mPosition.y;
            f32 second = mProbe.mEnd.y + data->mYOffset;
            if (__fabsf(first - unit->mPosition.y) < absf(second - unit->mPosition.y)) {
                unit->mPosition.y = first;
            } else {
                unit->mPosition.y = second;
            }
        } else {
            unit->mPosition.y = mProbe.mStart.y + data->mYOffset;
        }
    } else {
        unit->mPosition.y = mProbe.mStart.y + data->mYOffset;
    }
    mbJumping = 0;
    mMoveVelocity.y = 0.0f;
    unit->mFlags |= 0x60000;
}

// (slot 35): probes the ground under the unit when it needs it (the first frames of a unit that is shown, the
// ground just loaded, or flag 0x10), takes the water hit as the ground when it is higher than the probe's, then standOnGround
void cTroopMovementController::probeGround() {
    cTroop* unit = troopOf(this);
    sTroopBase* data = unit->mBase;
    bool probe = false;
    bool water = false;
    sWaterHit ground;
    ground.mPosition.y = -1.0f;
    if ((unit->mDrawFlags & 1) && unit->mUpdateLod < 2) {
        probe = true;
        unit->mCharacterFlags &= ~0x20;
    }
    if (mProbe.mHit.mFlags & 0x10) {
        sVector2 xz(unit->mPosition.x, unit->mPosition.z);
        if (worldIsCellLoadedAt(gWorldInstance, &xz)) {
            probe = true;
        }
    }
    if (probe || (unit->mCharacterFlags & 0x10)) {
        psCopyVec4(&probeOf(this)->mStart, &unit->mPosition);
        mProbe.mScale = isJumping() ? 0.0f : kGroundProbeReach;
        probeOf(this)->trace(unit);
        if (unit->mCharacterFlags & 4) {
            psCopyVec4Pairs(ground.mPosition, &unit->mPosition);
            getGroundHeight(&ground);
            water = true;
        }
    }
    if (water) {
        mSwimState = 0;
        if (ground.mPosition.y > -1.0f) {
            cNodeHierarchy* resource = unit->mpModel->mpResource;
            f32 size = __fabsf(resource->mMax.y - resource->mMin.y);
            f32 depth = (1.0f - data->buoyancy) * size;
            if (unit->mRemote) {
                depth = 0.0f;
            }
            if (ground.mPosition.y > mProbe.mStart.y + depth) {
                mProbe.mStart.y = maxByDifference(ground.mPosition.y - depth, 0.0f);
                psCopyVec4(&mProbe.mAim, &ground.mNormal);
                mSwimState = 1;
            }
        }
    }
    if (mProbe.mStart.y >= 0.0f) {
        if (flagsOf(unit) & 0x10) {
            unit->mCharacterFlags &= ~0x30;
        }
    } else {
        unit->mCharacterFlags |= 0x10;
    }
    standOnGround();
}

// The type data of the character touchCharacterBox touches (its first member): the x and z scales of its box
struct sTouchedBase {
  u8 pad_000[0x470];
  f32 mBoxScaleX;
  f32 mBoxScaleZ;
};
class cTouchedCharacter : public cCharacter {
public:
  sTouchedBase* mpBase;
};

// (slot 42): pushes the contact out of the other character's box (its model's bounds scaled by its type data in x
// and z), then steers away from its model's sphere
void cTroopMovementController::touchCharacterBox(cMovingUnit* other, sContactRecord* contact, f32 distanceSquared, int push, int test) {
    cMovingUnit* unit = mpUnit;
    if (push) {
        sChunkBox box;
        cNodeHierarchy* resource = other->mpModel->mpResource;
        psCopyVec4Pairs(box.mMin, &resource->mMin);
        psCopyVec4Pairs(box.mMax, &resource->mMax);
        box.mMin.x *= static_cast<cTouchedCharacter*>(static_cast<cCharacter*>(static_cast<cUnit*>(other)))->mpBase->mBoxScaleX;
        box.mMax.x *= static_cast<cTouchedCharacter*>(static_cast<cCharacter*>(static_cast<cUnit*>(other)))->mpBase->mBoxScaleX;
        box.mMin.z *= static_cast<cTouchedCharacter*>(static_cast<cCharacter*>(static_cast<cUnit*>(other)))->mpBase->mBoxScaleZ;
        box.mMax.z *= static_cast<cTouchedCharacter*>(static_cast<cCharacter*>(static_cast<cUnit*>(other)))->mpBase->mBoxScaleZ;
        boundsPushSphereOut(reinterpret_cast<sVector4*>(contact->mCentre), reinterpret_cast<const sBounds*>(&box), reinterpret_cast<const sMatrix*>(&other->mRight),
                            &contact->mCorrectedVelocity, 0, unit->getMoveController()->isJumping(), 0, 0);
    }
    if (test) {
        steerPushAwayFromSphere(this, other, reinterpret_cast<const sVector4*>(other->mpModel->mWorldEntry), 0);
    }
}

inline void cFallingMessage::dispatch(void* queue) {
    msgQueueDispatch(queue, this, typeId());
}

f32 cTroopMovementController::getMinSlopeNormalY() {
    return 0.707f;
}

// ---- cCharacterNetState: the troop's network state ----

// the state message of the troop: its id, activity and target, health steps and the current action's kind
extern "C" void troopStateFillMessage(cCharacterNetState* state, cNetCharacterStateMessage* message) {
    message->mObjectId = state->mpOwner->mObjectId;
    message->mMode = unitIsActive(state->mpOwner) ? state->mValueKind : 3;
    switch (static_cast<int>(state->mValueKind)) {
    case 1: {
        cObjectHeader* header = cReflectionManager::get().findObject(*reinterpret_cast<const cObjectId*>(&state->mObjectId));
        cUnit* target = static_cast<cUnit*>(header ? static_cast<cReflect*>(header) : 0);
        if (target) {
            message->mTargetObjectId = target->mObjectId;
        } else {
            message->mTargetObjectId = 0xFF;
        }
        break;
    }
    case 2:
        message->mElevation = state->mFloatValue;
        break;
    case 0:                                     // no target
        break;
    }
    cActionStack* actions = static_cast<cActionStack*>(unitGetActions(state->mpOwner));
    if (actions->mpCurrent) {
        message->mCharacterMode = actions->mpCurrent->getActionMode();
    } else {
        message->mCharacterMode = 0;
    }
    message->mbFiredThisFrame = state->mbFiredThisFrame;
    message->mHealthStep = unitGetHealthSteps(state->mpOwner, 15);
    message->mSequence = state->mpOwner->mSpawnCounter;
}

int cOrder::getActionMode() {
    return mActionMode;
}

// the fields of the state message that are compared (not the word at +8), as cBuildingNetState's (cCharacter)
static inline bool sameMessage(const cNetCharacterStateMessage& a, const cNetCharacterStateMessage& b) {
    bool equal = a.mCharacterMode == b.mCharacterMode;
    bool base = (a.mMode == b.mMode) & (a.mElevation == b.mElevation);
    base &= a.mTargetObjectId == b.mTargetObjectId;
    base &= a.mHealthStep == b.mHealthStep;
    base &= a.mbFiredThisFrame == b.mbFiredThisFrame;
    base &= a.mSequence == b.mSequence;
    base &= a.mObjectId == b.mObjectId;
    equal &= base;
    return equal;
}

// (slot 7): sends the state message in a network game; counts how often in a row it was the same
void cCharacterNetState::sendState() {
    cNetCharacterStateMessage message;
    troopStateFillMessage(this, &message);
    if (gGame.mIsNetworkGame) {
        message.dispatch(gGame.mpSession->mpMessages);
    }
    bool unchanged = sameMessage(mMessage2, message);
    if (unchanged) {
        mUnchangedSendCount++;
    } else {
        mMessage2 = message;
        mUnchangedSendCount = 0;
    }
}

// (slot 3): the send interval: 5 s on request, else a third of a second, doubled for each time in a row the state
// was the same, at most two thirds
f32 cCharacterNetState::getStateSendInterval(int slow) {
    f32 interval = 0.33333334f;
    if (slow) {
        interval = 5.0f;
    } else {
        cNetCharacterStateMessage message;
        troopStateFillMessage(this, &message);
        bool unchanged = sameMessage(message, mMessage2);
        if (unchanged) {
            for (u32 i = 0; i < mUnchangedSendCount; i++) {
                interval *= 2.0f;
                if (interval > 0.6666667f) {
                    return 0.6666667f;
                }
            }
        }
    }
    return interval;
}

cCharacterNetState::~cCharacterNetState() {
}

// ---- cTroopVoiceManagerBase ----

REFLECT_REGISTER_PROPERTY(cTroopVoiceManagerBase)

REFLECT_SAVE(cTroopVoiceManagerBase)

REFLECT_CREATE(cTroopVoiceManagerBase)

REFLECT_ISKINDOF(cTroopVoiceManagerBase, cBase)

REFLECT_RESOLVE(cTroopVoiceManagerBase, cBase)

REFLECT_GET_CLASS(cTroopVoiceManagerBase)

REFLECT_PROPERTIES(cTroopVoiceManagerBase, cBase)

int cTroopVoiceManagerBase::getPool() {
    return 0;
}

void cTroopVoiceManagerBase::endCreate() {
}

// the 47 messages one by one
cTroopVoiceManagerBase::cTroopVoiceManagerBase() {
    mMessage[0] = 0;
    mMessage[1] = 0;
    mMessage[2] = 0;
    mMessage[3] = 0;
    mMessage[4] = 0;
    mMessage[5] = 0;
    mMessage[6] = 0;
    mMessage[7] = 0;
    mMessage[8] = 0;
    mMessage[9] = 0;
    mMessage[10] = 0;
    mMessage[11] = 0;
    mMessage[12] = 0;
    mMessage[13] = 0;
    mMessage[14] = 0;
    mMessage[15] = 0;
    mMessage[16] = 0;
    mMessage[17] = 0;
    mMessage[18] = 0;
    mMessage[19] = 0;
    mMessage[20] = 0;
    mMessage[21] = 0;
    mMessage[22] = 0;
    mMessage[23] = 0;
    mMessage[24] = 0;
    mMessage[25] = 0;
    mMessage[26] = 0;
    mMessage[27] = 0;
    mMessage[28] = 0;
    mMessage[29] = 0;
    mMessage[30] = 0;
    mMessage[31] = 0;
    mMessage[32] = 0;
    mMessage[33] = 0;
    mMessage[34] = 0;
    mMessage[35] = 0;
    mMessage[36] = 0;
    mMessage[37] = 0;
    mMessage[38] = 0;
    mMessage[39] = 0;
    mMessage[40] = 0;
    mMessage[41] = 0;
    mMessage[42] = 0;
    mMessage[43] = 0;
    mMessage[44] = 0;
    mMessage[45] = 0;
    mMessage[46] = 0;
}

// the message of id, 0 above the last one
extern "C" cTroopVoiceMessageBase* troopVoiceManagerGetMessage(cTroopVoiceManagerBase* manager, int id) {
    if (id < 47) {
        return manager->mMessage[id];
    }
    return 0;
}

cTroopVoiceManagerBase::~cTroopVoiceManagerBase() {
}

// ---- the static initialiser: the class's statics and its 37 registered messages ----
// (the other ten message slots are not registered: ids 1, 5, 6, 13, 18, 19 and 27-30)
REFLECT_STATICS(cTroopVoiceManagerBase, cBase, cTroopVoiceManagerBase::create, cTypeLink(0))

// one registered message: its slot by id in mMessage
#define VOICE_MESSAGE(Name, Id)                                                                                    static cObjectPropertyDef s_##Name("cTroopVoiceMessageBase", #Name, cTroopVoiceManagerBase::registerProperty,                                        offsetof(cTroopVoiceManagerBase, mMessage[Id]), 1, 4)

REFLECT_REGISTRAR(cTroopVoiceManagerBaseRegistrar, sTroopVoiceManagerBaseRegistrar)

inline cTroopVoiceManagerBaseRegistrar::cTroopVoiceManagerBaseRegistrar() {
    VOICE_MESSAGE(mUnitCalled, 0);
    VOICE_MESSAGE(mUnitSentToAttack, 2);
    VOICE_MESSAGE(mUnitTakingFire, 3);
    VOICE_MESSAGE(mUnitAttackingNotSent, 4);
    VOICE_MESSAGE(mUnitHit, 7);
    VOICE_MESSAGE(mEnemyKilled, 8);
    VOICE_MESSAGE(mEnemyInfantrySpotted, 9);
    VOICE_MESSAGE(mEnemyArmourSpotted, 10);
    VOICE_MESSAGE(mEnemyAirUnitsSpotted, 11);
    VOICE_MESSAGE(mObjectiveSpotted, 12);
    VOICE_MESSAGE(mUnableToReachSendPoint, 14);
    VOICE_MESSAGE(mCaptureInProgress, 15);
    VOICE_MESSAGE(mFlagCaptured, 16);
    VOICE_MESSAGE(mFlagLost, 17);
    VOICE_MESSAGE(mMovingToCover, 20);
    VOICE_MESSAGE(mControlTransferToSoldier, 21);
    VOICE_MESSAGE(mControlTransferToGroundVehicle, 22);
    VOICE_MESSAGE(mControlTransferToAirVehicle, 23);
    VOICE_MESSAGE(mControlTransferToNavalVehicle, 24);
    VOICE_MESSAGE(mBanter, 25);
    VOICE_MESSAGE(mDrowning, 26);
    VOICE_MESSAGE(mUnitSentToWait, 31);
    VOICE_MESSAGE(mUnitSentToGuard, 32);
    VOICE_MESSAGE(mUnitSentToCapture, 33);
    VOICE_MESSAGE(mUnitSentToHelipad, 34);
    VOICE_MESSAGE(mUnitSentToHardpoint, 35);
    VOICE_MESSAGE(mEnemySubSpotted, 36);
    VOICE_MESSAGE(mEnemyBoatSpotted, 37);
    VOICE_MESSAGE(mEnemyBomberSpotted, 38);
    VOICE_MESSAGE(mEnemyGunshipSpotted, 39);
    VOICE_MESSAGE(mEnemyBazookaVetSpotted, 40);
    VOICE_MESSAGE(mEnemyFlamerVetSpotted, 41);
    VOICE_MESSAGE(mUnitDecidesToHide, 42);
    VOICE_MESSAGE(mUnitDecidesToFlank, 43);
    VOICE_MESSAGE(mUnableToAttack, 44);
    VOICE_MESSAGE(mIneffectiveAgainstTarget, 45);
    VOICE_MESSAGE(mBanterOnGuard, 46);
}
