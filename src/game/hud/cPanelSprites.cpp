// cPanelSprites (layout in game/cPanelSprites.h): reflection, construction, the sprite lookup, and the static
// initialiser with the sprite slots' property definitions.
#include "game/cPanelSprites.h"
#include "game/cWriter.h"
#include "game/cFxStringBuf.h"
#include "game/cMemTag.h"
#include "game/cObjectCreateArgs.h"
#include "game/cReflectionManager.h"
#include "game/cClassDescriptor.h"
#include "game/ReflectClass.h"
#include "game/ReflectObject.h"
#include "game/cTexture.h"
#include "game/cEnumDescriptor.h"
#include "game/cObjectPropertyDef.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cPropertyGroup.h"
#include "MSL/string.h"

extern cTexture* gDefaultTexture;              // the default texture (drawState)

void cPanelSprites::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cPanelSprites::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cPanelSprites::create(const cObjectCreateArgs* args) {
    cPanelSprites* object = new (gReflectedTag, getPool()) cPanelSprites;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cPanelSprites::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cEntity::isKindOf(descriptor);
}

REFLECT_RESOLVE(cPanelSprites, cEntity)

const cClassDescriptor* cPanelSprites::getClass() const {
    return &sClass;
}

const cFxString* cPanelSprites::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cPanelSprites, cEntity)

cPanelSprites::cPanelSprites() {
    for (int i = 0; i < 311; i++) {
        mSprites[i] = 0;
    }
}

cPanelSprites::~cPanelSprites() {
}

int cPanelSprites::getPool() {
    return 1;
}

void cPanelSprites::endCreate() {
}

void cPanelSprites::onLevelLoaded() {
    mDefaultSprite.setup(gDefaultTexture, 1);
    checkControllerTextures();
}

// the slot's sprite, else the default one (its scale reset first)
cSprite* cPanelSprites::spriteOrDefault(int index) {
    const sVec2 noScale = {1.0f, 1.0f};
    mDefaultSprite.setScale(noScale);
    if (mSprites[index]) {
        return mSprites[index];
    }
    return &mDefaultSprite;
}

void cPanelSprites::checkControllerTextures() {
    checkTexture(mControllerSprite, "HUD_CONTROLS", "Controller screen control sprite");
    checkTexture(mMapControlsSprite, "MAP_GAMEPAD_01", "Map screen controls sprite");
}

// the result (with the description) fed a debug-only warning
void cPanelSprites::checkTexture(cSprite* sprite, const char* textureName, const char* description) {
    if (sprite) {
        cTexture* texture = sprite->mBase->texture;
        if (texture) {
            strcmp(texture->mName, textureName);
        }
    }
}

