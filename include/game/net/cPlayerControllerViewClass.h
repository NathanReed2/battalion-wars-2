// The player objects of the singleton
// (cPlayerControllers::mpPlayer). Kept apart from cPlayerControllerView.h so that cSceneRenderer can declare the real type of
// the views without the externs of that header.
#ifndef GAME_CPLAYERCONTROLLERVIEWCLASS_H
#define GAME_CPLAYERCONTROLLERVIEWCLASS_H

#include "game/gtypes.h"

struct sHud {
  u8 pad_00[0x48];
  void* mpPanel;                 // score panel; events are posted to it
};

class cNetObject;
class cCamera;
struct sCursorState;
struct cPlayerInput;

class cPlayerControllerView {
public:
  u8 pad_000[8];
  u8 mControls;                   // passed to aimSetFrozen (as sPlayerView::mControls)
  u8 pad_009[0x8C - 9];
  u32 mAimTimerTarget;                     // with mActive set it gives the camera its field of view
  u8 pad_090[0x1E8 - 0x90];
  u8 mbCanUseCursor;
  u8 pad_1E9[0x208 - 0x1E9];
  cPlayerInput* mpScreen;          // the player's screen object (gPlayerViews[i]); the controller watcher reads it when it pauses
  u8 pad_20C[0x2C0 - 0x20C];
  u8 mAxisValueByte;
  u8 pad_2C1[0x4DC - 0x2C1];
    f32 mLookModifierInput;                    // the value of control 60 (as cPlayerInput::mControl60Output)
  u8 pad_4E0[0xF44 - 0x4E0];
    u8 mItemStateBits[0x63];              // indexed by a slot; bit 2 is read
    u8 mMenuSelectState;                     // bit 1: a button is down this frame; the next byte likewise
    u8 mMenuBackState;
    u8 mMenuUpState;                     // bit 0: a button is down this frame
    u8 mMenuDownState;
    u8 mMenuUpAltState;
    u8 mMenuDownAltState;
    u8 pad_FAD[0x16FD - 0xFAD];
    u8 mItemDisabled[0x63];            // indexed like mItemStateBits; a nonzero byte makes the item answer 0
  u8 mbMenuSelectDisabled;                   // nonzero: mMenuSelectState is ignored; the next byte likewise for the next item
  u8 mbMenuBackDisabled;
  u8 mbMenuUpDisabled;                   // nonzero: mMenuUpState is ignored; the next three likewise for the next items
  u8 mbMenuDownDisabled;
  u8 mbMenuUpAltDisabled;
  u8 mbMenuDownAltDisabled;
  u8 pad_1766[0x1782 - 0x1766];
  u8 mbTransitionLockA;                   // set to 1 together with three other flags while a camera transition runs, else 0
  u8 mbTransitionLockB;
  u8 pad_1784[0x178C - 0x1784];
  u32 mFreezeFlags;
  u8 pad_1790[4];
  u32 mControlFlags;                  // set to 1 with mpScreen
  u8 pad_1798[0x17F0 - 0x1798];
  u8 mbLookModifierHeld;                   // as cPlayerController::mbLookModifierHeld: set with control 60 at 0 (the unit aims by the stored angles)
  u8 pad_17F1[0x1860 - 0x17F1];
  f32 mLastTransferTime;                   // the game time (gGameTime) when a camera unfreezes the aim
  u8 pad_1864[0x1888 - 0x1864];
  cCamera* mpCamera;             // the camera that views for this player
  cNetObject* mpLocalUnit;       // the unit the local player controls; its net id is sent
  u8 pad_1890[0x18AC - 0x1890];
    u8 mbNoTransferPoint;                     // sent with the unit id
    u8 pad_18AD[3];
  s32 mLocalSide;              // side of the local player
  s32 mPlayerIndex;            // index into gPlayerViews
  sHud* mpHud;
    sCursorState* mpCursorState;
  u8 pad_18C0[0x19F5 - 0x18C0];
  u8 mActive;                   // cPlayerController::mActive
  u8 pad_19F6[6];
    u32 mRumble;
};

#endif
