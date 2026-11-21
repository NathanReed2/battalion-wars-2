// The level settings and three small reflected entities the level data holds: cLevelSettings (rules and resources of
// a level), cWorldFreeListSizeLoader (world pool sizes), cDamageArmourBonus, cBailOutData; and their static
// initialiser, which registers the classes and their properties.
#include "game/cWorldFreeListSizeLoader.h"
#include "game/cBailOutData.h"
#include "game/cDamageArmourBonus.h"
#include "game/cLevelSettings.h"
#include "game/cAirVehicle.h"
#include "game/cScriptSprite.h"
#include "game/cHUD.h"
#include "game/cRenderParams.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cEnumDescriptor.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cFxString8PropertyDef.h"
#include "game/cSUInt8PropertyDef.h"
#include "game/net/cPlayerController.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cStreamPlayer.h"
#include "game/cArmyAllegiance.h"
#include "game/cCubicCurve.h"

cLevelSettings* gLevelSettings;           // the current level settings (set by the constructor and onLevelLoaded)

extern "C" void* memset(void* dst, int value, unsigned long size);

extern void* gStreamPlayer;              // sound manager
extern sWorldFreeListSizes gDefaultWorldFreeListSizes;   // default pool sizes
extern sActionData gDefaultActionParameterData;        // default action data

extern "C" cPlayerController* unitFindLocalPlayer(void* unit);

// the enum type "eLevelType" is the first static of the unit
static cEnumDescriptor sLevelType("eLevelType",
    cEnumValue("eFrontend", eFrontend) | cEnumValue("eSinglePlayer", eSinglePlayer)
    | cEnumValue("eMultiPlayerAssault", eMultiPlayerAssault)
    | cEnumValue("eMultiplayerSkirmish", eMultiplayerSkirmish)
    | cEnumValue("eMultiplayerCoop", eMultiplayerCoop));

// --- cLevelSettings ---

REFLECT_REGISTER_PROPERTY(cLevelSettings)

REFLECT_SAVE(cLevelSettings)

cReflect* cLevelSettings::create(const cObjectCreateArgs* args) {
    cLevelSettings* object = new (gReflectedTag, 0) cLevelSettings;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    return object;
}

REFLECT_ISKINDOF(cLevelSettings, cEntity)

REFLECT_RESOLVE(cLevelSettings, cEntity)
REFLECT_GET_CLASS(cLevelSettings)
REFLECT_PROPERTIES(cLevelSettings, cEntity)

REFLECT_REGISTER_PROPERTY(cWorldFreeListSizeLoader)

REFLECT_SAVE(cWorldFreeListSizeLoader)

cReflect* cWorldFreeListSizeLoader::create(const cObjectCreateArgs* args) {
    cWorldFreeListSizeLoader* object = new (gReflectedTag, 0) cWorldFreeListSizeLoader;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    return object;
}

REFLECT_ISKINDOF(cWorldFreeListSizeLoader, cEntity)

REFLECT_RESOLVE(cWorldFreeListSizeLoader, cEntity)
REFLECT_GET_CLASS(cWorldFreeListSizeLoader)
REFLECT_PROPERTIES(cWorldFreeListSizeLoader, cEntity)

REFLECT_REGISTER_PROPERTY(cDamageArmourBonus)

REFLECT_SAVE(cDamageArmourBonus)

REFLECT_CREATE(cDamageArmourBonus)

REFLECT_ISKINDOF(cDamageArmourBonus, cEntity)

REFLECT_RESOLVE(cDamageArmourBonus, cEntity)
REFLECT_GET_CLASS(cDamageArmourBonus)
REFLECT_PROPERTIES(cDamageArmourBonus, cEntity)

REFLECT_REGISTER_PROPERTY(cBailOutData)

REFLECT_SAVE(cBailOutData)

REFLECT_CREATE(cBailOutData)

REFLECT_ISKINDOF(cBailOutData, cEntity)

REFLECT_RESOLVE(cBailOutData, cEntity)
REFLECT_GET_CLASS(cBailOutData)
REFLECT_PROPERTIES(cBailOutData, cEntity)

