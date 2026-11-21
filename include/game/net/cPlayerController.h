// cPlayerController: the local player's controller
#ifndef GAME_CPLAYERCONTROLLER_H
#define GAME_CPLAYERCONTROLLER_H

#include "game/gtypes.h"
#include "game/net/cOrderUnit.h"
#include "game/net/cHUDUnitSelector.h"
#include "game/net/sVec2.h"
#include "game/sControllerItemState.h"
#include "game/sAllocHeader.h"
#include "game/sAngleFollower.h"
#include "game/sVector4.h"
#include "game/cRevConScrollRegionBase.h"
#include "game/cObjectId.h"
#include "game/cMemTag.h"
#include "game/cPlayerAim.h"
#include "game/eArmy.h"

extern cMemTag gResourceTag;

class cPlayerController;
struct cPlayerInput;
class cUnitGroupSelector;
class cHUD;
struct sCursorState;
struct sSprite;
struct sVoice;

// The controller's view object (the world object the player views the scene from; the placement of a world object
// is right, up, forward, position as cOrderUnit has it).
struct sControllerCameraView {
  u8 pad_000[0x50];
  sVector4 mForward;                // read the forward vector; aims by its x and z
  u8 pad_060[0x2B0 - 0x60];
  u16 mFlags2B0;                  // bit 3 keeps the co-op marker items off (the camera's flags)
  u8 pad_2B2[0xF50 - 0x2B2];
    f32 mCameraSlide;                    // compared with 0.501
    u8 pad_F54[0xF70 - 0xF54];
    f32 mTransitionDuration;                    // the air vehicle takes the player's inputs while mTransitionTime is above it
    f32 mTransitionTime;
};

// A controller pointer.
struct sUnitCommander {
    sUnitCommander();
    ~sUnitCommander();
  cPlayerController* mpController;
};

extern "C" sUnitCommander* __dt__14sUnitCommanderFv(sUnitCommander* self, int deleteFlag);    // the destructor with its delete flag
// The part of the controller that decides what the player can interact with.
struct sInteraction {
    sInteraction();
    ~sInteraction();
  cPlayerController* mpController;
  u32 mPendingOrder;
  u8 mbBoardMode;
  u8 pad_09[3];
  u32 mPendingTarget;
  u8 pad_10[4];
  u32 mbHostileDecal;
  u8 mbCanUseCursor;                           // interactionUpdateCanUseCursor: the player view has a controller handle that padIsDevType3 rejects
  u8 pad_19[3];
  s32 mTargetId;
  f32 mHoldTimer;
  f32 mRepeatTimer;
  u8 mbHoldPending;
  u8 mbRepeatPending;
  u8 mbEnabled;                           // enabled (interactionSendSelectedToTarget, interactionSendUnitToTarget)
  u8 pad_2B;
  cOrderUnit* mpSelected;                // the cursor's selected unit
};

// The controller's view of the cursor state.
struct sCursorState {
  u8 pad_000[0x274];
  u8 mbBuilt;
  u8 pad_275[7];
  s32 mCount;                   // low byte: cUnitGroupSelector::mCount
  u8 pad_280[4];
  s32 mPageCount;
  u8 pad_288[4];
  void* mpSelected;
  u8 pad_290[4];
  cHUDUnitSelector* mpUnitSelector;
};

extern "C" void interactionSetController(sInteraction* self, cPlayerController* controller);
extern "C" void interactionReset(sInteraction* self);
extern "C" void controllerPortSetController(sUnitCommander* self, cPlayerController* controller);
extern "C" int interactionCanTargetUnit(sInteraction* self, cOrderUnit* target, int flag);
extern "C" int armyIsHostile(int army, int other);
extern "C" bool armiesAreAllied(int army, int other);

// a control of the controller: copies the screen's sControlSlot in and back each update
struct sControllerAxis {
  f32 mValue;
  u8 mFlags;
  u8 pad_05[3];
  f32 mHoldTime;
};

#include "game/net/cPlayerControllerBase.h"            // the controller's base, defined here for every other includer

struct cObjectIdRef;
class cOrderUnit;
struct sScriptPlayerController;
struct sVector4;

struct sVec2;

// The controller pointer,
// through which the functions below reach the controller's HUD
struct sHUDFeedback {
    sHUDFeedback();
    ~sHUDFeedback();
  cPlayerController* mpController;
};

