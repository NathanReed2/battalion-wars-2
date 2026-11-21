// The owner of a binding list (the view controls).
#ifndef GAME_CPLAYERINPUT_H
#define GAME_CPLAYERINPUT_H

#include "game/gtypes.h"
#include "game/net/cControlBindingList.h"
#include "game/sRumbleSlot.h"
#include "game/sControlSlot.h"

struct cPlayerInput {
    void update();

  sRumbleSlot mRumble[32];
  u8 mRumbling;
  u8 pad_201[3];
  void* mpHandle;             // 0 when no controller handle
  int mMode;                // the mode
  u8 mControls[1];
  u8 pad_20D[0x464 - 0x20D];
  f32 mControl50Output;                // non-zero sets sAbortScripts
  u8 pad_468[8];
  f32 mControl51Output;
  u8 pad_474[0x4DC - 0x474];
    f32 mControl60Output;                // the value of control 60
  u8 pad_4E0[0x5D8 - 0x4E0];
  f32 mControl81Output;
    u8 pad_5DC[0x7AC - 0x5DC];  // the controls' sControlSlot[141]
    sControlSlot mFreeCameraControls[12];   // controls 120-131: the debug camera's six axes as pairs
  u8 pad_83C[0x8A8 - 0x83C];
  u8 mFilterBytes[6 * 0x88];     // cSmoothingFilter[6] (cSmoothingFilter.h)
    u8 mbDevType3;                  // the handle's state when the view was set up
    u8 pad_BD9[3];
    cControlBindingList* mpBindings;
};

extern cPlayerInput* gPlayerViews[4];
extern void* gPadControlPool;                  // the pool of the player views (cFreelist)

extern "C" void controlFilterApplyBindings(void* screen, void* controls, void* handle, const void* bindings, u32 count);

#endif