// --- static initialiser: the enum, the class's name, type list, descriptor and "Default" group, then the
// properties ---
static cEnumDescriptor sSpriteIndex("eSpriteIndex",
    cEnumValue("eUnitIconGrunt", eUnitIconGrunt)
    | cEnumValue("eUnitIconVetHMG", eUnitIconVetHMG)
    | cEnumValue("eUnitIconVetAnitArmour", eUnitIconVetAnitArmour)
    | cEnumValue("eUnitIconFlamer", eUnitIconFlamer)
    | cEnumValue("eUnitIconGrenade", eUnitIconGrenade)
    | cEnumValue("eUnitIconVetAntiAir", eUnitIconVetAntiAir)
    | cEnumValue("eUnitIconShotGun", eUnitIconShotGun)
    | cEnumValue("eUnitIconRecon", eUnitIconRecon)
    | cEnumValue("eUnitIconLightTransport", eUnitIconLightTransport)
    | cEnumValue("eUnitIconHeavyTransport", eUnitIconHeavyTransport)
    | cEnumValue("eUnitIconLightTank", eUnitIconLightTank)
    | cEnumValue("eUnitIconHeavyTank", eUnitIconHeavyTank)
    | cEnumValue("eUnitIconArtillary", eUnitIconArtillary)
    | cEnumValue("eUnitIconAnitAir", eUnitIconAnitAir)
    | cEnumValue("eUnitIconBattleStation", eUnitIconBattleStation)
    | cEnumValue("eUnitIconFighter", eUnitIconFighter)
    | cEnumValue("eUnitIconGunship", eUnitIconGunship)
    | cEnumValue("eUnitIconTransport", eUnitIconTransport)
    | cEnumValue("eUnitIconBomber", eUnitIconBomber)
    | cEnumValue("eUnitIconStratofortress", eUnitIconStratofortress)
    | cEnumValue("eUnitIconBuilding", eUnitIconBuilding)
    | cEnumValue("eUnitIconHeadquarters", eUnitIconHeadquarters)
    | cEnumValue("eUnitIconFactory", eUnitIconFactory)
    | cEnumValue("eUnitIconBarracks", eUnitIconBarracks)
    | cEnumValue("eUnitIconAirbase", eUnitIconAirbase)
    | cEnumValue("eUnitIconDocks", eUnitIconDocks)
    | cEnumValue("eUnitIconRadar", eUnitIconRadar)
    | cEnumValue("eNoUnitIconSet", eNoUnitIconSet)
    | cEnumValue("eArmyIconWesternFrontier", eArmyIconWesternFrontier)
    | cEnumValue("eArmyIconXylvanian", eArmyIconXylvanian)
    | cEnumValue("eArmyIconTundranTerritories", eArmyIconTundranTerritories)
    | cEnumValue("eArmyIconSolarEmpire", eArmyIconSolarEmpire)
    | cEnumValue("eArmyIconUnderworld", eArmyIconUnderworld)
    | cEnumValue("eArmyIconAngloIsles", eArmyIconAngloIsles));

REFLECT_STATICS(cPanelSprites, cEntity, cPanelSprites::create, cTypeLink("cSprite"))

REFLECT_REGISTRAR_DIRECT(cPanelSpritesRegistrar, sPanelSpritesRegistrar)

// A group's description is a string buffer where a cFxString is expected (same layout)
#define DESCRIPTION(text) cFxStringBuf(text)

#define PANEL_SPRITE(Member) REFLECT_PROPERTY(cObjectPropertyDef, cPanelSprites, "cSprite", Member, 1, 4)

