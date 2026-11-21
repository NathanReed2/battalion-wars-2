// Reflected class: the type data of the buildings
// (the cUnitBase members it shares are registered again).
#ifndef GAME_CBUILDINGIMPBASE_H
#define GAME_CBUILDINGIMPBASE_H

#include "game/cUnitCarrierBase.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/cTypeList.h"
#include "game/sUnitCamera.h"

class cNodeHierarchy;
class cTexture;
class sExplodeBase;
class cSoundBase;
class cObjectCreateArgs;

class cBuildingImpBase : public cUnitCarrierBase, public sUnitCamera {   // the camera block (sUnitCamera.h)
public:
    REFLECT_DECLARE(cBuildingImpBase)                                   // getClass, getClassName, getProperty, setProperty,
    REFLECT_DECLARE_SUPER(cBuildingImpBase)

    cBuildingImpBase();
    virtual ~cBuildingImpBase() {}
    virtual void onLevelLoaded();

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

    // sUnitCamera (some of its members are not reflected here)
  cNodeHierarchy* mpModel;
  u32 mpDamagedModel;
  cNodeHierarchy* mpDeadModel;
  f32 mYOffset;
  s8 UseAnim;                                             // the property's own name
  u32 mNoBurntColour;                                     // eBoolean
  u32 mShapeFlags;                                            // flags built by onLevelLoaded
  u32 mTouchShapeMask;
  sExplodeBase* mExplodeType;
  u32 mIndestructible;
  u32 mDamageFromVehicleCollisions;
  cTexture* mpScorchTexture;
  f32 mfGroundLightFactor;
  f32 mfGroundLightColourSaturation;
  u8 pad_3A4[4];
  sVector4Copy mAimOffsetPos;
  u32 mbUseAimOffsetPosition;
  f32 mMinGuardRadius;
  cSoundBase* mpConstructionSound;
  cSoundBase* mpAmbientLoop;
  s32 mBuildingIconType;                                  // eBuildingIconType
} __attribute__((aligned(8)));

#endif
