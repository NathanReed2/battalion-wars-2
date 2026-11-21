// Reflected class.
// Member names are the registered properties.
// Base cBase.
#ifndef GAME_CCAMERABASE_H
#define GAME_CCAMERABASE_H

#include "game/cBase.h"
#include "game/sVector4.h"

class cTypeList;
struct cObjectCreateArgs;

// mCamFlags' bits: the flags type "eCameraFlag"
enum eCameraFlag {
    eCAMFLAG_INTERPOLATEFROMCHOPPERHEIGHTANDSPEED = 0x1,
    eCAMFLAG_INTERPOLATEFOVFROMCHOPPERSPEED = 0x4,
    eCAMFLAG_EXTERNALFOV = 0x8,
    eCAMFLAG_DOLOOKOFFSETY = 0x10,
    eCAMFLAG_ALWAYSFACEFORWARDS = 0x200,
    eCAMFLAG_INTERPOLATELAG = 0x400,
    eCAMFLAG_DOESSHAKE = 0x800,
    eCAMFLAG_INTERPOLATEMOTIONBLUR = 0x1000
};

class cCameraBase : public cBase {
public:
    REFLECT_DECLARE(cCameraBase)                                    // writeProperties

    cCameraBase();
    virtual ~cCameraBase() {}
    virtual void onLevelLoaded();                                          // clamps the field of view, loads the two limit sets

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

  u8 pad_14[4];
  sVector4 mLagFactor;                                 // "Lag data" group
  sVector4 mInitialLagFactor;
  f32 mLagInterpolationTime;
  f32 mMotionBlurInterpTime;
  f32 mTargetTime;
  f32 mRotFreq;                                        // "Angular Shake" group
  f32 mDecayFactor;
  f32 mExpMagnifier;
  f32 mMaxShakeRot;
  f32 mMinShakeRot;
  f32 mFov;                                            // "Field of View" group, radians
  f32 mFovAccel;
  f32 mMinHeightAboveGround;
  u32 mCamFlags;
  u8 mBlurAmount;                                     // motion blur strength
  u8 mCameraKind;                                           // cleared by the constructor, no property
  bool mBlurMode;                                     // setScreenEffect's mode; sets it 0 or 1, no property
  u8 pad_6B[5];
  sVector4 mLimitsA[4];                                // the first limit set
  sVector4 mLimitsB[4];                                // the second; the first row of each is the line cCamera aims along
};

#endif