// the sprite slots' property definitions, called by the registrar's constructor
inline void registerPanelSpritesProperties() {
    PANEL_SPRITE(mAllArmyIcon);
    PANEL_SPRITE(mRadarDot);
    PANEL_SPRITE(mObjectiveRadarBlip);
    PANEL_SPRITE(mHumanHudMainShape);
    PANEL_SPRITE(mHudMapTarget);
    PANEL_SPRITE(mHudMapBubble);
    PANEL_SPRITE(mRadioTransmitAnim);
    PANEL_SPRITE(mReticuleHealthBar);
    PANEL_SPRITE(mCoopMarkerMapIcon);

    static cPropertyGroup sHUDRadar(cFxString("HUDRadar"), DESCRIPTION("Radar Icons"), &cPanelSprites::sClass);
    PANEL_SPRITE(mHumanHudCompassRing_WF);
    PANEL_SPRITE(mHumanHudCompassRing_XY);
    PANEL_SPRITE(mHumanHudCompassRing_TT);
    PANEL_SPRITE(mHumanHudCompassRing_SE);
    PANEL_SPRITE(mHumanHudCompassRing_UW);
    PANEL_SPRITE(mHumanHudCompassRing_AI);
    PANEL_SPRITE(mHUDRadarAlpha);
    PANEL_SPRITE(mCompassNorth);
    PANEL_SPRITE(mFriendlyRadarBlip);
    PANEL_SPRITE(mEnemyRadarBlip);
    PANEL_SPRITE(mAirUnitRadarBlip);
    PANEL_SPRITE(mSonarRadarBlip);
    PANEL_SPRITE(mRadarViewCone);
    static cPropertyGroupEnd sHUDRadarEnd;

    static cPropertyGroup sHUDFacilities(cFxString("HUDFacilities"), DESCRIPTION("Facility Sub Icons"), &cPanelSprites::sClass);
    PANEL_SPRITE(mUnitIconFactory);
    PANEL_SPRITE(mUnitIconBarracks);
    PANEL_SPRITE(mUnitIconAirbase);
    PANEL_SPRITE(mUnitIconDocks);
    PANEL_SPRITE(mUnitIconCapturePoint);
    static cPropertyGroupEnd sHUDFacilitiesEnd;

    static cPropertyGroup sHUDRadarUnitTypes(cFxString("HUDRadarUnitTypes"), DESCRIPTION("Hud Radar Unit Types"), &cPanelSprites::sClass);
    PANEL_SPRITE(mRadarGroundVehicle);
    PANEL_SPRITE(mRadarPlane);
    PANEL_SPRITE(mRadarChopper);
    PANEL_SPRITE(mRadarInfantry);
    PANEL_SPRITE(mRadarBoat);
    PANEL_SPRITE(mRadarSub);
    PANEL_SPRITE(mRadarFactory);
    PANEL_SPRITE(mRadarBarracks);
    PANEL_SPRITE(mRadarAirBase);
    PANEL_SPRITE(mRadarPort);
    PANEL_SPRITE(mRadarHeadquarters);
    PANEL_SPRITE(mRadarMobileSpawnPoint);
    PANEL_SPRITE(mRadarGunNest);
    PANEL_SPRITE(mRadarAntennae);
    PANEL_SPRITE(mRadarSkyline);
    PANEL_SPRITE(mRadarExplosion);
    static cPropertyGroupEnd sHUDRadarUnitTypesEnd;

    static cPropertyGroup sOverHeadIcons(cFxString("overHeadIcons"), DESCRIPTION("Over Head Icons"), &cPanelSprites::sClass);
    PANEL_SPRITE(mOverheadCommander);
    PANEL_SPRITE(mOverheadCommander1);
    PANEL_SPRITE(mOverheadCommander2);
    PANEL_SPRITE(mOverheadFollowing);
    PANEL_SPRITE(mOverheadEmpty);
    PANEL_SPRITE(mOverheadMoveToPosition);
    PANEL_SPRITE(mOverheadMoveToHealthPickup);
    PANEL_SPRITE(mOverheadMoveToEnterVehicle);
    PANEL_SPRITE(mOverheadSeenEnemy);
    PANEL_SPRITE(mOverheadSentRadioMessage);
    PANEL_SPRITE(mOverheadAttack);
    PANEL_SPRITE(mOverheadDead);
    PANEL_SPRITE(mOverheadGuardArea);
    PANEL_SPRITE(mOverheadDefend);
    PANEL_SPRITE(mOverheadMoveToRepairPickup);
    PANEL_SPRITE(mOverheadNonActive);
    PANEL_SPRITE(mOverheadInMGN);
    PANEL_SPRITE(mOverheadInCP);
    PANEL_SPRITE(mOverheadGoingToMGN);
    PANEL_SPRITE(mOverheadGoingToCP);
    PANEL_SPRITE(mOverheadCommanderSel);
    PANEL_SPRITE(mOverheadCommanderSel1);
    PANEL_SPRITE(mOverheadCommanderSel2);
    PANEL_SPRITE(mOverheadFollowingSel);
    PANEL_SPRITE(mOverheadEmptySel);
    PANEL_SPRITE(mOverheadMoveToPositionSel);
    PANEL_SPRITE(mOverheadMoveToHealthPickupSel);
    PANEL_SPRITE(mOverheadMoveToEnterVehicleSel);
    PANEL_SPRITE(mOverheadSeenEnemySel);
    PANEL_SPRITE(mOverheadSentRadioMessageSel);
    PANEL_SPRITE(mOverheadAttackSel);
    PANEL_SPRITE(mOverheadDeadSel);
    PANEL_SPRITE(mOverheadGuardAreaSel);
    PANEL_SPRITE(mOverheadDefendSel);
    PANEL_SPRITE(mOverheadMoveToRepairPickupSel);
    PANEL_SPRITE(mOverheadNonActiveSel);
    PANEL_SPRITE(mOverheadInMGNSel);
    PANEL_SPRITE(mOverheadInCPSel);
    PANEL_SPRITE(mOverheadGoingToMGNSel);
    PANEL_SPRITE(mOverheadGoingToCPSel);
    static cPropertyGroupEnd sOverHeadIconsEnd;
    PANEL_SPRITE(mWarningBackground);
    PANEL_SPRITE(mMissileWarning);
    PANEL_SPRITE(mTorpedoWarning);
    PANEL_SPRITE(mEnemyTagIdentifier);
    PANEL_SPRITE(mEnemyStatusBarIdentifier);
    PANEL_SPRITE(mHealthBar);
    PANEL_SPRITE(mHealthBgnd);
    PANEL_SPRITE(mUnitIDTextBox);
    PANEL_SPRITE(mEnemyHealthBar);
    PANEL_SPRITE(mEnemyHealthBgnd);
    PANEL_SPRITE(mEnemyUnitIDTextBox);
    PANEL_SPRITE(mUnitIconBox_WF);
    PANEL_SPRITE(mUnitIconBox_XY);
    PANEL_SPRITE(mUnitIconBox_TT);
    PANEL_SPRITE(mUnitIconBox_SE);
    PANEL_SPRITE(mUnitIconBox_UW);
    PANEL_SPRITE(mUnitIconBox_AI);
    PANEL_SPRITE(mBuildingIconBox);
    PANEL_SPRITE(mVehicleOccupantIconBox1);
    PANEL_SPRITE(mPlayerUnitIconBox_WF);
    PANEL_SPRITE(mPlayerUnitIconBox_XY);
    PANEL_SPRITE(mPlayerUnitIconBox_TT);
    PANEL_SPRITE(mPlayerUnitIconBox_SE);
    PANEL_SPRITE(mPlayerUnitIconBox_UW);
    PANEL_SPRITE(mPlayerUnitIconBox_AI);
    PANEL_SPRITE(mSelectedUnitIconBox_WF);
    PANEL_SPRITE(mSelectedUnitIconBox_XY);
    PANEL_SPRITE(mSelectedUnitIconBox_TT);
    PANEL_SPRITE(mSelectedUnitIconBox_SE);
    PANEL_SPRITE(mSelectedUnitIconBox_UW);
    PANEL_SPRITE(mSelectedUnitIconBox_AI);
    PANEL_SPRITE(mUnitIconBoxExpanded);
    PANEL_SPRITE(mUnitIconBoxExpandedTop);
    PANEL_SPRITE(mRadio);
    PANEL_SPRITE(mAdvWeaponPower);
    PANEL_SPRITE(mAdvWeaponPowerBgnd);
    PANEL_SPRITE(mBuildingIconGlow);
    PANEL_SPRITE(mStackSelectedHighlight);
    PANEL_SPRITE(mFacilityIDTab);

    static cPropertyGroup sControlButtons(cFxString("ControlButtons"), DESCRIPTION("Controller"), &cPanelSprites::sClass);
    PANEL_SPRITE(mAButton);
    PANEL_SPRITE(m1Button);
    PANEL_SPRITE(mBButton);
    PANEL_SPRITE(mXButton);
    PANEL_SPRITE(mYButton);
    PANEL_SPRITE(mCStick);
    PANEL_SPRITE(mAnalogStick);
    PANEL_SPRITE(mZButton);
    PANEL_SPRITE(mDPad);
    PANEL_SPRITE(mLTrigger);
    PANEL_SPRITE(mRTrigger);
    PANEL_SPRITE(mStartButton);
    PANEL_SPRITE(mDPadLR);
    PANEL_SPRITE(mDPadDown);
    static cPropertyGroupEnd sControlButtonsEnd;

    static cPropertyGroup sScreens(cFxString("Screens"), DESCRIPTION("Screens"), &cPanelSprites::sClass);
    PANEL_SPRITE(mPauseScreenController);
    PANEL_SPRITE(mPauseScreenLTrigger);
    PANEL_SPRITE(mPauseScreenRTrigger);
    PANEL_SPRITE(mPauseScreenZButton);
    PANEL_SPRITE(mPauseScreenLStick);
    PANEL_SPRITE(mPauseScreenDPad);
    PANEL_SPRITE(mPauseScreenCStick);
    PANEL_SPRITE(mPauseScreenXButton);
    PANEL_SPRITE(mPauseScreenYButton);
    PANEL_SPRITE(mPauseScreenAButton);
    PANEL_SPRITE(mPauseScreenBButton);
    PANEL_SPRITE(mPauseScreenPlusButton);
    PANEL_SPRITE(mPauseScreenBigButton);
    PANEL_SPRITE(mPauseScreenBigButtonHighlight);
    PANEL_SPRITE(mPauseScreenControllerOverlay);
    PANEL_SPRITE(mPauseScreenObjectivesOverlay);
    PANEL_SPRITE(mPauseScreenCOLogOverlay);
    PANEL_SPRITE(mPauseScreenSeparator);
    PANEL_SPRITE(mResultsScreenBgnd);
    PANEL_SPRITE(mResultsScreenRankA);
    PANEL_SPRITE(mResultsScreenRankB);
    PANEL_SPRITE(mResultsScreenRankC);
    PANEL_SPRITE(mResultsScreenRankS);
    PANEL_SPRITE(mObjectivesStarPrimary);
    PANEL_SPRITE(mObjectivesStarSecondary);
    PANEL_SPRITE(mObjectivesStarComplete);
    PANEL_SPRITE(mObjectivesBckLeft);
    PANEL_SPRITE(mObjectivesBckLeftHighlighted);
    PANEL_SPRITE(mObjectivesBckRight);
    PANEL_SPRITE(mObjectivesBckRightHighlighted);
    PANEL_SPRITE(mObjectivesBckMiddle);
    PANEL_SPRITE(mObjectivesBckMiddleHighlighted);
    PANEL_SPRITE(mObjectivesTitleBarLeft);
    PANEL_SPRITE(mObjectivesTitleBarRight);
    PANEL_SPRITE(mObjectivesTitleBarMiddle);
    PANEL_SPRITE(mSummaryUpArrow);
    PANEL_SPRITE(mSummaryUpArrowHighlighted);
    PANEL_SPRITE(mSummaryDownArrow);
    PANEL_SPRITE(mSummaryDownArrowHighlighted);
    PANEL_SPRITE(mSummaryBGLeft);
    PANEL_SPRITE(mSummaryBGRight);
    PANEL_SPRITE(mSummaryBGMiddle);
    PANEL_SPRITE(mSummaryBGHighlightLeft);
    PANEL_SPRITE(mSummaryBGHighlightRight);
    PANEL_SPRITE(mControllerBGDpadLeft);
    PANEL_SPRITE(mControllerBGDpadRight);
    PANEL_SPRITE(mControllerBGDpadMiddle);
    PANEL_SPRITE(mMapControlsSprite);
    PANEL_SPRITE(mMapFacingDirection);
    PANEL_SPRITE(mMapControlsToggleInvert);
    PANEL_SPRITE(mMapSummaryBackground);
    PANEL_SPRITE(mPauseIconButtonBckLeft);
    PANEL_SPRITE(mPauseIconButtonBckMiddle);
    PANEL_SPRITE(mPauseIconButtonBckRight);
    PANEL_SPRITE(mPauseIconButtonBckHighlightLeft);
    PANEL_SPRITE(mPauseIconButtonBckHighlightMiddle);
    PANEL_SPRITE(mPauseIconButtonBckHighlightRight);
    PANEL_SPRITE(mPauseIconButtonQuitWhiteFlag);
    PANEL_SPRITE(mPauseMenuToggleFrameLeft);
    PANEL_SPRITE(mPauseMenuToggleFrameMiddle);
    PANEL_SPRITE(mPauseMenuToggleFrameRight);
    PANEL_SPRITE(mPauseMenuToggleOptionUnselected);
    PANEL_SPRITE(mPauseMenuToggleOptionChecked);
    PANEL_SPRITE(mPauseMenuToggleOptionHighlighted);
    PANEL_SPRITE(mPauseControlsFreelookOverlayNarrow);
    PANEL_SPRITE(mPauseControlsFreelookOverlayWide);
    static cPropertyGroupEnd sScreensEnd;
    PANEL_SPRITE(mGroundDecal);
    PANEL_SPRITE(mCoverDecal);
    PANEL_SPRITE(mRadarBackground);
    PANEL_SPRITE(mDeathCross);

    static cPropertyGroup sCOBox(cFxString("COBox"), DESCRIPTION("c/o Box"), &cPanelSprites::sClass);
    PANEL_SPRITE(mCOBoxLeftSide);
    PANEL_SPRITE(mCOBoxLeftSideHigh);
    PANEL_SPRITE(mCOBoxRightSide);
    PANEL_SPRITE(mCOBoxRightSideHigh);
    PANEL_SPRITE(mCOBoxMiddle);
    PANEL_SPRITE(mCOBoxMiddleHigh);
    PANEL_SPRITE(mCOLightening);
    PANEL_SPRITE(mCOBoxObjectiveLeft);
    PANEL_SPRITE(mCOBoxObjectiveMiddle);
    PANEL_SPRITE(mCOBoxObjectiveRight);
    PANEL_SPRITE(mCOBoxObjectiveLeftHighlight);
    PANEL_SPRITE(mCOBoxObjectiveMiddleHighlight);
    PANEL_SPRITE(mCOBoxObjectiveRightHighlight);
    PANEL_SPRITE(mSkirmishNameBackgroundLeft);
    PANEL_SPRITE(mSkirmishNameBackgroundMiddle);
    PANEL_SPRITE(mSkirmishNameBackgroundRight);
    PANEL_SPRITE(mSkirmishScoreBackgroundLeft);
    PANEL_SPRITE(mSkirmishScoreBackgroundMiddle);
    PANEL_SPRITE(mSkirmishScoreBackgroundRight);
    static cPropertyGroupEnd sCOBoxEnd;

    static cPropertyGroup sMapBorders(cFxString("MapBorders"), DESCRIPTION("Map Borders"), &cPanelSprites::sClass);
    PANEL_SPRITE(mMapBorderTL);
    PANEL_SPRITE(mMapBorderTR);
    PANEL_SPRITE(mMapBorderBL);
    PANEL_SPRITE(mMapBorderBR);
    PANEL_SPRITE(mMapBorderTop);
    PANEL_SPRITE(mMapBorderBottom);
    PANEL_SPRITE(mMapBorderLeft);
    PANEL_SPRITE(mMapBorderRight);
    PANEL_SPRITE(mMapBackground);
    PANEL_SPRITE(mMapTab);
    static cPropertyGroupEnd sMapBordersEnd;

    static cPropertyGroup sTimer(cFxString("Timer"), DESCRIPTION("Timer"), &cPanelSprites::sClass);
    PANEL_SPRITE(mTimerBackground_WF);
    PANEL_SPRITE(mTimerBackground_XY);
    PANEL_SPRITE(mTimerBackground_TT);
    PANEL_SPRITE(mTimerBackground_SE);
    PANEL_SPRITE(mTimerBackground_UW);
    PANEL_SPRITE(mTimerBackground_AI);
    PANEL_SPRITE(mTimer0);
    PANEL_SPRITE(mTimer1);
    PANEL_SPRITE(mTimer2);
    PANEL_SPRITE(mTimer3);
    PANEL_SPRITE(mTimer4);
    PANEL_SPRITE(mTimer5);
    PANEL_SPRITE(mTimer6);
    PANEL_SPRITE(mTimer7);
    PANEL_SPRITE(mTimer8);
    PANEL_SPRITE(mTimer9);
    PANEL_SPRITE(mTimerColon);
    static cPropertyGroupEnd sTimerEnd;

    static cPropertyGroup sPauseControllerScreen(cFxString("PauseControllerScreen"), DESCRIPTION("PauseControllerScreen"), &cPanelSprites::sClass);
    PANEL_SPRITE(mControllerSprite);
    static cPropertyGroupEnd sPauseControllerScreenEnd;

    static cPropertyGroup sArmyIcons(cFxString("ArmyIcons"), DESCRIPTION("Army Icons"), &cPanelSprites::sClass);
    PANEL_SPRITE(mArmyIconWesternFRontier);
    PANEL_SPRITE(mArmyIconXylvanian);
    PANEL_SPRITE(mArmyIconTundranTerritories);
    PANEL_SPRITE(mArmyIconSolarEmpire);
    PANEL_SPRITE(mArmyIconUnderworld);
    PANEL_SPRITE(mArmyIconAngloIsles);
    PANEL_SPRITE(mArmyIconMultipleArmies);
    PANEL_SPRITE(mMultipleArmiesBackground);
    PANEL_SPRITE(mMultipleArmiesBackgroundSel);
    static cPropertyGroupEnd sArmyIconsEnd;

    static cPropertyGroup sNotificationIcons(cFxString("NotificationIcons"), DESCRIPTION("Notification Icons"), &cPanelSprites::sClass);
    PANEL_SPRITE(mNotificationPauseAccept);
    PANEL_SPRITE(mNotificationPauseCancel);
    PANEL_SPRITE(mDeadCameraIcon);
    static cPropertyGroupEnd sNotificationIconsEnd;

    static cPropertyGroup sControllerScreenLines(cFxString("ControllerScreenLines"), DESCRIPTION("Controller Screen Lines"), &cPanelSprites::sClass);
    PANEL_SPRITE(mControllerScreenLine0);
    PANEL_SPRITE(mControllerScreenLine1);
    PANEL_SPRITE(mControllerScreenLine2);
    PANEL_SPRITE(mControllerScreenLine3);
    PANEL_SPRITE(mControllerScreenLine4);
    PANEL_SPRITE(mControllerScreenLine5);
    PANEL_SPRITE(mControllerScreenLine6);
    PANEL_SPRITE(mControllerScreenLine7);
    PANEL_SPRITE(mControllerScreenLine8);
    PANEL_SPRITE(mControllerScreenLine9);
    PANEL_SPRITE(mControllerScreenLine10);
    PANEL_SPRITE(mControllerScreenLine11);
    PANEL_SPRITE(mControllerScreenLine12);
    PANEL_SPRITE(mControllerScreenLine13);
    PANEL_SPRITE(mControllerScreenLine14);
    PANEL_SPRITE(mControllerScreenLine15);
    PANEL_SPRITE(mControllerScreenLine16);
    static cPropertyGroupEnd sControllerScreenLinesEnd;
}

inline cPanelSpritesRegistrar::cPanelSpritesRegistrar() {
    registerPanelSpritesProperties();
}