extern "C" {
int hudPlayEventSound(sHUDFeedback* self, int event);
void hudSetReticuleHidden(sHUDFeedback* self, int hidden);
void hudSetReticuleLocked(sHUDFeedback* self, cOrderUnit* target);
void hudSetReticuleTarget(sHUDFeedback* self, cOrderUnit* target, s32 distance);
void hudSetReticuleLockTarget(sHUDFeedback* self, cOrderUnit* target, s32 distance);
void hudSetReticuleStateOverride(sHUDFeedback* self, int flag);
}

// The controller, the
// five inputs of the player's air vehicle and the ramp mClimbRamp (1.0 after a reset)
struct sAirVehicleInput {
    sAirVehicleInput();
    ~sAirVehicleInput();
    void init(cPlayerController* controller);           // stores it, then resets
    void reset();
    void update();                                  // the inputs of the player's air vehicle
  cPlayerController* mpController;
  f32 mPitch;
  f32 mTurn;
  f32 mForward;
  f32 mClimb;
  f32 mStrafe;
  f32 mClimbRamp;
};

// The look-area values copied out of a cRevConScrollRegionBase
struct sLookArea {
  f32 mUpperTop;
  f32 mUpperBottom;
  f32 mUpperLeft;
  f32 mUpperRight;
  f32 mLowerLeft;
  f32 mLowerRight;
  f32 mLowerTop;
  f32 mLowerBottom;
};

// The controller items' arrays (141 items: the states and the disabled flags; script_calls.h) and
// the axes (138)
#define CONTROLLER_ITEM_COUNT 141
#define CONTROLLER_AXIS_COUNT 138

