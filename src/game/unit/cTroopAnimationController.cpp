// The soldier animation controller (cTroopAnimationController): its clip tables, the head and arm turns.
#include "game/cTroopVoiceManagerBase.h"
#include "game/net/event_ids.h"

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
#include "game/cTroopAnimationStateMachine.h"
#include "game/cCharacterMovementController.h"

// absolute value
static inline f32 absf(f32 x) { return __fabsf(x); }

struct sSlotSet;
struct sItemList;
class cAnimClipEntry;
class cAnimBlendEntry;

extern "C" {
void slotSetInitFromPose(sSlotSet* set, u8* source, int arg);
void itemListAllocItems(sItemList* list, u32 count);
void itemListSetItem(sItemList* list, u32 index, u32 value);
cAnimClipEntry* animClipEntryCreate(int animId, u32 flags, u32 count, f32 duration);
cAnimBlendEntry* animBlendEntryCreate(u32 first, u32 second, f32 start, u32 flags, u32 count);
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

static inline sAnimPlayRecord* recordsOf(void* entry) {
    return static_cast<sAnimTrackView*>(entry)->mpRecords;
}

// by clip id, 2 for the clips whose keys loop (getClipKind, read by animRunClipKeys)
static const int sClipKinds[0x92] = {
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 0, 0, 2, 0, 0, 0, 2, 2, 2, 2, 2, 0,
    2, 0, 0, 0, 0, 2, 0, 2, 2, 2, 2, 2, 0, 2, 2, 2, 2, 2, 2, 0, 0, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 0, 0, 0, 0, 0, 2,
    2, 2, 2, 2, 2, 2, 0, 0, 0, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2,
    2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 0, 2, 0,
};

// the transitions between the blended clips: from, to, blend, start, flags (the play records of their entries)
struct sClipTransition {
    u32 mFrom;
    u32 mTo;
    f32 mBlend;
    f32 mStart;
    u32 mFlags;
};
static const sClipTransition sClipTransitions[8] = {
    {0x92, 0x93, 0.2f, 0.0f, 0}, {0x92, 0x94, 0.2f, 0.0f, 0}, {0x93, 0x92, 0.2f, 0.0f, 0}, {0x93, 0x95, 0.2f, 0.0f, 0},
    {0x94, 0x92, 0.2f, 0.0f, 0}, {0x94, 0x95, 0.2f, 0.0f, 0}, {0x95, 0x93, 0.2f, 0.0f, 0}, {0x95, 0x94, 0.2f, 0.0f, 0},
};

// the blended clips 0x92.. (two clips each, animBlendEntryCreate)
struct sClipBlend {
    u32 mFirst;
    u32 mSecond;
    f32 mStart;
    u32 mFlags;
};
static const sClipBlend sClipBlends[15] = {
    {0x00, 0x01, 0.0f, 0x202}, {0x06, 0x08, 0.0f, 0x202}, {0x07, 0x09, 0.0f, 0x202}, {0x04, 0x05, 0.0f, 0x202},
    {0x8E, 0x03, 0.0f, 0x202}, {0x3A, 0x3B, 0.0f, 0x202}, {0x3A, 0x3C, 0.0f, 0x202}, {0x3D, 0x3E, 0.0f, 0x202},
    {0x3D, 0x3F, 0.0f, 0x202}, {0x33, 0x32, 0.0f, 0x202}, {0x33, 0x34, 0.0f, 0x202}, {0x7E, 0x7F, 0.0f, 0x202},
    {0x83, 0x85, 0.0f, 0x202}, {0x84, 0x86, 0.0f, 0x202}, {0x81, 0x82, 0.0f, 0x202},
};

// ---- cTroopAnimationController: the soldier's animation controller ----

// the character's flags, read again at each use
static inline u32 flagsOf(const cCharacter* unit) { return unit->mCharacterFlags; }

cTroopAnimationController::cTroopAnimationController() {
}

int cTroopAnimationController::getClipKind(int id) {
    return sClipKinds[id];
}

// turns node's pose item about z by angle (the item's matrix rows, then its flag cleared)
static inline void turnPoseItemZ(cTroopAnimationStateMachine* controller, u32 node, f32 angle) {
    sAnimPoseItem* item = &controller->mpPoseItems[node];
    register f32 cosine, sine, a;
    a = angle;
    sine = sin(a);
    cosine = cos(a);
    psTurnRowsZLoaded(item, sine, cosine);
    controller->mpPoseItems[node].mbUnrotated = 0;
}

// about x
static inline void turnPoseItemX(cTroopAnimationStateMachine* controller, u32 node, f32 angle) {
    sAnimPoseItem* item = &controller->mpPoseItems[node];
    register f32 cosine, sine, a;
    a = angle;
    sine = sin(a);
    cosine = cos(a);
    psTurnRowsXLoaded(item, sine, cosine);
    controller->mpPoseItems[node].mbUnrotated = 0;
}

// the nodes 2, 5 and 6 turn about z by -angle, 7 and 8 about x by angle
void cTroopAnimationController::applyTurnPose(f32 angle) {
    turnPoseItemZ(this, mNodeIds[2], -angle);
    turnPoseItemZ(this, mNodeIds[5], -angle);
    turnPoseItemZ(this, mNodeIds[6], -angle);
    turnPoseItemX(this, mNodeIds[7], angle);
    turnPoseItemX(this, mNodeIds[8], angle);
}

// turns node's item of the pose about x by angle
extern "C" void animPoseTurnItemX(sAnimPose* pose, u32 node, f32 angle) {
    sAnimPoseItem* item = &pose->mpItems[node];
    psMatrixRotateX(item, angle);
    pose->mpItems[node].mbUnrotated = 0;
}

void cTroopAnimationController::updateHeadingPose() {
    updateMoveYaw();
    if ((u32)mMode < 2) {
        applyHeadingPose(mMoveYaw);
    }
}

// the nodes 2 and 3 turn about x by half of -angle, node 1 about z by angle
void cTroopAnimationController::applyHeadingPose(f32 angle) {
    turnPoseItemX(this, mNodeIds[2], 0.5f * -angle);
    f32 half = 0.5f * -angle;
    turnPoseItemX(this, mNodeIds[3], half);
    turnPoseItemZ(this, mNodeIds[1], angle);
}

// the controller's pose
static inline sAnimPose* poseOf(cTroopAnimationController* controller) {
    return reinterpret_cast<sAnimPose*>(&controller->mPose);
}

// by the blended angles (y by yaw on the side it points to, the arms about x and y)
void cTroopAnimationController::applyAimTurn(f32 pitch, f32 yaw, f32 dt) {
    f32 target;
    if (mState == 1 || mState == 0xA || mState == 0xB || mState == 0xC || mState == 0x17 || mState == 0x1C || mState == 0x1D ||
        mState == 0x10 || mState == 0x52 || mState == 0x11 || mState == 0x12 || mState == 0x14) {
        target = 1.0f;
    } else {
        target = 0.0f;
    }
    f32 cur = mHeadLook[4];
    f32 diff = target - cur;
    mHeadLook[4] = diff * (5.0f * dt) + cur;
    f32 tilt;
    f32 turn = yaw * mHeadLook[4];
    tilt = pitch * mHeadLook[4];
    if (yaw > 0.0f) {
        animPoseTurnItemY(poseOf(this), mNodeIds[5], -turn);
        animPoseTurnItemY(poseOf(this), mNodeIds[9], 2.0f * turn);
        animPoseTurnItemY(poseOf(this), mNodeIds[7], -turn);
    } else {
        animPoseTurnItemY(poseOf(this), mNodeIds[6], turn);
        animPoseTurnItemY(poseOf(this), mNodeIds[10], 2.0f * -turn);
        animPoseTurnItemY(poseOf(this), mNodeIds[8], turn);
    }
    animPoseTurnItemX(poseOf(this), mNodeIds[7], turn);
    animPoseTurnItemX(poseOf(this), mNodeIds[8], turn);
    animPoseTurnItemY(poseOf(this), mNodeIds[7], -tilt);
    animPoseTurnItemY(poseOf(this), mNodeIds[8], -tilt);
}

// turns node's item of the pose about y by angle
extern "C" void animPoseTurnItemY(sAnimPose* pose, u32 node, f32 angle) {
    sAnimPoseItem* item = &pose->mpItems[node];
    psRotateYByAngle(item, angle);
    pose->mpItems[node].mbUnrotated = 0;
}

// the animation library's item list of the entries
static inline sItemList* itemsOf(cTroopAnimationController* controller) {
    return reinterpret_cast<sItemList*>(controller->mItemList);
}

// sets the controller up for a soldier: the model's pose and blend, then the entries of the animation table (the
// 0x92 clips, the 15 blended pairs, the set's context idles) with their transitions; a failed entry stops it (mpHelmetModel)
void cTroopAnimationController::setup(cUnit* owner, cTroopAnimationSet* animationSet, cAnimatedModel* model) {
    mpParams = reinterpret_cast<sAnimParams*>(animationSet);
    mpOwner = static_cast<cCharacter*>(owner);
    slotSetInitFromPose(reinterpret_cast<sSlotSet*>(&mPose),
                        reinterpret_cast<u8*>(animationSet->fillRecordTable(reinterpret_cast<int>(model->mpResource))),
                        gCurrentMemoryFrame);
    model->mpAnim = reinterpret_cast<sModelAnim*>(&mPose);
    mpModel = reinterpret_cast<struct cAnimatedModelBase*>(model);
    u32 idles = animationSet->mContextIdleList ? animationSet->mContextIdleList->mCount : 0;
    itemListAllocItems(itemsOf(this), idles + 0xA1);
    int first;
    u32 count;
    for (u32 id = 0; id < 0x92; id++) {
        findTransitions(id, &first, reinterpret_cast<int*>(&count));
        u32 i;
        cAnimClipEntry* entry = animClipEntryCreate(id, sClipKinds[id], count + 1, getAnimLength(id));
        if (!entry) {
            gActiveLog->print("Animation freelist is full, all items allocated, cannot allocate item");
            mbPoolFull = 1;
            return;
        }
        itemListSetItem(itemsOf(this), id, reinterpret_cast<u32>(entry));
        animClipPlayInit(recordsOf(entry), 0, 0, 0.1f, 0.0f, 1.0f);
        for (i = 0; i < count; i++) {
            animClipPlayInit(&recordsOf(entry)[i + 1], sClipTransitions[i + first].mFlags, sClipTransitions[i + first].mTo,
                             sClipTransitions[i + first].mBlend, sClipTransitions[i + first].mStart, 1.0f);
        }
    }
    for (u32 i = 0; i < 15; i++) {
        u32 id = i + 0x92;
        findTransitions(id, &first, reinterpret_cast<int*>(&count));
        const sClipBlend& blend = sClipBlends[i];
        u32 j;
        cAnimBlendEntry* entry = animBlendEntryCreate(blend.mFirst, blend.mSecond, blend.mStart, blend.mFlags, count + 1);
        if (!entry) {
            gActiveLog->print("Animation freelist is full, all items allocated, cannot allocate item");
            mbPoolFull = 1;
            return;
        }
        itemListSetItem(itemsOf(this), id, reinterpret_cast<u32>(entry));
        animClipPlayInit(recordsOf(entry), 0, 0, 0.1f, 0.0f, 1.0f);
        for (j = 0; j < count; j++) {
            animClipPlayInit(&recordsOf(entry)[j + 1], sClipTransitions[j + first].mFlags, sClipTransitions[j + first].mTo,
                             sClipTransitions[j + first].mBlend, sClipTransitions[j + first].mStart, 1.0f);
        }
    }
    if (idles) {
        animationSet->mContextIdleList->mFirstIndex = 0xA1;
        for (u32 i = 0; i < idles; i++) {
            cAnimClipEntry* entry = animClipEntryCreate(i + 0x92, 2, 1, getAnimLength(i + 0x92));
            if (!entry) {
                gActiveLog->print("Animation freelist is full, all items allocated, cannot allocate item");
                mbPoolFull = 1;
                return;
            }
            itemListSetItem(itemsOf(this), i + 0xA1, reinterpret_cast<u32>(entry));
            animClipPlayInit(recordsOf(entry), 0, 0, 0.1f, 0.0f, 1.0f);
        }
    }
    reinterpret_cast<cAnimatedModel*>(mpModel)->mpPose = reinterpret_cast<sModelPose*>(&mBlend);
    mDeathClip = animationSet->pickDeathAnimation() + 0x44;
    init();
}

// whether the set has both clips of blended clip id
int cTroopAnimationController::hasBlendClips(int id) {
    const sClipBlend& blend = sClipBlends[id - 0x92];
    sAnimSlot* slots = mpAnimSet->mpSlots;
    if (slots[blend.mFirst].mpClip == 0) {
        return 0;
    } else {
        return slots[blend.mSecond].mpClip != 0;
    }
}

// the transitions from clip id: the first one's index and how many
void cTroopAnimationController::findTransitions(u32 id, int* first, int* count) {
    *count = 0;
    for (int i = 0; i < 8; i++) {
        if (id == sClipTransitions[i].mFrom) {
            if (*count == 0) {
                *first = i;
            }
            (*count)++;
        }
    }
}

// speed, at least the turn blend's start speed of the direction of motion
f32 cTroopAnimationStateMachine::clampMoveSpeed(f32 speed) {
    f32 least = mWalkSpeed[mDirection];
    f32 diff = speed - least;
    return diff >= 0.0f ? speed : least;
}

