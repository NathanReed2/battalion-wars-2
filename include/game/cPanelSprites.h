// The HUD's sprites: a default sprite and 311 sprite slots, each registered under its own
// name and looked up by index (cHUD::getWidget).
#ifndef GAME_CPANELSPRITES_H
#define GAME_CPANELSPRITES_H

#include "game/cEntity.h"
#include "game/cSprite.h"

struct cObjectCreateArgs;
class cTypeList;

// The reflected enum "eSpriteIndex": slot indices of the unit and army icons
enum eSpriteIndex {
    eUnitIconStratofortress = 0x5E,
    eUnitIconBomber = 0x5F,
    eUnitIconTransport = 0x60,
    eUnitIconGunship = 0x61,
    eUnitIconFighter = 0x62,
    eUnitIconBattleStation = 0x63,
    eUnitIconAnitAir = 0x64,
    eUnitIconArtillary = 0x65,
    eUnitIconHeavyTank = 0x66,
    eUnitIconLightTank = 0x67,
    eUnitIconHeavyTransport = 0x68,
    eUnitIconLightTransport = 0x69,
    eUnitIconRecon = 0x6A,
    eUnitIconShotGun = 0x6B,
    eUnitIconVetAntiAir = 0x6C,
    eUnitIconGrenade = 0x6D,
    eUnitIconFlamer = 0x6E,
    eUnitIconVetAnitArmour = 0x6F,
    eUnitIconVetHMG = 0x70,
    eUnitIconGrunt = 0x71,
    eUnitIconBuilding = 0x72,
    eUnitIconHeadquarters = 0x73,
    eUnitIconFactory = 0x74,
    eUnitIconBarracks = 0x75,
    eUnitIconAirbase = 0x76,
    eUnitIconDocks = 0x77,
    eUnitIconRadar = 0x78,
    eNoUnitIconSet = 0x7A,
    // the map frame's slots (registered sprite names; not in the reflected enum)
    eMapBorderTL = 0xA5,
    eMapBorderTR = 0xA6,
    eMapBorderBL = 0xA7,
    eMapBorderBR = 0xA8,
    eMapBorderTop = 0xA9,
    eMapBorderBottom = 0xAA,
    eMapBorderLeft = 0xAB,
    eMapBorderRight = 0xAC,
    eMapBackground = 0xAD,
    eArmyIconWesternFrontier = 0xDA,
    eArmyIconXylvanian = 0xDB,
    eArmyIconTundranTerritories = 0xDC,
    eArmyIconSolarEmpire = 0xDD,
    eArmyIconUnderworld = 0xDE,
    eArmyIconAngloIsles = 0xDF
};

class cPanelSprites : public cEntity {
public:
    REFLECT_DECLARE(cPanelSprites)
    static cTypeList sBaseTypes;

    cPanelSprites();
    virtual ~cPanelSprites();
    virtual void onLevelLoaded();

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();
    cSprite* spriteOrDefault(int index);
    void checkControllerTextures();
    void checkTexture(cSprite* sprite, const char* textureName, const char* description);