// the aim part, the interaction,
// the part whose first word is the controller, the port
class cPlayerController : public cPlayerControllerBase, public cPlayerAim, public sInteraction, public sHUDFeedback,
                     public sUnitCommander {
public:
    eArmy getArmy() const { return (eArmy)mArmy; }
    cOrderUnit* getOwnUnit() const { return mpOwnUnit; }
    cPlayerController(int player);
    virtual ~cPlayerController();
    static void* operator new(unsigned long size) {     // the block marked constructed
        void* block = heapAllocWithHeader(gResourceTag.mValue, size, 0);
        ((sAllocHeader*)block)[-1].mConstructed = 1;
        return block;
    }

    // the base parts
    cPlayerAim* aim() {
        return &static_cast<cPlayerAim&>(*this);
    }
    sInteraction& interaction() {
        return *this;
    }
    sHUDFeedback& self200() {
        return *this;
    }
    sUnitCommander& port() {
        return *this;
    }

  cPlayerInput* mpScreen;            // the player's screen object; reads its control 60
    union {
  sControllerAxis mAxes[CONTROLLER_ITEM_COUNT];   // the float first; the screen's 141 controls
        struct {
  u8 pad_020C[0x2E4 - 0x20C];
  f32 mInputUp;           // input pairs: a value counts as 0 while its disabled flag byte
  u8 pad_02E8[0x2F0 - 0x2E8];    // is set; the forward and sideways inputs are the differences of two pairs
  f32 mInputDown;
  u8 pad_02F4[0x2FC - 0x2F4];
            f32 mInputTurnLeft;           // the turn input is the difference of this pair
  u8 pad_0300[0x308 - 0x300];
  f32 mInputTurnRight;
  u8 pad_030C[0x314 - 0x30C];
  f32 mInputLeft;
  u8 pad_0318[0x320 - 0x318];
  f32 mInputRight;
        };
    };
  sControllerAxis mSavedAxes[CONTROLLER_ITEM_COUNT];  // keeps the inputs it remaps
    union {
  sControllerItemState mItemStates[CONTROLLER_ITEM_COUNT];
  u8 mItemStateBits[CONTROLLER_ITEM_COUNT];  // the same states as whole bytes (controllerReset clears them)
        struct {
  u8 pad_0F44[0xF5E - 0xF44];
  sControllerItemState mItem1A;      // item 0x1A
  u8 pad_0F5F[0xF71 - 0xF5F];
  sControllerItemState mItem2D;      // the states of the controller items 0x2D and 0x2E
  sControllerItemState mItem2E;
  u8 pad_0F73[0xF76 - 0xF73];
  sControllerItemState mItem32;      // item 0x32
  u8 pad_0F77[0xF79 - 0xF77];
  sControllerItemState mItem35;      // items 0x35 and 0x36
  sControllerItemState mItem36;
        };
    };
    u8 pad_0FD1[3];
    f32 mItemDoublePressTimer[CONTROLLER_ITEM_COUNT];
    union {
  f32 mItemHeldTime[CONTROLLER_ITEM_COUNT];
        struct {
  u8 pad_1208[0x12BC - 0x1208];
            f32 mItem2DHeldTime;
        };
    };
  f32 mItemLastHeldTime[CONTROLLER_ITEM_COUNT];
  u8 mbItemEverPressed[CONTROLLER_ITEM_COUNT];
    union {
        u8 mItemDisabled[CONTROLLER_ITEM_COUNT];  // EnableControllerItem's flags (script_calls.h)
        struct {
            u8 mAxisDisabled[0x12];         // a nonzero byte reads the matching axis as 0
  u8 mbUpDisabled;
  u8 mbDownDisabled;
  u8 mbTurnLeftDisabled;
  u8 mbTurnRightDisabled;
  u8 mbLeftDisabled;
  u8 mbRightDisabled;
  u8 pad_1715[0x1728 - 0x1715];
  u8 mItemDisabled2B;
  u8 pad_1729;
  u8 mItemDisabled2D;        // item 0x2D
  u8 mItemDisabled2E;        // item 0x2E
  u8 pad_172C[0x172F - 0x172C];
  u8 mItemDisabled32;        // item 0x32
  u8 pad_1730[0x1732 - 0x1730];
  u8 mItemDisabled35;        // item 0x35
  u8 mItemDisabled36;        // item 0x36
        };
    };
  u8 pad_178A[2];
  u32 mFlags178C;                    // bit 0 frozen (script_calls.h)
  u8 mbSideDodgeReady;                       // cleared when the side input starts a roll
  u8 pad_1791[3];
  u32 mControlFlags;
  u8 mbItem2DDoublePressed;
  u8 pad_1799[3];
  f32 mCommandRepeatTimer;
  f32 mTargetCommandRepeatTimer;
  f32 mCursorCommandTimer;
  u8 pad_17A8[4];
    f32 mCameraSlide;                    // the camera slide blended toward mCameraSlideTarget
  u8 mbTransferred;
  u8 mbSuppressFire;
  u8 pad_17B2[6];
  sVector4 mAimPosition;                 // a copy is handed to cPadControlOrder::updateWeapons
  u8 pad_17C8[0x17CC - 0x17C8];
    f32 mAimRangeScale;
  u8 pad_17D0;
  u8 mbBallisticWeapon;
  u8 mbTargetInReach;                       // the reticule's pulse and lock indicator
  u8 mbLookModifierOnly;                       // picks the reticule state
  u8 mbAimLocked;
  u8 pad_17D5[3];
  s32 mAimLockMode;
    u8 mbAimUnlockRequested;
    u8 pad_17DD[3];
  f32 mTargetLostTime;
  u32 mAxisCapState;
  f32 mAxisCapLimit;                    // the ramp that caps eight inputs while mAxisCapState is 2
    f32 mTurnRamp;
  u8 mbLookModifierHeld;                      // with control 60 at 0, the unit aims by the stored angles
  u8 mbLookModifierPressed;
  u8 mbForceLookModifier;
  u8 pad_17F3;
  u32 mHeldStickState;
  f32 mHeldStickX;                    // the two inputs it ramps down while mHeldStickState is 2
    f32 mHeldStickY;
  f32 mHeldStickStepX;                    // their steps per update
  f32 mHeldStickStepY;
  sAngleFollower mTurnFollower;
  sAngleFollower mPitchFollower;
  u32 mAutoLevelState;                      // compared with 2
  sAngleFollower mLevelPitchFollower;
  u32 mAutoLevelDelay;
  s32 mTransferMode;                      // the mode of the take-over message (cControlTransferMessage::mMode)
  s32 mTransferFrame;                      // gGameFrame at the transfer; playerGetTransferred hands it out
  cOrderUnit* mpTransferPoint;               // the respawn point unitFindNearestTransferable found
  f32 mTransferDelay;
  s32 mTransferState;                      // tryTransferPlayer returns false while it is set
  f32 mLastTransferTime;
  f32 mInvulnerableUntil;
  u32 mTransferUnitId;
  u32 mTransferSeat;
  u8 pad_1870[0x1878 - 0x1870];
  sSprite* mpSprite1878;               // the sprite of HUD widget 0x99
  u8 mOwnsSprite1878;                  // set when the controller made it: destroys it
  u8 pad_187D[3];
  sSprite* mpSprite1880;               // the sprite of HUD widget 0x9C
  u8 mOwnsSprite1880;
  u8 pad_1885[3];
  sControllerCameraView* mpCamera;
  cOrderUnit* mpOwnUnit;
  sAirVehicleInput mAirVehicleInput;
    u8 mbNoTransferPoint;
    u8 pad_18AD[3];
  s32 mArmy;                        // the army of the player
  s32 mPlayerIndex;                  // the player's HUD index
  cHUD* mpHUD;
    sCursorState* mpCursorState;       // the cUnitGroupSelector reset() makes (cUnitGroupSelector.h)
  u8 mToggleSaved;                   // the cursor target's flag as item 0x2E toggled it
  u8 mToggleHeld;                    // item 0x2E toggled it and is still held
  bool mIgnoreScript;                // SetIgnoreScript (script_calls.h)
  u8 pad_18C3;
  f32 mOutOfBoundsTime;                    // the time the out-of-bounds message was last shown
  s32 mOutOfBoundsState;
    cOrderUnit* mpReturnUnit;               // the unit it walks back into the mission area
  f32 mReturnStep;                      // the step, in model radii
  f32 mBoundarySearchMargin;                      // the margin of the boundary search, grown by 0.25 while none is found
  f32 mMissileWarningTime;                      // the time of the last missile warning
    f32 mIncomingDistanceSq;           // the squared distance of mIncoming
    union {
  s32 mIncomingId;
  cObjectId mIncoming;           // the nearest missile at the player's unit (gNoObject when none)
    };
  cRevConScrollRegionBase mLookArea18E4;
  cRevConScrollRegionBase mLookArea1918;
  cRevConScrollRegionBase mLookArea194C;
  cRevConScrollRegionBase mLookArea1980;
    union {
  sLookArea mLookArea19B4;        // the item gate's look area
        struct {
  f32 mGateUpperTop;
  f32 mGateUpperBottom;
            f32 mGateUpperLeft;
  f32 mGateUpperRight;
  f32 mGateLowerLeft;
  f32 mGateLowerRight;
            f32 mGateLowerTop;
  f32 mGateLowerBottom;
        };
    };
  sLookArea mLookArea;               // the values in use
  u8 mbSelectionActive;
  u8 mActive;
  u8 pad_19F6[2];
  u32 mLookIdleTime;
    u32 mRumble;                       // from the save data's options
  u8 mbRumbleOn;
  u8 pad_1A01[3];
  f32 mTransferHoldTime;
  u8 mbTransferHoldPassed;
  u8 pad_1A09[3];
  sVoice* mpVoice1A0C;               // silences it when items 0x2B / 0x2C are let go
  f32 mVoiceVolume;
  f32 mVoiceTime;
  u8 mbVoicePlaying;
  u8 pad_1A19[3];
  f32 mCameraSlideTarget;
  f32 mBoardPressTime;                      // the game time at construction
  sVec2 mLastPointer;
  u8 pad_1A2C[4];
  s64 mPointerInAreaTime;                      // OSGetTime at reset
  s64 mPointerMoveTime;
  s64 mPointerFrozenTime;
};