cLevelSettings::cLevelSettings()
    : mNumPlayers(1),
      mMipBias(0.0f),
      mpRenderParams(0),
      mpFreelistSettings(0),
      mpSkuSpecificData(0),
      mfQuadtreeRadiusSmallSize(20.0f),
      mfQuadtreeRadiusMediumSize(50.0f),
      mfQuadtreeRadiusLargeSize(10.0f),
      mpMapSpriteTL(0),
      mpMapSpriteTR(0),
      mpMapSpriteBL(0),
      mpMapSpriteBR(0),
      mMapScreenLimits(0),
      mMapScreenMainMapZoom(2.0f),
      mpCurrentRenderParams(0),
      mDamageArmourBonus(0),
      mBailOutData(0),
      mLevelAmbienceVolume(0.0f),
      mLevelMusicVolume(0.0f),
      mNeutralAllegiance(5, 1),
      mTopObjective(0),
      mTequilaMemoryHeap(200),
      mCloudStartHeight(0.4f),
      mCloudFullHeight(0.6f),
      mLuaScriptMemory(100),
      mRenderToTextureMemory(256),
      mbRenderToTextureUseMem1(0),
      miMaxTerrainMemorySize(3072),
      miPhysicsMemorySize(700),
      miActionHeapMemorySize(128),
      mAllowBreathingAttachment(1),
      mAlliedFireDamage(0),
      mDayLight(1.0f),
      mpActionParameters(0),
      mDesigner(0),
      mArtist(0),
      mPathfinding_GradientGentle(10.0f),
      mPathfinding_GradientMedium(20.0f),
      mPathfinding_GradientSteep(42.5f),
      mHomeButtonSoundBlock(0),
      mLoadAllArmyDependentHudGraphics(0),
      mLevelType(eSinglePlayer),
      mPlayerKillBonus(10),
      mFirstKillBonus(50),
      mCaptureBonus(50),
      mTransferInvulnerableTime(5.0f) {
    memset(gameHUDs, 0, sizeof(gameHUDs));
    mCloudLayer1RotateSpeed = 0.017453292f;
    mCloudLayer2RotateSpeed = 0.017453292f;
    mCloudLayer3RotateSpeed = 0.017453292f;
    mCloudLayer4RotateSpeed = 0.017453292f;
    mCloudLayer5RotateSpeed = 0.017453292f;
    mCloudLayer6RotateSpeed = 0.017453292f;
    mCloudLayer7RotateSpeed = 0.017453292f;
    mCloudLayer8RotateSpeed = 0.017453292f;
    for (int i = 0; i < 7; i++) {
        mAI[i] = 0;
        mAllegiance[i] = 0;
    }
    mAllegiance[5] = &mNeutralAllegiance;
    mPlayerArmy1 = -1;
    mPlayerArmy2 = -1;
    mPlayerArmy3 = -1;
    mPlayerArmy4 = -1;
    gLevelSettings = this;
    mCOHeadOneHappy = 0;
    mCOHeadTwoHappy = 0;
    mCOHeadOneSad = 0;
    mCOHeadTwoSad = 0;
    mCOHeadOneArmy = 5;
    mCOHeadTwoArmy = 5;
}

cLevelSettings::~cLevelSettings() {
    for (int i = 0; i < 4; i++) {
        if (gameHUDs[i]) {
            delete gameHUDs[i];
        }
    }
    if (mpRenderParams) {
        delete mpRenderParams;
        mpRenderParams = 0;
    }
    mpCurrentRenderParams = 0;
    if (mpFreelistSettings) {
        delete mpFreelistSettings;
        mpFreelistSettings = 0;
    }
    gLevelSettings = 0;
}

cWorldFreeListSizeLoader::~cWorldFreeListSizeLoader() {
}

cWorldFreeListSizeLoader::cWorldFreeListSizeLoader() {
    *static_cast<sWorldFreeListSizes*>(this) = gDefaultWorldFreeListSizes;
}

// --- cDamageArmourBonus ---

void cLevelSettings::onLevelLoaded() {
    gLevelSettings = this;
    mpCurrentRenderParams = mpRenderParams;
    if (mpRenderParams) {
        renderParamsClearScreenEffect(mpRenderParams);
    }
    for (u32 i = 0; i < 7; i++) {
        if (mAllegiance[i]) {
            allegianceSetArmy(mAllegiance[i], i);
        }
    }
    if (gStreamPlayer) {
        streamPlayerSetStereoAVolumeDb(gStreamPlayer, mLevelAmbienceVolume);
    }
}

