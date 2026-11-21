// Reflected class: the flight model of
// an air vehicle type: speeds, accelerations, tilts, heights, drags, rotor blade speeds and the barrel roll, each a float
// property of one of seven groups; the constructor sets the defaults.
#ifndef GAME_CFLIGHTDATA_H
#define GAME_CFLIGHTDATA_H

#include "game/cEntity.h"

class cTypeList;
struct cObjectCreateArgs;

class cFlightData : public cEntity {
public:
    REFLECT_DECLARE(cFlightData)

    cFlightData();
    virtual void onPropertyChanged(const cFxString& name, int index);   // the accelerations per frame
    virtual void onLevelLoaded();                          // clamps the blade speeds

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

  f32 mLongitudinalAirDrag;
  f32 mLateralAirDrag;
  f32 mZAccln;
  f32 mForwardMaxSpeed;
  f32 mForwardMinSpeed;
  f32 mBackwardMaxSpeed;
  f32 mCruiseSpeed;
  f32 mStrafeAccln;
  f32 mStrafeTopSpeed;
  f32 mVerticalDrag;
  f32 mYAccln;
  f32 mUpTopSpeed;
  f32 mDownTopSpeed;
  f32 mMaxRotnRate;
  f32 mMaxTiltForward;
  f32 mCruiseTiltForward;
  f32 mMaxTiltBackward;
  f32 mCruiseTiltBackward;
  f32 maxTiltSideways;
  f32 mCruiseTiltSideways;
  f32 mBankFactor;
  f32 mTiltSpeedFactor;
  f32 mMaxAimingTilt;
  f32 mfMaxPlayerAimingTilt;
  u8 pad_74[0x78 - 0x74];
  f32 mMinHAG;
  f32 mCruiseHAG;
  f32 mMaxHAG;
  f32 mMinHAT;
  f32 mMaxHAT;
  f32 mMinBladeSpeed;
  f32 mMaxBladeSpeed;
  f32 mWindupAccln;
  f32 mLookAhead;
  f32 mLandingHAG;
  u8 pad_A0[0xA4 - 0xA0];
  f32 mBarrelRollDuration;
  f32 mBarrelRollInterval;
  f32 mBarrelRollSideSlip;
  f32 mBarrelRollRadius;
  f32 mBarrelRollInputModifier;
};

#endif
