// The base of the soldier animation controller. The state functions of
// cTroopAnimationStateMachine run on it once a frame.
#ifndef GAME_CTROOPANIMATIONSTATEMACHINE_H
#define GAME_CTROOPANIMATIONSTATEMACHINE_H

#include "game/gtypes.h"
#include "game/cObjectHeader.h"
#include "game/cAnimChannel.h"
#include "game/sVector4.h"

struct sMatrix;
class cUnit;
class cCharacter;
class cTroopAnimationSet;
class cAnimatedModel;
class cAnimationTriggeredEffectManager;

// One animation of the set: the length of its clip.
class sKeyTimes;                                // the clip's key times (keyTimesAdvanceTime)
struct sAnimClip {
  sKeyTimes* mpKeys;
  u8 pad_04[0x40];
  f32 mLength;
  u8 pad_48[4];
  int mHasLength;
};

struct sAnimSlot {
  sAnimClip* mpClip;
  u8 pad_04[0x10];
};

// The set of animations of a controller.
struct sAnimClipSet {
  u8 pad_00[4];
  sAnimSlot* mpSlots;
  u8 pad_08[4];
  u32 mCount;
};

// The controller's tuning values.
struct sAnimParams {
  u8 pad_000[0x38];
  int mRunStopAnimation;                          // with it, a stopped walk forward may enter state 2 (tickMoving)
  u8 pad_03C[0x9C - 0x3C];
  int mFullForwardFireAnimation;
  u8 pad_0A0[0x154 - 0xA0];
  int mRaiseFlag;                         // state 0x26 plays clip 0x49 only when it is set (animEnterState)
  u8 pad_158[0x18C - 0x158];
  int mTurnHandle;                         // state 0x51 plays clip 0x90 only when it is set (animEnterState)
  int mTurn180;                         // enterState52 is only entered when it is set
  u8 pad_194[0x274 - 0x194];
  f32 mJumpLaunchBlendTime;                         // blend time of states 0xF and 0x13 (animEnterState)
  f32 mJumpLandBlendTime;                         // blend time of state 0x17
  f32 mCombatDiveBlendTime;                         // blend time of states 0x52 and 0x10
  f32 mForwardRollBlendTime;                         // blend time of state 0x11
  f32 mWalkHopBackBlendTime;                         // blend time of state 0x14 at walking speed (animEnterStop)
  f32 mRunHopBackBlendTime;                         // blend time of state 0x14 above it
  f32 mAimBlendInTime;
  f32 mAimBlendOutTime;
  f32 mJumpFallTime;
  f32 mLandWalkTime;                         // scales the clip length of state 0x17 (animSetState)
  f32 mRollWalkTime;                         // scales the clip length of state 0x11
  f32 mWalkHopBackWalkTime;                         // scales the clip length of state 0x14 at walking speed
  f32 mRunHopBackWalkTime;                         // scales the clip length of state 0x14 above walking speed
  f32 mMaxLean;                         // scales the side speed (animSetMoveSpeed)
    u8 pad_2AC[0xC];
  f32 mTurnLimit;                     // |mTurnInput| below it: the unit stands still

    f32 getTurnLimit();
};

class cTroopAnimationStateMachine;

extern "C" int animEnterState(cTroopAnimationStateMachine* animation, int id, f32 blend);   // 0 while a state change is pending or the state is 0, 1 when id is the state, else the switch to the enterStateXX entries

// The handle of one clip of the set (the animation library's object).
struct sAnimEntry {
  u8 pad_00[4];
  u32 mId;
  u8 pad_08[0xC];
};
struct sAnimHandle {
  u8 pad_00[8];
  u32 mCount;
  sAnimEntry* mpEntries;                // animClipPlayInit takes this as the clip's handle
};

// x and z of a vector
struct sVecXZ {
    f32 x;
    f32 z;
};

// The controller's base: the controller's constructor clears the two words and the byte and sets mUpdateRate to 1.
class cAnimationStateMachineBase {
public:
    cAnimationStateMachineBase() : mCurrentState(0), mPreviousState(0), mbStateChanged(0), mUpdateRate(1) {}
    ~cAnimationStateMachineBase();

  u32 mCurrentState;
  u32 mPreviousState;
  u8 mbStateChanged;
  u8 pad_09[3];
  int mUpdateRate;
};

