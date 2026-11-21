// The HUD's reticule component: it
// projects the player's aim point and the locked target to the screen, draws the reticule state the HUD variables give
// for its mode (cHUDVariables::m_ReticuleStateData), the weapon power bars, the lock indicator and a trail of the
// last 30 aim positions. The game state hands the drawing to one of four state objects.
#ifndef GAME_CHUDRETICULE_H
#define GAME_CHUDRETICULE_H

#include "game/gtypes.h"
#include "game/net/cHUDComponent.h"
#include "game/cEntity.h"
#include "game/net/sVec2.h"
#include "game/sU8Color.h"

class cHUD;
class cOrderUnit;
class cHUDReticule;
class cSprite;
class cPlayerController;
class cWeapon;
class cAdvancedWeapon;
struct sVector4;

// A power bar of the reticule
struct sReticuleBar {
    sReticuleBar();                                 // empty

  cHUD* mpHUD;
  sVec2 mPos;                           // where the bar was drawn last
  u8 mbCharging;                           // the power bar sets it, clears it while the weapon powers down; the ammunition bar clears it
  u8 pad_D[3];
};

// The entity the reticule keeps
class cReticuleEntity : public cEntity {
public:
    cReticuleEntity() : mTargetId(0), mTargetKind(0) {}

  s32 mTargetId;
  s32 mTargetKind;
};

// What the game state draws the reticule with: the four state objects of
// cControllerStateSets's state tables
class cReticuleDrawer {
public:
    virtual void draw(cHUDReticule* reticule) = 0;
    virtual void drawBaseReticule(cHUDReticule* reticule) = 0;
};

class cHUDReticule : public cHUDComponent {
public:
    cHUDReticule(cHUD* hud);
    virtual ~cHUDReticule();
    virtual void render();
    virtual void update();

    void setTarget(cOrderUnit* target, s32 value);   // a new target restarts the 210-frame timer
    void setLockTarget(cOrderUnit* target, s32 value);   // projects the target's aim point at once
    void drawState(cSprite* sprite);                // by the blend mode of the reticule state
    void updateAimPosition();
    void drawLine();
    void smoothProject(f32 rate, const sVector4* point, int smooth, sVec2* pos, sVec2* prev);
    void resetPositions();
    void placeSprite(cSprite* sprite, const sVec2* pos, const sVec2* scale);
    void placeStateSprites(int state, const sVec2* pos, const sVec2* scale);   // both sprites of the state
    void setHidden(int hidden);                     // mode 3 (render draws nothing) or 1
    void drawPowerBars();
    void drawAdvancedPowerBar(cAdvancedWeapon* weapon);
    void drawAlternatePowerBar(cAdvancedWeapon* weapon);
    void drawAmmoBar(cWeapon* weapon);
    void drawTrail();
    void drawFull();
    void updateSpin();
    inline void spinSprite(cSprite* sprite);       // the sprite turned by mSpin
    void updateLockScale();
    void drawLock();
    void drawLockIndicator(cOrderUnit* target, sVec2 pos);
    void drawSimple();
    void drawTargetMarker();
    cOrderUnit* getAimedTarget();                        // the lock target when the aim is within reach of it
    void flash();                                   // the next pulse starts from 2

  sReticuleBar mPowerBar;             // the advanced weapons' power (drawPowerBars)
  sReticuleBar mAmmoBar;              // the other weapons' ammunition or reload
  u8 pad_050[4];
  f32 mAimDistance;                  // the aim point is this far along the view of the own unit (update)
  f32 mAimHeight;
  sVec2 mScale;
  sVec2 mRotation;                    // (sin, cos) of 0
  f32 mRotationAngle;
  cReticuleEntity mEntity;
  s32 mMode;                          // 1; 3 hides the reticule (setVisible)
  u8 mbTargetFlags[4];
  u8 mFlash;                          // flash()
  u8 pad_095[3];
  f32 mLockTime;
  s32 mFrameCount;
  s32 mTargetTimer;                   // frames
  cOrderUnit* mpTarget;               // its army colour colours the reticule (update)
  s32 mTargetValue;
  sVec2 mAimPos;                      // the aim point on the screen
  sVec2 mAimPrev;
  sU8Color mColour;                   // the army colour of the target, else grey
  cOrderUnit* mpLockTarget;
  s32 mLockValue;
  sVec2 mLockPos;
  sVec2 mLockPrev;
  sU8Color mLockColour;
  u8 mHasLock;
  u8 mbStateOverride;                          // set: reticule state 4 (update); reticuleSetStateOverride sets it
  u8 pad_0DE[2];
  f32 mPulseTime;
  f32 mPulse;
  f32 mSpin;
  sVec2 mTrailScale;
  sVec2 mTrail[30];
  u32 mTrailIndex;                    // the next entry of mTrail (drawTrail)
  cOrderUnit* mpLastLock;
  f32 mLockScale;
  f32 mLockAlpha;
  cPlayerController* mpPlayer;             // the player of the HUD (update)
  s32 mState;                         // the index into m_ReticuleStateData
};

#endif
