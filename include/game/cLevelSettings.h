// Reflected class. The settings of the loaded level;
// gLevelSettings points at the current one.
#ifndef GAME_CLEVELSETTINGS_H
#define GAME_CLEVELSETTINGS_H

#include "game/cEntity.h"

class cTypeList;
struct cObjectCreateArgs;
#include "game/cFxString8.h"
#include "game/cArmyAllegiance.h"
#include "game/cActionParameters.h"

class cHUD;
class cSprite;
class cMapZone;
class cRenderParams;
class cWorldFreeListSizeLoader;
class cSKUSpecificData;
class cObjective;
class cDamageArmourBonus;
class cBailOutData;
class cHomeButtonSoundBlock;
class cScriptSprite;
class cSprite;

// "eLevelType" (registered with the property table)
enum eLevelType {
    eFrontend,
    eSinglePlayer,
    eMultiPlayerAssault,
    eMultiplayerSkirmish,
    eMultiplayerCoop
};

class cLevelSettings;
extern cLevelSettings* gLevelSettings;                // the current level settings

class cLevelSettings : public cEntity {
public:
    REFLECT_DECLARE(cLevelSettings)

    cLevelSettings();
    virtual ~cLevelSettings();
    virtual void onPropertyChanged(const cFxString&, int);
    virtual void onLevelLoaded();                                                  // makes the settings current

    static cReflect* create(const cObjectCreateArgs*);

    cSprite* getCOHeadHappy(int);
    cSprite* getCOHeadSad(int);
    sActionData* getActionData(int, int);
    cRenderParams* getCurrentRenderParams() { return mpCurrentRenderParams; }  // inline

    static cTypeList sBaseTypes;

  u32 mNumPlayers;
  f32 mMipBias;
  cRenderParams* mpRenderParams;
  cWorldFreeListSizeLoader* mpFreelistSettings;
  cSKUSpecificData* mpSkuSpecificData;
  f32 mfQuadtreeRadiusSmallSize;
  f32 mfQuadtreeRadiusMediumSize;
  s32 mPlayerArmy1;
  s32 mPlayerArmy2;
  s32 mPlayerArmy3;
  s32 mPlayerArmy4;
  f32 mCloudLayer1RotateSpeed;
  f32 mCloudLayer2RotateSpeed;
  f32 mCloudLayer3RotateSpeed;
  f32 mCloudLayer4RotateSpeed;
  f32 mCloudLayer5RotateSpeed;
  f32 mCloudLayer6RotateSpeed;
  f32 mCloudLayer7RotateSpeed;
  f32 mCloudLayer8RotateSpeed;
  f32 mfQuadtreeRadiusLargeSize;                          // 10.0 in the constructor
  cHUD* gameHUDs[4];
  cSprite* mpMapSpriteTL;
  cSprite* mpMapSpriteTR;
  cSprite* mpMapSpriteBL;
  cSprite* mpMapSpriteBR;
  cMapZone* mMapScreenLimits;
  f32 mMapScreenMainMapZoom;
  cRenderParams* mpCurrentRenderParams;        // copy of mpRenderParams made by onLevelLoaded
  cDamageArmourBonus* mDamageArmourBonus;
  cBailOutData* mBailOutData;
  cFxString8 mLevelAmbiencePath;
  cFxString8 mLevelAmbienceFile;
  f32 mLevelAmbienceVolume;
  cFxString8 mLevelIntroPath;
  cFxString8 mLevelIntroFile;
  cFxString8 mLevelMusicPath;
  cFxString8 mLevelMusicFile;
  cFxString8 mLevelOutroPath;
  cFxString8 mLevelOutroFile;
  f32 mLevelMusicVolume;
  cArmyAllegiance* mAllegiance[7];     // by army: WesternFrontier, Xylvanian, TundranTerritories, SolarEmpire, UnderWorld, neutral, AngloIsles
  cArmyAllegiance mNeutralAllegiance;  // mAllegiance[5] points at it
  u32 mAI[7];                         // mXAI booleans, same order (the neutral slot has no property)
  cObjective* mTopObjective;
  u32 mTequilaMemoryHeap;
  f32 mCloudStartHeight;
  f32 mCloudFullHeight;
  u32 mLuaScriptMemory;
  u32 mRenderToTextureMemory;
  u32 mbRenderToTextureUseMem1;
  u32 miMaxTerrainMemorySize;
  u32 miPhysicsMemorySize;
  u32 miActionHeapMemorySize;
  u32 mAllowBreathingAttachment;
  u32 mAlliedFireDamage;
  f32 mDayLight;
  cActionParameters* mpActionParameters;
  u32 mDesigner;
  u32 mArtist;
  f32 mPathfinding_GradientGentle;
  f32 mPathfinding_GradientMedium;
  f32 mPathfinding_GradientSteep;
  cHomeButtonSoundBlock* mHomeButtonSoundBlock;
  u32 mLoadAllArmyDependentHudGraphics;
  s32 mLevelType;                     // eLevelType
  cScriptSprite* mCOHeadOneHappy;
  cScriptSprite* mCOHeadTwoHappy;
  cScriptSprite* mCOHeadOneSad;
  cScriptSprite* mCOHeadTwoSad;
  s32 mCOHeadOneArmy;
  s32 mCOHeadTwoArmy;
  u32 mPlayerKillBonus;
  u32 mFirstKillBonus;
  u32 mCaptureBonus;
  f32 mTransferInvulnerableTime;
};

#endif