struct sSlotSet;                                    // cAnimatedModel's view of the pose
extern "C" sSlotSet* slotSetInit(sSlotSet* set);   // clears the pose

// The first word of the controller's pose (an sAnimPose whose clip set and items are mpAnimSet and
// mpPoseItems): its constructor clears the whole pose (slotSetInit) between the channels and the blend.
struct sAnimPoseHead {
    sAnimPoseHead() { slotSetInit(reinterpret_cast<sSlotSet*>(this)); }

  u32 mFlags;                            // bit 0: mode 1 (setMode)
};

// Where a clip's key times were last read (animRunClipKeys hands them to keyTimesAdvanceTime).
struct sClipKeyTrack {
  int mId;                              // the clip, -1 for none
  u8 mPending;
  u8 pad_05[3];
  u32 mKeyIndex;
  f32 mClipTime;
  f32 mKeyTime;
};

class cTroopAnimationStateMachine : public cAnimationStateMachineBase {
public:
    cTroopAnimationStateMachine();
    ~cTroopAnimationStateMachine() {}                              // destroys the channels and the blend
    virtual void setup(cUnit* owner, cTroopAnimationSet* animationSet, cAnimatedModel* model) = 0;   // cCharacter::onLevelLoaded passes (this, the type data's animation set, the model)
    virtual int hasBlendClips(int) = 0;                     // whether the animation set has the clip
    virtual int getClipKind(int id) = 0;                  // a table value by animation id; 2: its keys loop (animRunClipKeys)
    virtual void applyTurnPose(f32 angle) = 0;              // turns the head and arm nodes by angle
    virtual void applyHeadingPose(f32 angle) = 0;              // passed mMoveYaw
    virtual void updateHeadingPose() = 0;
    virtual void updateTurnPose();
    virtual void findTransitions(u32 id, int* first, int* count) = 0;   // the transitions from clip id
    virtual f32 clampMoveSpeed(f32 speed);                   // speed, at least mWalkSpeed[mDirection]
    virtual int getMoveAnimation(int);              // the animation of a direction of motion 0..3
    virtual void updateOverlayTimer(f32 dt);              // counts mOverlayTimeLeft down
    virtual void tickMoving();                      // the tick of state 1
    virtual void tickSpecialIdle();
    virtual void tickEmote();
    virtual void applyAimTurn(f32, f32, f32 dt) = 0;      // animUpdate passes mTiltPitch, mTiltRoll

    // the length of animation id's clip, 1 when there is none
    f32 getAnimLength(u32 id) {
        sAnimClipSet* set = mpAnimSet;
        if (id < set->mCount) {
            sAnimClip* clip = set->mpSlots[id].mpClip;
            if (clip) {
                return clip->mHasLength == 0 ? 0.0f : clip->mLength;
            }
        }
        return 1.0f;
    }

    int play(int id, f32 blend) { return animEnterState(this, id, blend); }

