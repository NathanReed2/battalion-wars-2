// The mission frame driver: a mode state
// machine (modes 0 to 9) that steps the world, the HUD and the effects, fades the music and turns the cloud layers.
#ifndef GAME_CGAMELOOP_H
#define GAME_CGAMELOOP_H

#include "game/gtypes.h"
#include "game/sSlotChain.h"

// the four values of the settings (30, 300, 30, 300 from the render pass)
struct sTequilaDetailRatios {
  f32 mCylinderLowDetailRatio;
  f32 mCylinderMediumDetailRatio;
  f32 mSphereLowDetailRatio;
  f32 mSphereMediumDetailRatio;
};

// What the render pass hands the layer-culling code
struct sTequilaRenderSettings {
  u8 mEnabled;
  f32 mScale;
  sTequilaDetailRatios mBox;
};

class cGameLoop {
public:
    cGameLoop();
    ~cGameLoop();

  u8 mRunning;             // set while a mode runs; modes 8 and 9 set it
  s32 mMode;               // 3: the mode that selects the 2-viewport layout in cGame; -1: none yet
  s32 mOverride;           // -1: none; the mode to switch to next, e.g. 3 by the controller watcher's pause
  u32 mFrames;             // in the mode
  f32 mCloudAngle[8];      // turns the eight cloud layers by cLevelSettings::mCloudLayerNRotateSpeed
  sSlot mSlots[10];        // cleared by slotChainClearSlots, stepped by slotChainHandOutSteps
    s32 mTickCount;
};

extern "C" {
int gameIsPaused();
}

extern f32 gFrameRate;  // the frame rate
extern f32 gGameTime;  // game time (seconds)

extern "C" {
f32 driverUpdateFrameTime();
int driverRunFrame(cGameLoop* self);
void driverCreatePhysicsScene(cGameLoop* self, u32 bytes);
void driverCreateSingletons(cGameLoop*);
void driverDestroyPhysicsSceneAndEffects(cGameLoop* self);
void driverEnd(cGameLoop* self);
void driverEnterMode(cGameLoop* self, int mode);
void driverFadeVolumes(cGameLoop* self, f32 music, f32 ambience);
void driverLeaveMode(cGameLoop* self, int mode);
void driverResetClock(cGameLoop* self, int apply, int reset);
void driverRunCameraOnlyMode(cGameLoop* self);
void driverRunNormalFrame(cGameLoop* self);
void driverRunNormalMode(cGameLoop* self);  // mode 0
void driverRunPausedFrame(cGameLoop* self);
void driverRunPausingMode(cGameLoop* self);  // mode 4
void driverSetFrameRate(f32 rate);
void driverStart(cGameLoop* self);
void driverStepPhysicsScene(cGameLoop* self);
void driverTurnCloudLayers(cGameLoop* self);
void driverUpdateHudAndCameraFade(cGameLoop* self);
void tequilaSettingsSet(const sTequilaRenderSettings* params);
void streamPlayerStartVolumeFade(f32 volume, f32 seconds);
}

extern f32 gNoPauseTime;  // unpaused time (WaitForNoPause)

#endif