// the reflection system hands out one shared buffer per name, so names are equal when the handles are
static inline bool sameName(const cFxString& a, const cFxString& b) {
    return a.mpRep == b.mpRep;
}

void cLevelSettings::onPropertyChanged(const cFxString& name, int index) {
    if (sameName(name, cFxString("mLevelAmbienceVolume"))) {
        if (gStreamPlayer) {
            streamPlayerSetStereoAVolumeDb(gStreamPlayer, mLevelAmbienceVolume);
        }
    }
    if (sameName(name, cFxString("mMapScreenMainMapZoom"))) {
        for (int i = 0; i < 4; i++) {
            if (hudGetByPlayerIndex(i)) {
                hudSetMapZoom(hudGetByPlayerIndex(i), mMapScreenMainMapZoom);
            }
        }
    }
}

cSprite* cLevelSettings::getCOHeadHappy(int army) {
    if (army == mCOHeadOneArmy) {
        if (mCOHeadOneHappy) {
            return mCOHeadOneHappy->mSprite;
        }
    } else if (mCOHeadTwoHappy) {
        return mCOHeadTwoHappy->mSprite;
    }
    return 0;
}

cSprite* cLevelSettings::getCOHeadSad(int army) {
    if (army == mCOHeadOneArmy) {
        if (mCOHeadOneSad) {
            return mCOHeadOneSad->mSprite;
        }
    } else if (mCOHeadTwoSad) {
        return mCOHeadTwoSad->mSprite;
    }
    return 0;
}

// the action data of an action type, from the level's action parameters
sActionData* cLevelSettings::getActionData(int type, int flag) {
    cActionParameters* params = mpActionParameters;
    if (params) {
        switch (type) {
        case 1:
            if (flag == 0) {
                return params->mpWaitData;
            }
            return params->mpWaitTransitData;
        case 2:
            if (flag == 0) {
                return params->mpGuardData;
            }
            return params->mpGuardTransitData;
        case 4:
            if (flag == 0) {
                return params->mpAttackData;
            }
            return params->mpAttackTransitData;
        case 9:
            if (flag == 0) {
                return params->mpFollowData;
            }
            return params->mpFollowTransitData;
        case 43:
            if (flag == 0) {
                return params->mpPatrolData;
            }
            return params->mpPatrolTransitData;
        case 12:
            if (flag == 0) {
                return params->mpUseCoverData;
            }
            return params->mpUseCoverTransitData;
        case 3:
            if (flag == 0) {
                return params->mpRegroupData;
            }
            return params->mpRegroupTransitData;
        case 44:
            if (flag == 0) {
                return params->mpHideData;
            }
            return params->mpHideTransitData;
        }
    }
    return &gDefaultActionParameterData;
}

// --- cWorldFreeListSizeLoader ---

cBailOutData::cBailOutData() {
    mPlayerArmy_Air_BailOutHealth = 0;
    mPlayerArmy_Air_BurnChance = 10;
    mPlayerArmy_Air_SmoulderChance = 10;
    mPlayerArmy_Ground_BailOutHealth = 50;
    mPlayerArmy_Ground_BurnChance = 10;
    mPlayerArmy_Ground_SmoulderChance = 10;
    mAlliedArmy_Air_BailOutHealth = 0;
    mAlliedArmy_Air_BurnChance = 10;
    mAlliedArmy_Air_SmoulderChance = 10;
    mAlliedArmy_Ground_BailOutHealth = 50;
    mAlliedArmy_Ground_BurnChance = 10;
    mAlliedArmy_Ground_SmoulderChance = 10;
    mEnemyArmy_Air_BailOutHealth = 0;
    mEnemyArmy_Air_BurnChance = 10;
    mEnemyArmy_Air_SmoulderChance = 10;
    mEnemyArmy_Ground_BailOutHealth = 50;
    mEnemyArmy_Ground_BurnChance = 10;
    mEnemyArmy_Ground_SmoulderChance = 10;
}

int cBailOutData::getPool() {
    return 0;
}

void cBailOutData::endCreate() {
}

bool cBailOutData::rollBurn(cReflect* unit) {
    u32 chance;
    if (unit->isKindOf(&cAirVehicle::sClass)) {
        chance = mPlayerArmy_Air_BurnChance;
    } else {
        chance = mPlayerArmy_Ground_BurnChance;
    }
    if (randomByteBelow(100) < chance) {
        return true;
    }
    return false;
}

