// Reflected class. The tuning values of the
// HUD (colours, positions, scales, the controller screen texts). Every member carries the name it is registered under;
// sVectorXZ members are sVec2 here (two floats, the code reads them as x / y).
#ifndef GAME_CHUDVARIABLES_H
#define GAME_CHUDVARIABLES_H

#include "game/cEntity.h"
#include "game/version.h"
#include "game/cReticuleState.h"
#include "game/net/sVec2.h"
#include "game/sU8Color.h"

class cHUD;
struct cObjectCreateArgs;
class cTypeList;
class cTequilaEffect;

// The reflected enums "eTextJustification" and "eMPTextMode"
enum eTextJustification {
    JUSTIFY_LEFT = 0,
    JUSTIFY_RIGHT = 1,
    JUSTIFY_CENTRE = 2
};

enum eMPTextMode {
    MPTEXTMODE_BOTH = 0,
    MPTEXTMODE_SP = 1,
    MPTEXTMODE_MP = 2,
    MPTEXTMODE_MP_COOP = 3
};

class cHUDVariables : public cEntity {
public:
    REFLECT_DECLARE(cHUDVariables)
    static cTypeList sBaseTypes;

    cHUDVariables();
    virtual ~cHUDVariables();
    virtual void onLevelLoaded();

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();
    void setDefaults();                                         // the constructor's first step
    void setPosition(sVec2* position, f32 x, f32 y);
    void setColour(sU8Color* colour, u8 r, u8 g, u8 b, u8 a);
#if BUILD_VERSION >= BW2_EU
    void layoutControllerScreenText();                          // EU
    void setControllerScreenText(int index, f32 x, f32 y, s32 just);   // EU
#if BUILD_VERSION >= BW2_JP
    void setControllerScreenLinePos(int index, f32 x, f32 y);          // JP
#endif
#endif