extern "C" void controllerReset(cPlayerController* self);
extern "C" void controllerInitWidgetSprites(cPlayerController* self);
extern "C" void controllerResetForMission(cPlayerController* self);
extern "C" void controllerFreeWidgetSprites(cPlayerController* self);
extern "C" int controllerUpdateFreeLookAndRespawn(cPlayerController* self);
extern "C" void lookAreaFromRegion(sLookArea* area, const cRevConScrollRegionBase* region);

extern "C" {
bool controllerHasBoardDelayElapsed(cPlayerController* self);
int controllerWantsAimedTransfer(cPlayerController* self);
int controllerWantsCursorTransfer(cPlayerController* self);
sAirVehicleInput* controllerGetAirVehicleInput(cPlayerController* self);  // cPlayerController
void controllerDisableHoldItems(cPlayerController* self);
void controllerMarkBoardButtonPress(cPlayerController* self);
void controllerRampTurnInput(cPlayerController* self, f32* value, int a, f32 rate, f32 limit, f32 angle);  // cPlayerController
void controllerResetForNewUnit(cPlayerController* self);
void controllerResetTransferTimers(cPlayerController* self);
void controllerScalePitchStep(cPlayerController* self, f32* value, int a, int b, int c, f32 rate, f32 limit, f32 angle);  // cPlayerController: the aim input through the controller ramp
f32 controllerGetPointerAlpha(cPlayerController* self);
sVec2 controllerGetPointer(cPlayerController* self);
void controllerAttachHUD(cPlayerController* self, cHUD* hud);
bool controllerHoldTimerPassed(cPlayerController* self);
cObjectIdRef playerGetCommandedUnitId(sScriptPlayerController* player);
f32 lookAreaEase(cPlayerController* self, f32 x, f32 a, f32 b);
f32 pitchToOffset(f32 angle, const sVector4* offset);
f32 turnToOffset(f32 angle, const sVector4* offset);
int controllerCanAutoLevel(cPlayerController* self);
int controllerGetAimPoint(cPlayerController* self, sVector4* point, int flag);
int controllerIsAimPointOffScreen(cPlayerController* self, cOrderUnit* target);
int controllerIsItemUsable(cPlayerController* self, int item);
int controllerIsTargetLost(cPlayerController* self, cOrderUnit* target);
void controllerAimPitchFromCamera(cPlayerController* self, f32* value, f32 limit, f32 angle);
void controllerApplyAxisSwapOptions(cPlayerController* self);
void controllerAutoLevelPitch(cPlayerController* self, f32* value, int a, f32 angle);
void controllerCheckInteractionReach(cPlayerController* self);
void controllerClearIncomingMissile(cPlayerController* self);
void controllerClearItem(cPlayerController* self, int item);
void controllerEnableHoldItems(cPlayerController* self);
void controllerHandleSelectItem(cPlayerController* self);
void controllerItemDoublePress(cPlayerController* self, int item);
void controllerLockAim(cPlayerController* self);
void controllerReadLookModifier(cPlayerController* self);
void controllerReleaseUnusableInteraction(cPlayerController* self);
void controllerRequestAimUnlock(cPlayerController* self);
void controllerSaveLookAxes(cPlayerController* self);
void controllerSendCursorCommands(cPlayerController* self);
void controllerShapeStickPair(cPlayerController* self, int a, int b, int c, int d);
void controllerSilenceVoiceOnTransferRelease(cPlayerController* self);
void controllerSwapAxes(cPlayerController* self, int first, int second);
void controllerToggleCursorTargetFlag(cPlayerController* self);
void controllerTurnToAimPoint(cPlayerController* self, f32* value, f32 limit, f32 angle);
void controllerUnlockAim(cPlayerController* self);
void controllerUpdateAimLocked(cPlayerController* self);
void controllerUpdateAimUnlocked(cPlayerController* self);
void controllerUpdateAirVehicleInput(cPlayerController* self);
void controllerUpdateAxisCap(cPlayerController* self);
void controllerUpdateCallDoublePress(cPlayerController* self, int item);
void controllerUpdateCameraSlide(cPlayerController* self);
void controllerUpdateCoopMarker(cPlayerController* self);
void controllerUpdateCursorCommandTimer(cPlayerController* self);
void controllerUpdateHeldStick(cPlayerController* self);
void controllerUpdateHoldTimer(cPlayerController* self);
void controllerUpdateItem(cPlayerController* self, int item);
void controllerUpdateItemStates(cPlayerController* self);
void controllerUpdateItemsInPlay(cPlayerController* self);
void controllerUpdateItemsPaused(cPlayerController* self);
void controllerUpdateLook(cPlayerController* self);
void controllerUpdateLookArea(cPlayerController* self);
void controllerUpdateLookAxes(cPlayerController* self);
void controllerUpdateOutOfBounds(cPlayerController* self);
void controllerWarnIncomingMissile(cPlayerController* self);
void controllerUpdateExtraInput(cPlayerController* self);
void controllerPlaySelectSounds(cPlayerController* self);
void controllerUpdateAim(cPlayerController* self);
void controllerUpdateAimFlash(cPlayerController* self);
void controllerUpdateCursorCommands(cPlayerController* self);
void controllerPreUpdate(cPlayerController* self);
void controllerClearTransfer(cPlayerController* self);
}

#endif