bool cBailOutData::rollSmoulder(cReflect* unit) {
    u32 chance;
    if (unit->isKindOf(&cAirVehicle::sClass)) {
        chance = mPlayerArmy_Air_SmoulderChance;
    } else {
        chance = mPlayerArmy_Ground_SmoulderChance;
    }
    if (randomByteBelow(100) < chance) {
        return true;
    }
    return false;
}

cDamageArmourBonus::cDamageArmourBonus() {
    mPlayerDamageBonus = 1.0f;
    mPlayerArmourBonus = 1.0f;
    mPlayerRaceDamageBonus = 1.0f;
    mPlayerRaceArmourBonus = 1.0f;
    mAlliedDamageBonus = 1.0f;
    mAlliedArmourBonus = 1.0f;
    mEnemyDamageBonus = 1.0f;
    mEnemyArmourBonus = 1.0f;
}

int cDamageArmourBonus::getPool() {
    return 0;
}

void cDamageArmourBonus::endCreate() {
}

float cDamageArmourBonus::getArmourBonus(void* unit) {
    cPlayerController* player = unitFindLocalPlayer(unit);
    if (player) {
        if (player->mpOwnUnit == unit) {
            return mPlayerArmourBonus;
        }
        return mPlayerRaceArmourBonus;
    }
    return mEnemyArmourBonus;
}

float cDamageArmourBonus::getDamageBonus(void* unit) {
    cPlayerController* player = unitFindLocalPlayer(unit);
    if (player) {
        if (player->mpOwnUnit == unit) {
            return mPlayerDamageBonus;
        }
        return mPlayerRaceDamageBonus;
    }
    return mEnemyDamageBonus;
}

// --- cBailOutData ---

void cDamageArmourBonus::onLevelLoaded() {
}

void cBailOutData::onLevelLoaded() {
}

void cWorldFreeListSizeLoader::onLevelLoaded() {
}

cBailOutData::~cBailOutData() {
}

cDamageArmourBonus::~cDamageArmourBonus() {
}

// --- static initialiser: each class's name, type list, descriptor and "Default" group, then its properties ---

// A group's description is a string buffer where a cFxString is expected (same layout); an inline function for it
// is no longer expanded in the large registrar constructor of cLevelSettings
#define DESCRIPTION(text) cFxStringBuf(text)

#define LEVEL_PROPERTY(DefClass, TypeName, Member, Count, ElemSize) \
    REFLECT_PROPERTY(DefClass, cLevelSettings, TypeName, Member, Count, ElemSize)

// a property of an array element: the name does not name a member
#define LEVEL_PROPERTY_AT(DefClass, TypeName, Name, Place) \
    static DefClass s_##Name(TypeName, #Name, cLevelSettings::registerProperty, offsetof(cLevelSettings, Place), 1, 4)

REFLECT_STATICS(cLevelSettings, cEntity, cLevelSettings::create, cTypeLink(0))

REFLECT_REGISTRAR(cLevelSettingsRegistrar, sLevelSettingsRegistrar)