    void initChannels();
    void init();
    int getSecondChannelStatus();
    void addRootVelocityY(f32 delta);
    void updateMoveYaw();
    void tick(f32 dt);                              // the tick of mState, then updateOverlayTimer
    void tickBlend9B_9C(f32 dt);
    void tickQueue35_36(f32 dt);
    void tickIdleTurn(f32 dt);
    void tickTurn(f32 dt);
    void tickClip42(f32 dt);
    void tickBlend99(f32 dt);
    void tickBlend97(f32 dt);
    void tickToIdle(f32 dt);
    void tickWalk(f32 dt);
    void tickToAnim16(f32 dt);
    void tickToAnim15(f32 dt);
    void tickToAnimE(f32 dt);
    void tickIdleTurnAlt(f32 dt);
    void tickIdleTurnB(f32 dt);
    void tickIdleTurnC(f32 dt);
    void queueAnim2D2E30();
    void tickMove4A_4B(f32 dt);
    void tickMove13_16(f32 dt);
    void tickQueue0A_0B(f32 dt);
    void setMode(int mode);
    void clearLookAt();
    int getDirectionOfMotion();                     // 0..3 from the two direction components
    void tickState0A(f32 dt);
    void tickMoveA(f32 dt);
    void tickMoveB();
    void tickMoveC(f32 dt);
    void startClip(int id, f32 blend);
    void startClipState(int id, f32 blend, int state);
    void startClipReset(int id, f32 blend, int state);
    void startClipTimed(int id, int state, f32 timer, f32 blend);
    void startAnim10_11();
    void startAnim91();
    void startAnimE();
    void startAnim29();
    void startAnim24();
    void startAnim2F();
    void startAnim25();
    void startAnim2A();
    void startAnim2B();
    void startAnim37();
    void startAnim1D();
    void startAnim43();
    void startAnim44();
    void startAnim49();
    void startAnim90();
    void startAnim2D30();
    void startAnimAB();
    void startAnim4C();
    void startAnim4D();
    void startAnim3D();
    void startAnim3A();
    void startAnim42();
    void startAnim41();
    void setGroundTilt(const sVector4* normal, const sMatrix* matrix);
    void startAnim26();
    void enterWalk();
    void enterState0A();
    void enterState0B();
    void startTimerFromParams();
    void findMaxWeightClips(int* idOther, f32* timeOther, int* idSpecial, f32* timeSpecial);
    void startMove(int direction);
    void restartBlend();
    void setDirection(int direction);
    void updateWalkBlend();
    bool findEntry(sAnimHandle* handle, u32 id, int* index);
    void setOverlay(int value);
    void changeOverlay(int value);
    void finishOverlay();
    void setLookAtPoint(const sVector4* v);
    int getVictoryDanceType();
    void setUseAnimVariants(u32 value);
    void startOnChannel(sAnimChannel* channel, int anim, f32* weight, f32);
    void setTwistTarget(f32 value, const sMatrix* matrix);
    void startTwist();
    bool isSidewaysOrBlended();
    void updateTwist();
    int findNodeId(u8 type);
    void findNodes();
    void initSpeeds();                              // the clips' speeds (getAnimSpeed) into mWalkSpeed .. mMeleeBlockWalkSpeed
    f32 getAnimSpeed(u32 id);                       // how fast animation id's root moves (distance / clip length)
    void enterState1D();
    void enterState20();
    void enterState1F();
    int resolveAnim(int);                           // the clip the set really has for it
    void setNextAnim1(int);                    // the second channel's queued clip
    void setNextAnim0(int);                    // the first channel's
    void setNextAnim2(int);                    // the third channel's
    void enterState52();
    void enterState11();
    void enterState0E();
    void enterState09();
    void enterState0D();