  cHUD* mpHud;                                       // cHUD::onLevelLoaded stores the HUD here
  sU8Color mNonSelectedGreen;
  sU8Color mMidGrey;
  sU8Color mYellow;
  sU8Color mMagenta;                                // not registered; setDefaults sets it (0xFF, 0, 0xFF, 0xFF)
  sU8Color mNonBleedingRed;
  sU8Color mTextColour;
  sU8Color mEnemyTextColour;
  sU8Color mWFRadarColour;
  sU8Color mXYRadarColour;
  sU8Color mTURadarColour;
  sU8Color mSERadarColour;
  sU8Color mUWRadarColour;
  sU8Color mNuetralRadarColour;
  sU8Color mAGRadarColour;
  sU8Color mWFHealthBarColour;
  sU8Color mXYHealthBarColour;
  sU8Color mTUHealthBarColour;
  sU8Color mSEHealthBarColour;
  sU8Color mUWHealthBarColour;
  sU8Color mNuetralHealthBarColour;
  sU8Color mAGHealthBarColour;
  sU8Color mWFTextColour;
  sU8Color mXYTextColour;
  sU8Color mTUTextColour;
  sU8Color mSETextColour;
  sU8Color mUWTextColour;
  sU8Color mNuetralTextColour;
  sU8Color mAGTextColour;
  sU8Color mWFBckGrndColour;
  sU8Color mXYBckGrndColour;
  sU8Color mTUBckGrndColour;
  sU8Color mSEBckGrndColour;
  sU8Color mUWBckGrndColour;
  sU8Color mNuetralBckGrndColour;
  sU8Color mAGBckGrndColour;
  sVec2 mOverHeadSpriteOffset;
  sVec2 mOverHeadSpriteScale;
  sVec2 mCBScreenPos;
  sVec2 mCBOffScreenPos;
  sVec2 mCBSpacing;
  f32 mCBTime;
  f32 mCBStackTime;
  sVec2 mCBPlayerScreenPos;
  sVec2 mCBPlayerIconScale;
  sVec2 mCBPlayerIconScaleSel;
  sVec2 mCBBuildingScreenPos;
  sVec2 mCBBuildingSpacing;
  sVec2 mCBFormationScreenPos;
  sVec2 mCBStackPos;
  sVec2 mCBStackSpacing;
  sVec2 mCBPlayerStackPos;
  sVec2 mCBPlayerStackSpacing;
  sVec2 mCBPlayerHealthPos;
  sVec2 mCBPlayerHealthScale;
  sVec2 mCBStackIconScale;
  sVec2 mCBStackIconScaleSelected;
  sVec2 mCBStackBoxScale;
  sVec2 mCBPlayerStackBoxScale;
  sU8Color mCBStackIconSelected;
  sU8Color mCBStackIconNormal;
  sU8Color mCBStackIconKnockedBack;
  sU8Color mCBStackBoxSelected;
  sU8Color mCBStackBoxNormal;
  sU8Color mCBStackDeathCross;
  sVec2 mBStackItemIconScale;
  sVec2 mBStackItemIconScaleSel;
  sVec2 mBStackItemHealthPos;
  sVec2 mBStackItemHealthScale;
  sVec2 mBStackItemHealthScaleSel;
  sVec2 mBStackItemStatusPos;
  sVec2 mBStackItemStatusScale;
  sVec2 mBStackItemStatusScaleSel;
  sU8Color mBStackItemNormalColour;
  sU8Color mBStackItemSelectedColour;
  sVec2 mBPStackItemIconScale;
  sVec2 mBPStackItemIconScaleSel;
  sVec2 mBPStackItemHealthPos;
  sVec2 mBPStackItemHealthScale;
  sVec2 mBPStackItemHealthScaleSel;
  sVec2 mBPStackItemStatusPos;
  sVec2 mBPStackItemStatusScale;
  sVec2 mBPStackItemStatusScaleSel;
  s32 mShowRadar;                                    // eBoolean
  sVec2 mRadarScreenPos;
  sVec2 mRadarScreenSize;
  sVec2 mLeftSidePos;
  sVec2 mLeftSideScale;
  sVec2 mRightSidePos;
  sVec2 mRightSideScale;
  sVec2 mMiddlePos;
  sVec2 mMiddleScale;
  sVec2 mTextPos;
  sVec2 mCommanderPos;
  sVec2 mLighteningPos;
  sVec2 mLighteningScale;
  sVec2 mTmpPos;
  sVec2 mTmpScale;
  sVec2 mControllerScreenSpriteOffset;
  sVec2 mPauseNotificationPos;
  f32 mPauseNotificationScale;
  sVec2 mControllerScreenTextPosFake0;
  sVec2 mControllerScreenTextPosFake1;
  sVec2 mControllerScreenTextPosFake2;
  sVec2 mControllerScreenTextPosFake3;
  sVec2 mControllerScreenTextPosFake4;
  sVec2 mControllerScreenTextPosFake5;
  sVec2 mControllerScreenTextPosFake6;
  sVec2 mControllerScreenTextPosFake7;
  sVec2 mControllerScreenTextPosFake8;
  sVec2 mControllerScreenTextPosFake9;
  sVec2 mControllerScreenTextPosFake10;
  sVec2 mControllerScreenTextPosFake11;
  sVec2 mControllerScreenTextPosFake12;
  sVec2 mControllerScreenTextPosFake13;
  sVec2 mControllerScreenTextPosFake14;
  sVec2 mControllerScreenTextPosFake15;
  sVec2 mControllerScreenTextPosFake16;
  s32 mControllerScreenTextJustFake0;                // eTextJustification
  s32 mControllerScreenTextJustFake1;                // eTextJustification
  s32 mControllerScreenTextJustFake2;                // eTextJustification
  s32 mControllerScreenTextJustFake3;                // eTextJustification
  s32 mControllerScreenTextJustFake4;                // eTextJustification
  s32 mControllerScreenTextJustFake5;                // eTextJustification
  s32 mControllerScreenTextJustFake6;                // eTextJustification
  s32 mControllerScreenTextJustFake7;                // eTextJustification
  s32 mControllerScreenTextJustFake8;                // eTextJustification
  s32 mControllerScreenTextJustFake9;                // eTextJustification
  s32 mControllerScreenTextJustFake10;               // eTextJustification
  s32 mControllerScreenTextJustFake11;               // eTextJustification
  s32 mControllerScreenTextJustFake12;               // eTextJustification
  s32 mControllerScreenTextJustFake13;               // eTextJustification
  s32 mControllerScreenTextJustFake14;               // eTextJustification
  s32 mControllerScreenTextJustFake15;               // eTextJustification
  s32 mControllerScreenTextJustFake16;               // eTextJustification
  s32 mControllerScreenTextIndexFake0;
  s32 mControllerScreenTextIndexFake1;
  s32 mControllerScreenTextIndexFake2;
  s32 mControllerScreenTextIndexFake3;
  s32 mControllerScreenTextIndexFake4;
  s32 mControllerScreenTextIndexFake5;
  s32 mControllerScreenTextIndexFake6;
  s32 mControllerScreenTextIndexFake7;
  s32 mControllerScreenTextIndexFake8;
  s32 mControllerScreenTextIndexFake9;
  s32 mControllerScreenTextIndexFake10;
  s32 mControllerScreenTextIndexFake11;
  s32 mControllerScreenTextIndexFake12;
  s32 mControllerScreenTextIndexFake13;
  s32 mControllerScreenTextIndexFake14;
  s32 mControllerScreenTextIndexFake15;
  s32 mControllerScreenTextIndexFake16;
  s32 mGVControllerScreenTextIndexFake0;
  s32 mGVControllerScreenTextIndexFake1;
  s32 mGVControllerScreenTextIndexFake2;
  s32 mGVControllerScreenTextIndexFake3;
  s32 mGVControllerScreenTextIndexFake4;
  s32 mGVControllerScreenTextIndexFake5;
  s32 mGVControllerScreenTextIndexFake6;
  s32 mGVControllerScreenTextIndexFake7;
  s32 mGVControllerScreenTextIndexFake8;
  s32 mGVControllerScreenTextIndexFake9;
  s32 mGVControllerScreenTextIndexFake10;
  s32 mGVControllerScreenTextIndexFake11;
  s32 mGVControllerScreenTextIndexFake12;
  s32 mGVControllerScreenTextIndexFake13;
  s32 mGVControllerScreenTextIndexFake14;
  s32 mGVControllerScreenTextIndexFake15;
  s32 mGVControllerScreenTextIndexFake16;
  s32 mAVControllerScreenTextIndexFake0;
  s32 mAVControllerScreenTextIndexFake1;
  s32 mAVControllerScreenTextIndexFake2;
  s32 mAVControllerScreenTextIndexFake3;
  s32 mAVControllerScreenTextIndexFake4;
  s32 mAVControllerScreenTextIndexFake5;
  s32 mAVControllerScreenTextIndexFake6;
  s32 mAVControllerScreenTextIndexFake7;
  s32 mAVControllerScreenTextIndexFake8;
  s32 mAVControllerScreenTextIndexFake9;
  s32 mAVControllerScreenTextIndexFake10;
  s32 mAVControllerScreenTextIndexFake11;
  s32 mAVControllerScreenTextIndexFake12;
  s32 mAVControllerScreenTextIndexFake13;
  s32 mAVControllerScreenTextIndexFake14;
  s32 mAVControllerScreenTextIndexFake15;
  s32 mAVControllerScreenTextIndexFake16;
  s32 mWVControllerScreenTextIndexFake0;
  s32 mWVControllerScreenTextIndexFake1;
  s32 mWVControllerScreenTextIndexFake2;
  s32 mWVControllerScreenTextIndexFake3;
  s32 mWVControllerScreenTextIndexFake4;
  s32 mWVControllerScreenTextIndexFake5;
  s32 mWVControllerScreenTextIndexFake6;
  s32 mWVControllerScreenTextIndexFake7;
  s32 mWVControllerScreenTextIndexFake8;
  s32 mWVControllerScreenTextIndexFake9;
  s32 mWVControllerScreenTextIndexFake10;
  s32 mWVControllerScreenTextIndexFake11;
  s32 mWVControllerScreenTextIndexFake12;
  s32 mWVControllerScreenTextIndexFake13;
  s32 mWVControllerScreenTextIndexFake14;
  s32 mWVControllerScreenTextIndexFake15;
  s32 mWVControllerScreenTextIndexFake16;
  s32 mMPOnlyControllerScreenTextFake0;              // eMPTextMode
  s32 mMPOnlyControllerScreenTextFake1;              // eMPTextMode
  s32 mMPOnlyControllerScreenTextFake2;              // eMPTextMode
  s32 mMPOnlyControllerScreenTextFake3;              // eMPTextMode
  s32 mMPOnlyControllerScreenTextFake4;              // eMPTextMode
  s32 mMPOnlyControllerScreenTextFake5;              // eMPTextMode
  s32 mMPOnlyControllerScreenTextFake6;              // eMPTextMode
  s32 mMPOnlyControllerScreenTextFake7;              // eMPTextMode
  s32 mMPOnlyControllerScreenTextFake8;              // eMPTextMode
  s32 mMPOnlyControllerScreenTextFake9;              // eMPTextMode
  s32 mMPOnlyControllerScreenTextFake10;             // eMPTextMode
  s32 mMPOnlyControllerScreenTextFake11;             // eMPTextMode
  s32 mMPOnlyControllerScreenTextFake12;             // eMPTextMode
  s32 mMPOnlyControllerScreenTextFake13;             // eMPTextMode
  s32 mMPOnlyControllerScreenTextFake14;             // eMPTextMode
  s32 mMPOnlyControllerScreenTextFake15;             // eMPTextMode
  s32 mMPOnlyControllerScreenTextFake16;             // eMPTextMode
  sVec2 mControllerScreenLinePosFake0;
  sVec2 mControllerScreenLinePosFake1;
  sVec2 mControllerScreenLinePosFake2;
  sVec2 mControllerScreenLinePosFake3;
  sVec2 mControllerScreenLinePosFake4;
  sVec2 mControllerScreenLinePosFake5;
  sVec2 mControllerScreenLinePosFake6;
  sVec2 mControllerScreenLinePosFake7;
  sVec2 mControllerScreenLinePosFake8;
  sVec2 mControllerScreenLinePosFake9;
  sVec2 mControllerScreenLinePosFake10;
  sVec2 mControllerScreenLinePosFake11;
  sVec2 mControllerScreenLinePosFake12;
  sVec2 mControllerScreenLinePosFake13;
  sVec2 mControllerScreenLinePosFake14;
  sVec2 mControllerScreenLinePosFake15;
  sVec2 mControllerScreenLinePosFake16;
  sVec2 mMS_ControlSpritePos;
  sVec2 mMS_ControlTextPos[3];
  s32 mMS_ControlTextIndex[3];
  s32 mMS_ControlTextJust[3];                        // eTextJustification
  f32 mMS_ControlInitialFadeInTime;
  f32 mMS_ControlMaxAlpha;
  f32 mMS_ControlMaxAlphaTime;
  f32 mMS_ControlFinalFadeOutTime;
  f32 mMS_ControlFinalFadeOutAlpha;
  cTequilaEffect* mSendToPositionEffect;
  cReticuleState mReticuleStates[8];                 // constructs them; m_ReticuleStateData points at them
  cReticuleState* m_ReticuleStateData[8];
};

// with the byte set, moves the x of the HUD positions (cHUD::onLevelLoaded calls it once)
extern "C" void hudVariablesShiftPositionsX(cHUDVariables* variables);

#endif
