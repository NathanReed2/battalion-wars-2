// The capture point list of the HUD: five slots, each shows one capture point.
#ifndef GAME_CHUDCAPTUREPOINTLIST_H
#define GAME_CHUDCAPTUREPOINTLIST_H

#include "game/gtypes.h"
#include "game/net/cHUDComponent.h"
#include "game/net/sVec2.h"
#include "game/sU8Color.h"
#include "game/sGUIState.h"

class cCapturePoint;
class cHUD;
class cHUDVariables;

extern const sVec2 kVec2Zero;

// What a slot shows: the capture point.
struct sHUDCapturePointUnit {
  u8 pad_00[0x90];
  cCapturePoint* mpPoint;
  u8 pad_94[0xA4 - 0x94];
  s32 mHeldByArmy;                          // compared with the army of the HUD's player: the army that held the point
};

// One of the five slots.
struct sHUDCapturePointSlot {
    sHUDCapturePointSlot() {
        reset();
    }

    // the defaults
    void reset() {
        mpUnit = 0;
        mpBuildingSprite = 0;
        mpArmyWidget = 0;
        mActive = 0;
        mTimer14 = 0.0f;
        mColour18.rgba.r = gProbeColour[0];
        mColour18.rgba.g = gProbeColour[1];
        mColour18.rgba.b = gProbeColour[2];
        mColour18.rgba.a = gProbeColour[3];
        mColour1C.rgba.r = gProbeColour[0];
        mColour1C.rgba.g = gProbeColour[1];
        mColour1C.rgba.b = gProbeColour[2];
        mColour1C.rgba.a = gProbeColour[3];
        mTakenMode = -1;
        mPos24 = kVec2Zero;
        mTimer2C = 0.0f;
        mWave30 = 0.0f;
        mbArrived = 0;
        mLimit38 = -1.0f;
        mLimit3C = 1.5f;
        mTimer40 = 0.0f;
        mTimer44 = 0.0f;
        mbFlashing = 0;
        mSoundState = 0;
        mArmy = -1;
        mCaptureProgress = 0.0f;
    }

  sHUDCapturePointUnit* mpUnit;            // what the slot shows; slots are looked up by it
  s32 mpBuildingSprite;
  u32 mpTypeIcon;                           // (installationGetTypeIcon of the unit)
  s32 mpArmyWidget;
  u8 mActive;                          // the first slot with it clear is handed out
  f32 mTimer14;                        // 47E4: grows by the time step up to mLimit38
  sGUIColour mColour18;
  sGUIColour mColour1C;
  s32 mTakenMode;
  sVec2 mPos24;
  f32 mTimer2C;                        // 59D4: falls by the time step to 0
  f32 mWave30;                         // 59D4: 10 * sin of the timer
  u8 mbArrived;
  f32 mLimit38;
  f32 mLimit3C;
  f32 mTimer40;                        // 47E4: like mTimer14, limit mLimit3C
  f32 mTimer44;                        // 47E4: falls by 6 * step while the point has passengers, else grows
  u8 mbFlashing;
  s32 mSoundState;
  f32 mCaptureProgress;
  s32 mArmy;                           // compared with the army of the HUD's player (45A4)
};

class cHUDCapturePointList : public cHUDComponent {
public:
    cHUDCapturePointList(cHUD* hud, cHUDVariables* variables);
    virtual ~cHUDCapturePointList();
    virtual void render();
    virtual void update();

  cHUDVariables* mVariables;
  sHUDCapturePointSlot mSlots[5];
  f32 mFade;                          // 5A44: 0..1, rises while mShown is set
  u8 mShown;
};

#endif
