// The type data of the surface vehicles (cGroundVehicleBase, cWaterVehicleBase, cAmphibVehicleBase).
#ifndef GAME_CSURFACEVEHICLEBASE_H
#define GAME_CSURFACEVEHICLEBASE_H

#include "game/cUnitCarrierBase.h"
#include "game/cTypeList.h"

class cNodeHierarchy;
class cTexture;
class sExplodeBase;
class cImpactTableBase;
class cSurfaceVehiclePhysicsBase;
class cSurfaceVehicleSoundBase;
struct sSprite;

// The camera block as a second base without a vtable.
struct sSurfaceVehicleCamera {
    sSurfaceVehicleCamera();
  sVector4Copy mCamPos;
  sVector4Copy mCamPos2;
  sVector4Copy mCamLookPos;
  sVector4Copy mCamLookPos2;
  sVector4Copy mCamCloseUpPos;
  sVector4Copy mMultiplayerCamPos;
  sVector4Copy mMultiplayerCamLookPos;
    // six more positions, each set from gOrigin by the constructor
  sVector4Copy mMeleeCamPos;
  sVector4Copy mMeleeCamLookPos;
  sVector4Copy mMeleeCamCloseUpPos;
  sVector4Copy mPivotOffset;
  sVector4Copy mMeleePivotOffset;
  sVector4Copy mCamFocusOffset;
  f32 mLagFactor;
  f32 mMaximumCameraSpeed;
  f32 mCameraRotateFactor;
  f32 mMeleeCameraTimeout;                                         // the constructor sets 6.0
  f32 mVerticalMovementPitchFactor;
};

class cSurfaceVehicleBase : public cUnitCarrierBase, public sSurfaceVehicleCamera {
public:
    REFLECT_DECLARE(cSurfaceVehicleBase)
    REFLECT_DECLARE_SUPER(cSurfaceVehicleBase)
    static cTypeList sBaseTypes;
    cSurfaceVehicleBase();
    virtual void onLevelLoaded();
    virtual ~cSurfaceVehicleBase() {}
    virtual cSurfaceVehicleSoundBase* getSoundBase() = 0;           // the sound base member; null in Amphib
    virtual cSurfaceVehiclePhysicsBase* getPhysicsBase(int engine) = 0;   // Ground has one per engine, Water and Amphib none

  cNodeHierarchy* mpModel;
  cNodeHierarchy* mpTreadTrackModelLeft;
  cNodeHierarchy* mpTreadTrackModelRight;
  cNodeHierarchy* mpDeadModel;
  f32 mYOffset;
  cTexture* mpScorchTexture;
  cTexture* mpTreadBlurTexture;
  sSprite* mpTreadBlurSprite;                          // onLevelLoaded finds it in the tread model (modelNodeCollectSprite) and gives it mpTreadBlurTexture
  f32 mfTreadBlurSpeedMin;
  f32 mfTreadBlurSpeedMax;
  f32 mfTreadUVSpeedMax;
  u32 mCollideType;
  u32 mCollideWith;
  sExplodeBase* mExplodeType;
  sExplodeBase* mExplodeTypeUnderwater;
  f32 mWpEffectiveRange;
    s8 mbUseRammingCollisionDamage;
    u8 pad_3AD[0x3AE - 0x3AD];
    s16 mCollisionDamage;
  s16 mRammingCollisionDamage;
  u8 pad_3B2[0x3B4 - 0x3B2];
  f32 mfGroundLightFactor;
  f32 mfGroundLightColourSaturation;
    cImpactTableBase* mSoftCollisionImpacts;
  cImpactTableBase* mHardCollisionImpacts;
  f32 mSoftCollisionMinimumSpeed;
  f32 mHardCollisionMinimumSpeed;
    f32 mCollisionImpactFrequency;
  cTequilaEffect* mShockWaveEffect;
  u8 mShockWaveWeapon;
  u8 mFiringAnimWeapon;
  u8 pad_3D6[0x3D8 - 0x3D6];
  f32 WheelRenderOffset[12];
  f32 InterpolatorRenderOffset[10];
  f32 IdlerRenderOffset[4];
};

#endif