inline cLevelSettingsRegistrar::cLevelSettingsRegistrar() {
    LEVEL_PROPERTY(cSUInt32PropertyDef, "sUInt32", mNumPlayers, 1, 4);
    LEVEL_PROPERTY(cObjectPropertyDef, "cHUD", gameHUDs, 4, 4);
    LEVEL_PROPERTY(cEnumPropertyDef, "eLevelType", mLevelType, 1, 4);

    static cPropertyGroup sPlayerArmies(cFxString("PlayerArmies"), DESCRIPTION("Player Armies"),
                                        &cLevelSettings::sClass);
    LEVEL_PROPERTY(cEnumPropertyDef, "eArmy", mPlayerArmy1, 1, 4);
    LEVEL_PROPERTY(cEnumPropertyDef, "eArmy", mPlayerArmy2, 1, 4);
    LEVEL_PROPERTY(cEnumPropertyDef, "eArmy", mPlayerArmy3, 1, 4);
    LEVEL_PROPERTY(cEnumPropertyDef, "eArmy", mPlayerArmy4, 1, 4);
    LEVEL_PROPERTY(cEnumPropertyDef, "eBoolean", mLoadAllArmyDependentHudGraphics, 1, 4);
    static cPropertyGroupEnd sPlayerArmiesEnd;

    static cPropertyGroup sMapScreen(cFxString("MapScreen"), DESCRIPTION("Map Screen"),
                                     &cLevelSettings::sClass);
    LEVEL_PROPERTY(cObjectPropertyDef, "cSprite", mpMapSpriteTL, 1, 4);
    LEVEL_PROPERTY(cObjectPropertyDef, "cSprite", mpMapSpriteTR, 1, 4);
    LEVEL_PROPERTY(cObjectPropertyDef, "cSprite", mpMapSpriteBL, 1, 4);
    LEVEL_PROPERTY(cObjectPropertyDef, "cSprite", mpMapSpriteBR, 1, 4);
    LEVEL_PROPERTY(cObjectPropertyDef, "cMapZone", mMapScreenLimits, 1, 4);
    LEVEL_PROPERTY(cSFloatPropertyDef, "sFloat", mMapScreenMainMapZoom, 1, 4);
    static cPropertyGroupEnd sMapScreenEnd;

    LEVEL_PROPERTY(cSFloatPropertyDef, "sFloat", mMipBias, 1, 4);
    LEVEL_PROPERTY(cSUInt32PropertyDef, "sUInt32", mLuaScriptMemory, 1, 4);
    LEVEL_PROPERTY(cSUInt32PropertyDef, "sUInt32", mRenderToTextureMemory, 1, 4);
    LEVEL_PROPERTY(cEnumPropertyDef, "eBoolean", mbRenderToTextureUseMem1, 1, 4);
    LEVEL_PROPERTY(cSUInt32PropertyDef, "sUInt32", miMaxTerrainMemorySize, 1, 4);
    LEVEL_PROPERTY(cSUInt32PropertyDef, "sUInt32", miPhysicsMemorySize, 1, 4);
    LEVEL_PROPERTY(cSUInt32PropertyDef, "sUInt32", miActionHeapMemorySize, 1, 4);
    LEVEL_PROPERTY(cObjectPropertyDef, "cRenderParams", mpRenderParams, 1, 4);
    LEVEL_PROPERTY(cObjectPropertyDef, "cWorldFreeListSizeLoader", mpFreelistSettings, 1, 4);
    LEVEL_PROPERTY(cObjectPropertyDef, "cSKUSpecificData", mpSkuSpecificData, 1, 4);
    LEVEL_PROPERTY(cSFloatPropertyDef, "sFloat", mfQuadtreeRadiusSmallSize, 1, 4);
    LEVEL_PROPERTY(cSFloatPropertyDef, "sFloat", mfQuadtreeRadiusMediumSize, 1, 4);
    LEVEL_PROPERTY(cEnumPropertyDef, "eBoolean", mAlliedFireDamage, 1, 4);
    LEVEL_PROPERTY(cSFloatPropertyDef, "sFloat", mDayLight, 1, 4);

    static cPropertyGroup sTequila(cFxString("GlobalEffectParameters"),
                                   DESCRIPTION("Global settings for Tequila"),
                                   &cLevelSettings::sClass);
    LEVEL_PROPERTY(cSUInt32PropertyDef, "sUInt32", mTequilaMemoryHeap, 1, 4);
    LEVEL_PROPERTY(cSFloatPropertyDef, "sFloat", mCloudStartHeight, 1, 4);
    LEVEL_PROPERTY(cSFloatPropertyDef, "sFloat", mCloudFullHeight, 1, 4);
    LEVEL_PROPERTY(cEnumPropertyDef, "eBoolean", mAllowBreathingAttachment, 1, 4);
    static cPropertyGroupEnd sTequilaEnd;

    LEVEL_PROPERTY(cObjectPropertyDef, "cObjective", mTopObjective, 1, 4);
    LEVEL_PROPERTY(cObjectPropertyDef, "cDamageArmourBonus", mDamageArmourBonus, 1, 4);
    LEVEL_PROPERTY(cObjectPropertyDef, "cBailOutData", mBailOutData, 1, 4);

    static cPropertyGroup sClouds(cFxString("CloudRotationSpeeds"), DESCRIPTION("Cloud Rotation Speeds"),
                                  &cLevelSettings::sClass);
    LEVEL_PROPERTY(cSFloatPropertyDef, "sFloat", mCloudLayer1RotateSpeed, 1, 4);
    LEVEL_PROPERTY(cSFloatPropertyDef, "sFloat", mCloudLayer2RotateSpeed, 1, 4);
    LEVEL_PROPERTY(cSFloatPropertyDef, "sFloat", mCloudLayer3RotateSpeed, 1, 4);
    LEVEL_PROPERTY(cSFloatPropertyDef, "sFloat", mCloudLayer4RotateSpeed, 1, 4);
    LEVEL_PROPERTY(cSFloatPropertyDef, "sFloat", mCloudLayer5RotateSpeed, 1, 4);
    LEVEL_PROPERTY(cSFloatPropertyDef, "sFloat", mCloudLayer6RotateSpeed, 1, 4);
    LEVEL_PROPERTY(cSFloatPropertyDef, "sFloat", mCloudLayer7RotateSpeed, 1, 4);
    LEVEL_PROPERTY(cSFloatPropertyDef, "sFloat", mCloudLayer8RotateSpeed, 1, 4);
    static cPropertyGroupEnd sCloudsEnd;

    static cPropertyGroup sSound(cFxString("Sound"), DESCRIPTION("Sound"), &cLevelSettings::sClass);
    LEVEL_PROPERTY(cFxString8PropertyDef, "cFxString8", mLevelAmbiencePath, 1, 4);
    LEVEL_PROPERTY(cFxString8PropertyDef, "cFxString8", mLevelAmbienceFile, 1, 4);
    LEVEL_PROPERTY(cSFloatPropertyDef, "sFloat", mLevelAmbienceVolume, 1, 4);
    LEVEL_PROPERTY(cFxString8PropertyDef, "cFxString8", mLevelIntroPath, 1, 4);
    LEVEL_PROPERTY(cFxString8PropertyDef, "cFxString8", mLevelIntroFile, 1, 4);
    LEVEL_PROPERTY(cFxString8PropertyDef, "cFxString8", mLevelMusicPath, 1, 4);
    LEVEL_PROPERTY(cFxString8PropertyDef, "cFxString8", mLevelMusicFile, 1, 4);
    LEVEL_PROPERTY(cFxString8PropertyDef, "cFxString8", mLevelOutroPath, 1, 4);
    LEVEL_PROPERTY(cFxString8PropertyDef, "cFxString8", mLevelOutroFile, 1, 4);
    LEVEL_PROPERTY(cSFloatPropertyDef, "sFloat", mLevelMusicVolume, 1, 4);
    static cPropertyGroupEnd sSoundEnd;

    static cPropertyGroup sAllegiances(cFxString("ArmyAllegiances"), DESCRIPTION("Army Allegiances"),
                                       &cLevelSettings::sClass);
    LEVEL_PROPERTY_AT(cObjectPropertyDef, "cArmyAllegiance", mWesternFrontierAllegiance, mAllegiance[0]);
    LEVEL_PROPERTY_AT(cObjectPropertyDef, "cArmyAllegiance", mXylvanianAllegiance, mAllegiance[1]);
    LEVEL_PROPERTY_AT(cObjectPropertyDef, "cArmyAllegiance", mTundranTerritoriesAllegiance, mAllegiance[2]);
    LEVEL_PROPERTY_AT(cObjectPropertyDef, "cArmyAllegiance", mSolarEmpireAllegiance, mAllegiance[3]);
    LEVEL_PROPERTY_AT(cObjectPropertyDef, "cArmyAllegiance", mUnderWorldAllegiance, mAllegiance[4]);
    LEVEL_PROPERTY_AT(cObjectPropertyDef, "cArmyAllegiance", mAngloIslesAllegiance, mAllegiance[6]);
    static cPropertyGroupEnd sAllegiancesEnd;

    static cPropertyGroup sCoop(cFxString("CooperativeMode"), DESCRIPTION("Cooperative Mode AI"),
                                &cLevelSettings::sClass);
    LEVEL_PROPERTY_AT(cEnumPropertyDef, "eBoolean", mWesternFrontierAI, mAI[0]);
    LEVEL_PROPERTY_AT(cEnumPropertyDef, "eBoolean", mXylvanianAI, mAI[1]);
    LEVEL_PROPERTY_AT(cEnumPropertyDef, "eBoolean", mTundranTerritoriesAI, mAI[2]);
    LEVEL_PROPERTY_AT(cEnumPropertyDef, "eBoolean", mSolarEmpireAI, mAI[3]);
    LEVEL_PROPERTY_AT(cEnumPropertyDef, "eBoolean", mUnderWorldAI, mAI[4]);
    LEVEL_PROPERTY_AT(cEnumPropertyDef, "eBoolean", mAngloIslesAI, mAI[6]);
    static cPropertyGroupEnd sCoopEnd;

    LEVEL_PROPERTY(cObjectPropertyDef, "cActionParameters", mpActionParameters, 1, 4);

    static cPropertyGroup sOwners(cFxString("LevelOwners"), DESCRIPTION("Level Owners"),
                                  &cLevelSettings::sClass);
    LEVEL_PROPERTY(cSUInt32PropertyDef, "sUInt32", mDesigner, 1, 4);
    LEVEL_PROPERTY(cSUInt32PropertyDef, "sUInt32", mArtist, 1, 4);
    static cPropertyGroupEnd sOwnersEnd;

    static cPropertyGroup sPathfinding(cFxString("Pathfinding"), DESCRIPTION("Pathfinding Settings"),
                                       &cLevelSettings::sClass);
    LEVEL_PROPERTY(cSFloatPropertyDef, "sFloat", mPathfinding_GradientGentle, 1, 4);
    LEVEL_PROPERTY(cSFloatPropertyDef, "sFloat", mPathfinding_GradientMedium, 1, 4);
    LEVEL_PROPERTY(cSFloatPropertyDef, "sFloat", mPathfinding_GradientSteep, 1, 4);
    static cPropertyGroupEnd sPathfindingEnd;

    LEVEL_PROPERTY(cObjectPropertyDef, "cHomeButtonSoundBlock", mHomeButtonSoundBlock, 1, 4);

    static cPropertyGroup sHeads(cFxString("COSkirmishHeads"), DESCRIPTION("Skirmish CO Heads"),
                                 &cLevelSettings::sClass);
    LEVEL_PROPERTY(cEnumPropertyDef, "eArmy", mCOHeadOneArmy, 1, 4);
    LEVEL_PROPERTY(cObjectPropertyDef, "cScriptSprite", mCOHeadOneHappy, 1, 4);
    LEVEL_PROPERTY(cObjectPropertyDef, "cScriptSprite", mCOHeadOneSad, 1, 4);
    LEVEL_PROPERTY(cEnumPropertyDef, "eArmy", mCOHeadTwoArmy, 1, 4);
    LEVEL_PROPERTY(cObjectPropertyDef, "cScriptSprite", mCOHeadTwoHappy, 1, 4);
    LEVEL_PROPERTY(cObjectPropertyDef, "cScriptSprite", mCOHeadTwoSad, 1, 4);
    static cPropertyGroupEnd sHeadsEnd;

    static cPropertyGroup sBonus(cFxString("BonusScoreData"), DESCRIPTION("Bonus Score Data"),
                                 &cLevelSettings::sClass);
    LEVEL_PROPERTY(cSUInt32PropertyDef, "sUInt32", mPlayerKillBonus, 1, 4);
    LEVEL_PROPERTY(cSUInt32PropertyDef, "sUInt32", mFirstKillBonus, 1, 4);
    LEVEL_PROPERTY(cSUInt32PropertyDef, "sUInt32", mCaptureBonus, 1, 4);
    static cPropertyGroupEnd sBonusEnd;

    LEVEL_PROPERTY(cSFloatPropertyDef, "sFloat", mTransferInvulnerableTime, 1, 4);
}

