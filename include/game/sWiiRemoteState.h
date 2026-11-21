// The input state of one Wii Remote controller: the four of the array in cHardwarePad, and the one
// a controller object keeps.
#ifndef GAME_SWIIREMOTESTATE_H
#define GAME_SWIIREMOTESTATE_H

#include "game/gtypes.h"
#include "game/sVector2Pod.h"
#include "game/sVector3.h"

struct sWiiRemoteState {
    sWiiRemoteState();

  u32 mHold;                  // sample hold, or its 0x8000 bit while the controller is paused
  u32 mTrig;                  // trig likewise
  u32 mRelease;                  // release
  u16 mHeldButtons;                  // the controller's pressed buttons (padGetHeldButtons)
  u8 pad_0E[2];
  sVector3 mvAcc;             // sample acc
  sVector3 mvAccChange;             // the first stick: the change of acc
  f32 mfAccValue;                  // sample acc_value
  f32 mfAccSpeed;                  // its length: acc_speed
  u8 mStickRepeat;                   // the stick's repeat counter
  u8 mStickButtons;                   // the stick as direction buttons: 1 left, 2 right, 4 down, 8 up
  u8 pad_32[2];
  f32 mfTiltXY;                  // 0..100 from the tilt of acc
  f32 mfTiltYZ;
  sVector2Pod mPos;             // sample pos .. dist_speed
  sVector2Pod mVec;             // vec
  f32 mfSpeed;                  // speed
  sVector2Pod mHorizon;             // horizon
  sVector2Pod mHoriVec;             // hori_vec
  f32 mfHoriSpeed;                  // hori_speed
  f32 mfDist;                  // dist
  f32 mfDistVec;                  // dist_vec
  f32 mfDistSpeed;                  // dist_speed
  s8 mDpdValid;                   // sample dpd_valid_fg (KPADStatus s8)
  u8 mWpadErr;                   // sample wpad_err
  u8 mDevType;                   // sample dev_type: 1 or 2 is the kind of extension
  s8 mNunchukStickX;                   // Nunchuk stick x
  s8 mNunchukStickY;                   // Nunchuk stick y
  u8 pad_75[3];
  f32 mfNunchukTiltXY;                  // a tilt (0..100 scale), in the controller's copy only
  f32 mfNunchukTiltYZ;
  sVector3 mvNunchukAcc;             // the Nunchuk's acc
  sVector3 mvNunchukAccChange;             // the second stick (the Nunchuk's change of acc)
  f32 mfNunchukAccValue;                  // Nunchuk acc_value
  f32 mfNunchukAccSpeed;                  // its length (Nunchuk acc_speed)
  u8 mNunchukStickRepeat;                   // repeat counter
  u8 mNunchukStickButtons;                   // direction buttons
  u8 mNunchukScaledStickRepeat;                   // repeat counter of the stick read with scaled limits
  u8 mNunchukScaledStickButtons;                   // its direction buttons
  u8 mClassicTriggerL;                   // Classic Controller: left trigger 0..255
  u8 mClassicTriggerR;                   // right trigger
  s8 mClassicStickLX;                   // left stick x, y (signed bytes)
  s8 mClassicStickLY;
  s8 mClassicStickRX;                   // right stick x, y
  s8 mClassicStickRY;
  u8 mbDevType3;                   // dev_type == 3; 1 after construction
  u8 pad_AB;
};

#endif