  sAnimChannel mChannel0;               // three separate members
  sAnimChannel mChannel1;
  sAnimChannel mChannel2;
  int mState;                         // the animation state: 1 walk (with mDirection), 0xA / 0xB / 0x17 ..
  int mPendingState;
  int mOverlayKind;
  int mIdleAnim;                      // the animation the idle states return to
  struct cAnimatedModelBase* mpModel;
  sAnimPoseHead mPose;
  u8 pad_14C[0x1E0 - 0x14C];
  sAnimClipSet* mpAnimSet;
  u8 pad_1E4[4];
  struct sAnimPoseItem* mpPoseItems;  // the pose's items (the pose: sAnimPose::mpItems), by model node
    u8 pad_1EC[4];
  cAnimBlend mBlend;
  u8 mItemList[4];                      // the animation library's item list of the handles
  u32 mHandleCount;
  sAnimHandle** mpHandles;            // by animation id
  u32 mNodeIds[11];                    // the model nodes of joint kinds 0x21 (or 0x22), 0x2B (the root), 0x27, .. (findNodes)
  class cJoint* mpJoints[2];      // the joints of kinds 0x21 (or 0x22) and 0x26
    f32 mWalkSpeed[4];                     // by mDirection: the speed the turn blend starts
    f32 mRunSpeed[4];
    f32 mSwimSpeed;                         // cCharacter::getSwimSpeed returns it
  f32 mSwimLeftSpeed;
  f32 mSwimBackSpeed;                         // cCharacter::getSwimBackSpeed returns it
  f32 mSwimRightSpeed;
  f32 mMeleeBlockWalkSpeed[4];                     // the speeds of clips 0x6C..0x6F (initSpeeds)
  f32 mMeleeEvasionLeftSpeed;
  f32 mMeleeEvasionRightSpeed;
  f32 mChargeSpeed;
  int mMode;
  u8 mbTwistRequested;
  u8 pad_32D[3];
  f32 mOverlayTimeLeft;                         // counted down by updateOverlayTimer
  f32 mTorsoTwist;
  f32 mTwistTarget;
  f32 mTwistCurrent;
  f32 mMoveDirX;
  f32 mMoveDirY;
  f32 mMoveDirZ;
  f32 mMoveDirW;
  f32 mMoveSpeed;
  u32 mSpeedHalvings;                          // the halvings of mpZone since it was set (animSetMoveSpeed)
  f32 mSmoothedTwist;
  int mDirection;                        // getDirectionOfMotion: 0..3
  u8 mbRootMotion;                           // cCharacter::onUpdate tests it
  u8 pad_361[7];
  f32 mRootMoveX;                          // a vector of four floats from here: cCharacter::onUpdate divides it by mCollideType
  f32 mRootMoveY;                          // tested against -0.25
  f32 mRootMoveZ;
  u8 pad_374[4];
  f32 mRootVelX;
  f32 mRootVelY;
  f32 mRootVelZ;
  u8 pad_384[4];
  f32 mTurnPerFrame;                         // the turn per frame: kLeanTurnRate * mLastDetectTime * mCollideType, more in the turn states (animUpdateRootMovement)
  f32 mIdleTime;                      // the time spent idle in state 0xA, cTroopAnimationSet::pickIdle's idle time (tickState0A)
  f32 mTimer;                         // counts down in the tick functions
  f32 mTimerStart;
  f32 mMoveAngle;
  f32 mMoveYaw;
  f32 mLean;
  f32 mLeanTarget;
  f32 mTimeScale;                         // animSetState's blend argument
    f32 mFrameTime;
  u32 mSkippedPoseFrames;                        // frames posed without the full joint pass (animUpdate), 0 after one
  f32 mFullPoseTimeLeft;
  f32 mMoveSign;
    f32 mTurnInput;
  u8 mbDiveRight;
  bool mbResumeCrouch;
  u8 pad_3C2[2];
  int mDeathClip;                         // the clip of state 0x24 (animEnterState)
  f32 mTiltPitch;
    f32 mTiltRoll;
  u8 mbLookAtSet;
  u8 pad_3D1[7];
  sVector4 mLookAtPoint;
  f32 mHeadLook[5];
    f32 mReloadTime;                        // cCharacter::onLevelLoaded copies the weapon type's ReloadTime here
  u8 mbUseAnimVariants;
  u8 pad_401[3];
  sAnimParams* mpParams;
  cCharacter* mpOwner;              // the owner (cTroopAnimationController::setup stores it); its idle context feeds tickState0A
  cAnimationTriggeredEffectManager* mpEffectManager;   // cCharacter::onLevelLoaded copies the type data's mAnimationTriggeredEffectManager
  u8 mbPoolFull;                         // set when the animation freelist ran full
  sClipKeyTrack mKeysOther;            // the clip of the highest weight (findMaxWeightClips' first pair)
  sClipKeyTrack mKeysSpecial;          // its second pair
};

// The pose the controller keeps (its first word is mFlags148).
struct sAnimPoseItem {
  u8 pad_00[0x30];                    // a matrix: x row, then z row (animTurnTwoNodesY turns it about y)
  sVector4 mPosition;
  u8 mbUnrotated;
  u8 pad_41[7];
};
struct sAnimPose {
  u8 pad_00[0x98];
  sAnimClipSet* mpClips;               // cAnimClipEntry::createBlendNode (cBlendNode) reads the clip lengths from it
  u8 pad_9C[4];
    sAnimPoseItem* mpItems;
};

extern "C" {
void animEnterClipStateBlended(cTroopAnimationStateMachine*, int, int, int, int, f32, f32);    // (controller, state, clip, flags, ?, blend, blend out)
void animPoseSetItemVector(sAnimPose*, int, const sVector4*);
void animSetMoveSpeed(cTroopAnimationStateMachine* animation, int forward, f32 speed, f32 side);
void animSetState(cTroopAnimationStateMachine* controller, int id, f32 blend);  // cTroopAnimationStateMachine
void animClipKeyCallback(void* effects, void* model, u32 value);  // the key callback of animRunClipKeys
void animPlayOverlay(cTroopAnimationStateMachine* controller, int value, int anim, f32 blend, f32 weight);
void animRunClipKeys(cTroopAnimationStateMachine* controller);
void animTurnTwoNodesY(cTroopAnimationStateMachine* controller, f32 angle);
void animUpdate(cTroopAnimationStateMachine* animation, f32 time);  // call-only here (cTroopAnimationStateMachine): reads the frame time
void animUpdateRootMovement(cTroopAnimationStateMachine* animation);
}

#endif