REFLECT_STATICS(cWorldFreeListSizeLoader, cEntity, cWorldFreeListSizeLoader::create, cTypeLink(0))

#define FREELIST_PROPERTY(Member) \
    REFLECT_PROPERTY(cSUInt32PropertyDef, cWorldFreeListSizeLoader, "sUInt32", Member, 1, 4)

REFLECT_REGISTRAR(cWorldFreeListSizeLoaderRegistrar, sWorldFreeListSizeLoaderRegistrar)

inline cWorldFreeListSizeLoaderRegistrar::cWorldFreeListSizeLoaderRegistrar() {
    FREELIST_PROPERTY(numQuadtreeNodes);
    FREELIST_PROPERTY(numQuadtreeObjLists);
    FREELIST_PROPERTY(numNodeHierarchies);
    FREELIST_PROPERTY(numShadowVolumes);
    FREELIST_PROPERTY(numPolynodes);
    FREELIST_PROPERTY(numObjInstances);
    FREELIST_PROPERTY(numObjAnimInstances);
    FREELIST_PROPERTY(numJoints);
    FREELIST_PROPERTY(numJointAnims);
    FREELIST_PROPERTY(numBanJoints);
    FREELIST_PROPERTY(numAnimationBlends);
    FREELIST_PROPERTY(numMaxTerrainMaterials);
    FREELIST_PROPERTY(numMaxTroopVoiceMessageQueueItems);
}