  cSprite mDefaultSprite;         // returned for an empty slot
    union {
  cSprite* mSprites[311];
        struct {
  cSprite* mRadarDot;
  cSprite* mObjectiveRadarBlip;
  cSprite* mHumanHudMainShape;
  cSprite* mHumanHudCompassRing;   // not registered
            cSprite* mHumanHudCompassRing_WF;
  cSprite* mHumanHudCompassRing_XY;
  cSprite* mHumanHudCompassRing_TT;
  cSprite* mHumanHudCompassRing_SE;
            cSprite* mHumanHudCompassRing_UW;
  cSprite* mHumanHudCompassRing_AI;
  cSprite* mHUDRadarAlpha;
  cSprite* mCompassNorth;
            cSprite* mHudMapTarget;
  cSprite* mHudMapBubble;
  cSprite* mFriendlyRadarBlip;
  cSprite* mEnemyRadarBlip;
            cSprite* mAirUnitRadarBlip;
  cSprite* mSonarRadarBlip;
  cSprite* mRadioTransmitAnim;
  cSprite* mCoopMarkerMapIcon;
            cSprite* mOverheadCommander;
  cSprite* mOverheadCommander1;
  cSprite* mOverheadCommander2;
  cSprite* mOverheadFollowing;
            cSprite* mOverheadEmpty;
  cSprite* mOverheadMoveToPosition;
  cSprite* mOverheadMoveToHealthPickup;
  cSprite* mOverheadMoveToEnterVehicle;
  cSprite* mOverheadSeenEnemy;
  cSprite* mOverheadSentRadioMessage;
  cSprite* mOverheadAttack;
  cSprite* mOverheadDead;
  cSprite* mOverheadGuardArea;
  cSprite* mOverheadDefend;
  cSprite* mOverheadMoveToRepairPickup;
  cSprite* mOverheadNonActive;
  cSprite* mOverheadInMGN;
  cSprite* mOverheadInCP;
  cSprite* mOverheadGoingToMGN;
  cSprite* mOverheadGoingToCP;
  cSprite* mOverheadCommanderSel;
  cSprite* mOverheadCommanderSel1;
  cSprite* mOverheadCommanderSel2;
  cSprite* mOverheadFollowingSel;
  cSprite* mOverheadEmptySel;
  cSprite* mOverheadMoveToPositionSel;
  cSprite* mOverheadMoveToHealthPickupSel;
  cSprite* mOverheadMoveToEnterVehicleSel;
  cSprite* mOverheadSeenEnemySel;
  cSprite* mOverheadSentRadioMessageSel;
  cSprite* mOverheadAttackSel;
  cSprite* mOverheadDeadSel;
  cSprite* mOverheadGuardAreaSel;
  cSprite* mOverheadDefendSel;
  cSprite* mOverheadMoveToRepairPickupSel;
  cSprite* mOverheadNonActiveSel;
  cSprite* mOverheadInMGNSel;
  cSprite* mOverheadInCPSel;
  cSprite* mOverheadGoingToMGNSel;
  cSprite* mOverheadGoingToCPSel;
  cSprite* mHealthBar;
  cSprite* mHealthBgnd;
  cSprite* mUnitIDTextBox;
  cSprite* mEnemyHealthBar;
  cSprite* mEnemyHealthBgnd;
  cSprite* mEnemyUnitIDTextBox;
  cSprite* mUnitIconBox;   // not registered
  cSprite* mUnitIconBox_WF;
            cSprite* mUnitIconBox_XY;
  cSprite* mUnitIconBox_TT;
  cSprite* mUnitIconBox_SE;
  cSprite* mUnitIconBox_UW;
            cSprite* mUnitIconBox_AI;
  cSprite* mBuildingIconBox;
  cSprite* mUnitIconBoxExpanded;
  cSprite* mUnitIconBoxExpandedTop;
            cSprite* mVehicleOccupantIconBox1;
  cSprite* mPlayerUnitIconBox;   // not registered
  cSprite* mPlayerUnitIconBox_WF;
  cSprite* mPlayerUnitIconBox_XY;
            cSprite* mPlayerUnitIconBox_TT;
  cSprite* mPlayerUnitIconBox_SE;
  cSprite* mPlayerUnitIconBox_UW;
  cSprite* mPlayerUnitIconBox_AI;
            cSprite* mSelectedUnitIconBox;   // not registered
  cSprite* mSelectedUnitIconBox_WF;
  cSprite* mSelectedUnitIconBox_XY;
  cSprite* mSelectedUnitIconBox_TT;
            cSprite* mSelectedUnitIconBox_SE;
  cSprite* mSelectedUnitIconBox_UW;
  cSprite* mSelectedUnitIconBox_AI;
  cSprite* mRadio;
  cSprite* mAdvWeaponPower;
  cSprite* mAdvWeaponPowerBgnd;
  cSprite* mUnitIconStratofortress;   // not registered; index eUnitIconStratofortress
  cSprite* mUnitIconBomber;   // not registered; index eUnitIconBomber
  cSprite* mUnitIconTransport;   // not registered; index eUnitIconTransport
  cSprite* mUnitIconGunship;   // not registered; index eUnitIconGunship
  cSprite* mUnitIconFighter;   // not registered; index eUnitIconFighter
  cSprite* mUnitIconBattleStation;   // not registered; index eUnitIconBattleStation
  cSprite* mUnitIconAnitAir;   // not registered; index eUnitIconAnitAir
  cSprite* mUnitIconArtillary;   // not registered; index eUnitIconArtillary
  cSprite* mUnitIconHeavyTank;   // not registered; index eUnitIconHeavyTank
  cSprite* mUnitIconLightTank;   // not registered; index eUnitIconLightTank
  cSprite* mUnitIconHeavyTransport;   // not registered; index eUnitIconHeavyTransport
  cSprite* mUnitIconLightTransport;   // not registered; index eUnitIconLightTransport
  cSprite* mUnitIconRecon;   // not registered; index eUnitIconRecon
  cSprite* mUnitIconShotGun;   // not registered; index eUnitIconShotGun
  cSprite* mUnitIconVetAntiAir;   // not registered; index eUnitIconVetAntiAir
  cSprite* mUnitIconGrenade;   // not registered; index eUnitIconGrenade
  cSprite* mUnitIconFlamer;   // not registered; index eUnitIconFlamer
  cSprite* mUnitIconVetAnitArmour;   // not registered; index eUnitIconVetAnitArmour
  cSprite* mUnitIconVetHMG;   // not registered; index eUnitIconVetHMG
  cSprite* mUnitIconGrunt;   // not registered; index eUnitIconGrunt
  cSprite* mUnitIconBuilding;   // not registered; index eUnitIconBuilding
  cSprite* mUnitIconHeadquarters;   // not registered; index eUnitIconHeadquarters
  cSprite* mUnitIconFactory;
  cSprite* mUnitIconBarracks;
  cSprite* mUnitIconAirbase;
  cSprite* mUnitIconDocks;
  cSprite* mUnitIconRadar;   // not registered; index eUnitIconRadar
  cSprite* mUnitIconCapturePoint;
  cSprite* mNoUnitIconSet;   // not registered; index eNoUnitIconSet
  cSprite* mAButton;
  cSprite* m1Button;
  cSprite* mBButton;
  cSprite* mXButton;
  cSprite* mYButton;
  cSprite* mCStick;
  cSprite* mAnalogStick;
  cSprite* mZButton;
  cSprite* mDPad;
            cSprite* mLTrigger;
  cSprite* mRTrigger;
  cSprite* mStartButton;
  cSprite* mDPadLR;
            cSprite* mDPadDown;
  cSprite* mPauseScreenController;
  cSprite* mPauseScreenLTrigger;
  cSprite* mPauseScreenRTrigger;
            cSprite* mPauseScreenZButton;
  cSprite* mPauseScreenLStick;
  cSprite* mPauseScreenDPad;
  cSprite* mPauseScreenCStick;
            cSprite* mPauseScreenXButton;
  cSprite* mPauseScreenYButton;
  cSprite* mPauseScreenAButton;
  cSprite* mPauseScreenBButton;
            cSprite* mResultsScreenBgnd;
  cSprite* mResultsScreenRankA;
  cSprite* mResultsScreenRankB;
  cSprite* mResultsScreenRankC;
            cSprite* mResultsScreenRankS;
  cSprite* mGroundDecal;
  cSprite* mRadarBackground;
  cSprite* mDeathCross;
  cSprite* mCoverDecal;
  cSprite* mReticuleHealthBar;
  cSprite* mCOBoxLeftSide;
  cSprite* mCOBoxLeftSideHigh;
  cSprite* mCOBoxRightSide;
  cSprite* mCOBoxRightSideHigh;
  cSprite* mCOBoxMiddle;
  cSprite* mCOBoxMiddleHigh;
  cSprite* mCOLightening;
  cSprite* mMapBorderTL;
  cSprite* mMapBorderTR;
  cSprite* mMapBorderBL;
  cSprite* mMapBorderBR;
  cSprite* mMapBorderTop;
  cSprite* mMapBorderBottom;
  cSprite* mMapBorderLeft;
  cSprite* mMapBorderRight;
  cSprite* mMapBackground;
  cSprite* mMapTab;
  cSprite* mAllArmyIcon;
  cSprite* mObjectivesStarPrimary;
  cSprite* mObjectivesStarSecondary;
  cSprite* mObjectivesStarComplete;
  cSprite* mSummaryUpArrow;
  cSprite* mSummaryDownArrow;
  cSprite* mSummaryBGLeft;
  cSprite* mSummaryBGRight;
  cSprite* mSummaryBGMiddle;
  cSprite* mSummaryBGHighlightLeft;
  cSprite* mSummaryBGHighlightRight;
  cSprite* mControllerBGDpadLeft;
  cSprite* mControllerBGDpadMiddle;
  cSprite* mControllerBGDpadRight;
  cSprite* mObjectivesBckLeft;
  cSprite* mObjectivesBckRight;
  cSprite* mObjectivesBckMiddle;
  cSprite* mTimerBackground;   // not registered
  cSprite* mTimerBackground_WF;
  cSprite* mTimerBackground_XY;
  cSprite* mTimerBackground_TT;
            cSprite* mTimerBackground_SE;
  cSprite* mTimerBackground_UW;
  cSprite* mTimerBackground_AI;
  cSprite* mTimer0;
            cSprite* mTimer1;
  cSprite* mTimer2;
  cSprite* mTimer3;
  cSprite* mTimer4;
            cSprite* mTimer5;
  cSprite* mTimer6;
  cSprite* mTimer7;
  cSprite* mTimer8;
            cSprite* mTimer9;
  cSprite* mTimerColon;
  cSprite* mControllerSprite;
  cSprite* mMapControlsSprite;
            cSprite* mMapFacingDirection;
  cSprite* mMapControlsToggleInvert;
  cSprite* mMapSummaryBackground;
  cSprite* mBuildingIconGlow;
            cSprite* mStackSelectedHighlight;
  cSprite* mFacilityIDTab;
  cSprite* mArmyIconWesternFRontier;
  cSprite* mArmyIconXylvanian;
  cSprite* mArmyIconTundranTerritories;
  cSprite* mArmyIconSolarEmpire;
  cSprite* mArmyIconUnderworld;
  cSprite* mArmyIconAngloIsles;
  cSprite* mArmyIconMultipleArmies;
  cSprite* mMultipleArmiesBackground;
  cSprite* mMultipleArmiesBackgroundSel;
  cSprite* mNotificationPauseAccept;
  cSprite* mNotificationPauseCancel;
  cSprite* mEnemyTagIdentifier;
  cSprite* mEnemyStatusBarIdentifier;
  cSprite* mRadarGroundVehicle;
  cSprite* mRadarPlane;
  cSprite* mRadarChopper;
  cSprite* mRadarInfantry;
  cSprite* mRadarBoat;
  cSprite* mRadarSub;
  cSprite* mRadarFactory;
  cSprite* mRadarBarracks;
  cSprite* mRadarAirBase;
  cSprite* mRadarPort;
  cSprite* mRadarHeadquarters;
  cSprite* mRadarMobileSpawnPoint;
  cSprite* mRadarGunNest;
  cSprite* mRadarViewCone;
  cSprite* mRadarAntennae;
  cSprite* mRadarSkyline;
  cSprite* mRadarExplosion;
  cSprite* mControllerScreenLine0;
  cSprite* mControllerScreenLine1;
  cSprite* mControllerScreenLine2;
  cSprite* mControllerScreenLine3;
  cSprite* mControllerScreenLine4;
  cSprite* mControllerScreenLine5;
  cSprite* mControllerScreenLine6;
  cSprite* mControllerScreenLine7;
  cSprite* mControllerScreenLine8;
  cSprite* mControllerScreenLine9;
  cSprite* mControllerScreenLine10;
  cSprite* mControllerScreenLine11;
            cSprite* mControllerScreenLine12;
  cSprite* mControllerScreenLine13;
  cSprite* mControllerScreenLine14;
  cSprite* mControllerScreenLine15;
            cSprite* mControllerScreenLine16;
  cSprite* mSummaryUpArrowHighlighted;
  cSprite* mSummaryDownArrowHighlighted;
  cSprite* mObjectivesBckLeftHighlighted;
            cSprite* mObjectivesBckRightHighlighted;
  cSprite* mObjectivesBckMiddleHighlighted;
  cSprite* mObjectivesTitleBarLeft;
  cSprite* mObjectivesTitleBarRight;
            cSprite* mObjectivesTitleBarMiddle;
  cSprite* mDeadCameraIcon;
  cSprite* mCOBoxObjectiveLeft;
  cSprite* mCOBoxObjectiveMiddle;
            cSprite* mCOBoxObjectiveRight;
  cSprite* mCOBoxObjectiveLeftHighlight;
  cSprite* mCOBoxObjectiveMiddleHighlight;
  cSprite* mCOBoxObjectiveRightHighlight;
            cSprite* mPauseScreenPlusButton;
  cSprite* mPauseScreenBigButton;
  cSprite* mPauseScreenBigButtonHighlight;
  cSprite* mPauseScreenControllerOverlay;
  cSprite* mPauseScreenObjectivesOverlay;
  cSprite* mPauseScreenCOLogOverlay;
  cSprite* mPauseScreenSeparator;
  cSprite* mSkirmishNameBackgroundLeft;
  cSprite* mSkirmishNameBackgroundMiddle;
  cSprite* mSkirmishNameBackgroundRight;
  cSprite* mSkirmishScoreBackgroundLeft;
  cSprite* mSkirmishScoreBackgroundMiddle;
  cSprite* mSkirmishScoreBackgroundRight;
  cSprite* mPauseIconButtonBckLeft;
  cSprite* mPauseIconButtonBckMiddle;
  cSprite* mPauseIconButtonBckRight;
  cSprite* mPauseIconButtonBckHighlightLeft;
  cSprite* mPauseIconButtonBckHighlightMiddle;
  cSprite* mPauseIconButtonBckHighlightRight;
  cSprite* mPauseIconButtonQuitWhiteFlag;
  cSprite* mPauseMenuToggleFrameLeft;
  cSprite* mPauseMenuToggleFrameMiddle;
  cSprite* mPauseMenuToggleFrameRight;
  cSprite* mPauseMenuToggleOptionUnselected;
  cSprite* mPauseMenuToggleOptionChecked;
  cSprite* mPauseMenuToggleOptionHighlighted;
  cSprite* mPauseControlsFreelookOverlayNarrow;
  cSprite* mPauseControlsFreelookOverlayWide;
  cSprite* mWarningBackground;
  cSprite* mMissileWarning;
  cSprite* mTorpedoWarning;
        };
    };
};

#endif
