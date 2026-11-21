// Reflected class (cSceneryCluster).
// The type data of a scenery cluster (cSceneryCluster::mBase). The constructor sets every member.
#ifndef GAME_SSCENERYCLUSTERBASE_H
#define GAME_SSCENERYCLUSTERBASE_H

#include "game/cBase.h"
#include "game/cObjectCreateArgs.h"

class cNodeHierarchy;
class cTexture;
class cTypeList;

// ObjFlags
enum {
    SCNCLUSTER_FLAG_EXPENSIVELIGHTING = 0x40,
    SCNCLUSTER_FLAG_RANDOMANGLES = 0x80,
    SCNCLUSTER_FLAG_90DEGREEANGLES = 0x100,
    SCNCLUSTER_FLAG_RANDOMSIZE = 0x400,
    SCNCLUSTER_FLAG_STRAIGHTLINE = 0x800,
    SCNCLUSTER_FLAG_RECTANGLE = 0x1000,
    SCNCLUSTER_FLAG_ALIGNTOTERRAINNORMAL = 0x4000
};

// meAlphaFadeCameraType, meAlphaFadeDistanceType (eSceneryClusterAlphaFade)
enum {
    SCNCLUSTER_ALPHA_FADE_AUTO = 0,
    SCNCLUSTER_ALPHA_FADE_ON = 1,
    SCNCLUSTER_ALPHA_FADE_OFF = 2
};

class sSceneryClusterBase : public cBase {
public:
    REFLECT_DECLARE(sSceneryClusterBase)

    sSceneryClusterBase();
    virtual ~sSceneryClusterBase();
    virtual void onPropertyChanged(const cFxString&, int);  // rebuilds the flag bits of ObjFlags
    virtual void onLevelLoaded();                              // the same, then makes the texture of mShadowTexture

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

    u32 hasCollideTopBit();
    u32 fadesNearCamera();
    void updateFadeFlags();

  cNodeHierarchy* Element[8];
  cNodeHierarchy* DeadElement[8];
  f32 MaxSize;
  f32 MaxLength;
  f32 MinSep;
  f32 MaxSep;
  f32 MinScnComponentSize;
  f32 MaxScnComponentSize;                 // 0.5; turned into the difference to MinScnComponentSize
  u32 CollideType;                         // the top bit is tested
  u32 ObjFlags;                            // rebuilds bits 0x20000 and 0x40000 from the two fade types
  u16 MaxHealth;
  u8 NumOfElement[8];
  u8 MaxUsedTypes;
  u8 mbElementsLoaded;                               // 0 after construction
  u8 mbDeadElementsLoaded;                               // 0 after construction
  u8 mbHonourSpacingOverNumber;
  u8 pad_82[2];
  f32 ScnComponentAngle;
  u32 mSurfaceType;                        // eSurfaceType; 1
  f32 mfGroundLightFactor;
  f32 mfGroundLightColourSaturation;
  u32 mbUseMatrix;
  f32 mfAlphaFadeDistBias;
  f32 mfAlphaFadeDistMax;
  int meAlphaFadeCameraType;               // eSceneryClusterAlphaFade; 1 sets ObjFlags 0x20000, 0 sets it when CollideType's top bit is set
  int meAlphaFadeDistanceType;             // eSceneryClusterAlphaFade; 1 sets ObjFlags 0x40000, 0 sets it when CollideType's top bit is clear
  cTexture* mShadowTexture;
  void* mpShadowSprite;                            // made from mShadowTexture (spriteConstructFromTexture)
  f32 mShadowScaleFactor;
  u32 mShadowPerNode;                      // eBoolean
};

#endif