REFLECT_STATICS(cDamageArmourBonus, cEntity, cDamageArmourBonus::create, cTypeLink(0))

#define BONUS_PROPERTY(Member) \
    REFLECT_PROPERTY(cSFloatPropertyDef, cDamageArmourBonus, "sFloat", Member, 1, 4)

REFLECT_REGISTRAR(cDamageArmourBonusRegistrar, sDamageArmourBonusRegistrar)

inline cDamageArmourBonusRegistrar::cDamageArmourBonusRegistrar() {
    BONUS_PROPERTY(mPlayerDamageBonus);
    BONUS_PROPERTY(mPlayerArmourBonus);
    BONUS_PROPERTY(mPlayerRaceDamageBonus);
    BONUS_PROPERTY(mPlayerRaceArmourBonus);
    BONUS_PROPERTY(mAlliedDamageBonus);
    BONUS_PROPERTY(mAlliedArmourBonus);
    BONUS_PROPERTY(mEnemyDamageBonus);
    BONUS_PROPERTY(mEnemyArmourBonus);
}

REFLECT_STATICS(cBailOutData, cEntity, cBailOutData::create, cTypeLink(0))

#define BAILOUT_PROPERTY(Member) \
    REFLECT_PROPERTY(cSUInt8PropertyDef, cBailOutData, "sUInt8", Member, 1, 1)

REFLECT_REGISTRAR(cBailOutDataRegistrar, sBailOutDataRegistrar)

inline cBailOutDataRegistrar::cBailOutDataRegistrar() {
    static cPropertyGroup sPlayer(cFxString("PlayerArmy"), DESCRIPTION("Players Army"),
                                  &cBailOutData::sClass);
    BAILOUT_PROPERTY(mPlayerArmy_Air_BailOutHealth);
    BAILOUT_PROPERTY(mPlayerArmy_Air_BurnChance);
    BAILOUT_PROPERTY(mPlayerArmy_Air_SmoulderChance);
    BAILOUT_PROPERTY(mPlayerArmy_Ground_BailOutHealth);
    BAILOUT_PROPERTY(mPlayerArmy_Ground_BurnChance);
    BAILOUT_PROPERTY(mPlayerArmy_Ground_SmoulderChance);
    static cPropertyGroupEnd sPlayerEnd;

    static cPropertyGroup sAllied(cFxString("AlliedArmy"), DESCRIPTION("Allied Army"),
                                  &cBailOutData::sClass);
    BAILOUT_PROPERTY(mAlliedArmy_Air_BailOutHealth);
    BAILOUT_PROPERTY(mAlliedArmy_Air_BurnChance);
    BAILOUT_PROPERTY(mAlliedArmy_Air_SmoulderChance);
    BAILOUT_PROPERTY(mAlliedArmy_Ground_BailOutHealth);
    BAILOUT_PROPERTY(mAlliedArmy_Ground_BurnChance);
    BAILOUT_PROPERTY(mAlliedArmy_Ground_SmoulderChance);
    static cPropertyGroupEnd sAlliedEnd;

    static cPropertyGroup sEnemy(cFxString("EnemyArmy"), DESCRIPTION("Enemy Army"),
                                 &cBailOutData::sClass);
    BAILOUT_PROPERTY(mEnemyArmy_Air_BailOutHealth);
    BAILOUT_PROPERTY(mEnemyArmy_Air_BurnChance);
    BAILOUT_PROPERTY(mEnemyArmy_Air_SmoulderChance);
    BAILOUT_PROPERTY(mEnemyArmy_Ground_BurnChance);
    BAILOUT_PROPERTY(mEnemyArmy_Ground_BailOutHealth);
    BAILOUT_PROPERTY(mEnemyArmy_Ground_SmoulderChance);
    static cPropertyGroupEnd sEnemyEnd;
}
