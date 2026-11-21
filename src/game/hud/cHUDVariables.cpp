// cReticuleState and cHUDVariables (layouts in game/cReticuleState.h, game/cHUDVariables.h): reflection, the HUD's
// default tuning values, and the static initialiser.
#include "game/cReticuleState.h"
#include "game/cHUDVariables.h"
#include "game/net/cGame.h"
#include "game/cWriter.h"
#include "game/cFxStringBuf.h"
#include "game/cMemTag.h"
#include "game/cObjectCreateArgs.h"
#include "game/cReflectionManager.h"
#include "game/cClassDescriptor.h"
#include "game/ReflectClass.h"
#include "game/ReflectObject.h"
#include "game/cEnumDescriptor.h"
#include "game/cSU8ColorPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cSVectorXZPropertyDef.h"
#include "game/cSInt32PropertyDef.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cTequilaEffectResource.h"
#include "game/cPropertyGroup.h"

extern u8 gWideScreen;                     // wide screen
extern cHUDVariables* gHUDVariables;         // hudTargetMarker
extern cHUDVariables* gHUDVariablesInstance;         // cHUDMap

extern const f32 sCommandBarRowOffset;

void cReticuleState::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cReticuleState::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cReticuleState::create(const cObjectCreateArgs* args) {
    cReticuleState* object = new (gReflectedTag, getPool()) cReticuleState;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cReticuleState::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cBase::isKindOf(descriptor);
}

REFLECT_RESOLVE(cReticuleState, cBase)

const cClassDescriptor* cReticuleState::getClass() const {
    return &sClass;
}

const cFxString* cReticuleState::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cReticuleState, cBase)

void cHUDVariables::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cHUDVariables::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cHUDVariables::create(const cObjectCreateArgs* args) {
    cHUDVariables* object = new (gReflectedTag, getPool()) cHUDVariables;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cHUDVariables::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cEntity::isKindOf(descriptor);
}

REFLECT_RESOLVE(cHUDVariables, cEntity)

const cClassDescriptor* cHUDVariables::getClass() const {
    return &sClass;
}

const cFxString* cHUDVariables::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cHUDVariables, cEntity)

void cHUDVariables::setDefaults() {
    setColour(&mNonSelectedGreen, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mMidGrey, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mYellow, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mMagenta, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mNonBleedingRed, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mTextColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mEnemyTextColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mWFRadarColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mXYRadarColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mTURadarColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mSERadarColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mUWRadarColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mNuetralRadarColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mAGRadarColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mWFHealthBarColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mXYHealthBarColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mTUHealthBarColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mSEHealthBarColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mUWHealthBarColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mNuetralHealthBarColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mAGHealthBarColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mWFTextColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mXYTextColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mTUTextColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mSETextColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mUWTextColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mNuetralTextColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mAGTextColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mWFBckGrndColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mXYBckGrndColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mTUBckGrndColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mSEBckGrndColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mUWBckGrndColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mNuetralBckGrndColour, 0xFF, 0, 0xFF, 0xFF);
    setColour(&mAGBckGrndColour, 0xFF, 0, 0xFF, 0xFF);

    for (int i = 0; i < 8; i++) {
        m_ReticuleStateData[i] = &mReticuleStates[i];
    }

    setPosition(&mOverHeadSpriteOffset, 0.0f, -29.0f);
    setPosition(&mOverHeadSpriteScale, 0.35f, 0.35f);
    setPosition(&mCBScreenPos, 170.0f, 405.0f);
    setPosition(&mCBOffScreenPos, 170.0f, 500.0f);
    setPosition(&mCBSpacing, 55.0f, 0.0f);
    mCBTime = 3.0f;
    mCBStackTime = 1.5f;
    setPosition(&mCBBuildingScreenPos, 75.0f, 250.0f);
    setPosition(&mCBBuildingSpacing, 0.0f, sCommandBarRowOffset);
    setPosition(&mCBPlayerScreenPos, 50.0f, 405.0f);
    setPosition(&mCBPlayerIconScale, 1.0f, 1.0f);
    setPosition(&mCBPlayerIconScaleSel, 1.5f, 1.5f);
    setPosition(&mCBPlayerHealthPos, -25.0f, 38.0f);
    setPosition(&mCBPlayerHealthScale, 1.2f, 1.2f);
    setPosition(&mCBFormationScreenPos, 110.0f, 405.0f);
    setPosition(&mCBStackPos, -20.0f, -40.0f);
    setPosition(&mCBStackSpacing, 0.0f, -20.0f);
    setPosition(&mCBPlayerStackPos, 0.0f, -50.0f);
    setPosition(&mCBPlayerStackSpacing, 0.0f, -35.0f);
    setPosition(&mCBStackIconScale, 0.8f, 0.8f);
    setPosition(&mCBStackIconScaleSelected, 1.0f, 1.0f);
    setPosition(&mCBStackBoxScale, 0.8f, 0.8f);
    setPosition(&mCBPlayerStackBoxScale, 1.0f, 1.0f);
    setColour(&mCBStackIconSelected, 0x7F, 0x7F, 0x7F, 0xFF);
    setColour(&mCBStackIconNormal, 100, 100, 100, 0xFF);
    setColour(&mCBStackIconKnockedBack, 80, 80, 80, 100);
    setColour(&mCBStackBoxSelected, 0x7F, 0x7F, 0x7F, 150);
    setColour(&mCBStackBoxNormal, 100, 100, 100, 120);
    setColour(&mCBStackDeathCross, 0x7F, 0x7F, 0x7F, 39);

    setPosition(&mBStackItemIconScale, 0.6f, 0.6f);
    setPosition(&mBStackItemIconScaleSel, 0.8f, 0.8f);
    setPosition(&mBStackItemHealthPos, 20.0f, 7.0f);
    setPosition(&mBStackItemHealthScale, 0.4f, 0.4f);
    setPosition(&mBStackItemHealthScaleSel, 0.7f, 0.7f);
    setPosition(&mBStackItemStatusPos, -20.0f, 0.0f);
    setPosition(&mBStackItemStatusScale, 0.5f, 0.5f);
    setPosition(&mBStackItemStatusScaleSel, 0.6f, 0.6f);
    setColour(&mBStackItemNormalColour, 200, 200, 200, 200);
    setColour(&mBStackItemSelectedColour, 0xFF, 0xFF, 0xFF, 0xFF);

    setPosition(&mBPStackItemIconScale, 0.6f, 0.6f);
    setPosition(&mBPStackItemIconScaleSel, 0.8f, 0.8f);
    setPosition(&mBPStackItemHealthPos, 25.0f, 7.0f);
    setPosition(&mBPStackItemHealthScale, 0.4f, 0.4f);
    setPosition(&mBPStackItemHealthScaleSel, 0.5f, 0.5f);
    setPosition(&mBPStackItemStatusPos, -25.0f, 2.0f);
    setPosition(&mBPStackItemStatusScale, 0.5f, 0.5f);
    setPosition(&mBPStackItemStatusScaleSel, 0.6f, 0.6f);

    mShowRadar = 1;
    setPosition(&mRadarScreenPos, 73.0f, 87.0f);
    setPosition(&mRadarScreenSize, 80.0f, 80.0f);
    setPosition(&mLeftSidePos, 400.0f, 120.0f);
    setPosition(&mLeftSideScale, 1.0f, 1.0f);
    setPosition(&mRightSidePos, 400.0f, 120.0f);
    setPosition(&mRightSideScale, 1.0f, 1.0f);
    setPosition(&mMiddlePos, 400.0f, 120.0f);
    setPosition(&mMiddleScale, 1.0f, 1.0f);
    setPosition(&mTextPos, 400.0f, 120.0f);
    setPosition(&mCommanderPos, 500.0f, 120.0f);
    setPosition(&mLighteningPos, 400.0f, 100.0f);
    setPosition(&mLighteningScale, 2.0f, 2.0f);
    setPosition(&mTmpPos, 320.0f, 240.0f);
    setPosition(&mTmpScale, 1.0f, 1.0f);
    setPosition(&mControllerScreenSpriteOffset, 0.0f, 0.0f);

    setPosition(&mMS_ControlSpritePos, -200.0f, 100.0f);
    setPosition(&mMS_ControlTextPos[0], -200.0f, 100.0f);
    setPosition(&mMS_ControlTextPos[1], -200.0f, 120.0f);
    setPosition(&mMS_ControlTextPos[2], -200.0f, 140.0f);
    mMS_ControlInitialFadeInTime = 5.0f;
    mMS_ControlMaxAlpha = 255.0f;
    mMS_ControlMaxAlphaTime = 1.0f;
    mMS_ControlFinalFadeOutTime = 10.0f;
    mMS_ControlFinalFadeOutAlpha = 0.0f;
    setPosition(&mPauseNotificationPos, 560.0f, 200.0f);
    mSendToPositionEffect = 0;
    mPauseNotificationScale = 1.5f;
}

cHUDVariables::cHUDVariables() {
    setDefaults();
    cHUDVariables* variables = this;
    for (u32 i = 0; i < 17; i++) {
        setPosition(&(&variables->mControllerScreenTextPosFake0)[i], 0.0f, 0.0f);
        (&variables->mControllerScreenTextIndexFake0)[i] = -1;
        (&variables->mAVControllerScreenTextIndexFake0)[i] = -1;
        (&variables->mGVControllerScreenTextIndexFake0)[i] = -1;
        (&variables->mWVControllerScreenTextIndexFake0)[i] = -1;
        (&variables->mMPOnlyControllerScreenTextFake0)[i] = 0;
        (&variables->mControllerScreenTextJustFake0)[i] = 0;
        setPosition(&(&variables->mControllerScreenLinePosFake0)[i], 0.0f, 0.0f);
    }
    for (int i = 0; i < 3; i++) {
        mMS_ControlTextIndex[i] = -1;
        mMS_ControlTextJust[i] = 0;
    }
}

void cHUDVariables::onLevelLoaded() {
    gHUDVariables = this;
    gHUDVariablesInstance = this;
#if BUILD_VERSION >= BW2_EU
    layoutControllerScreenText();
#endif
}

#if BUILD_VERSION >= BW2_EU
// EU places the controller screen's labels in code, over the level's values (room for the translations)
void cHUDVariables::layoutControllerScreenText() {
#if BUILD_VERSION >= BW2_JP
    // JP: every label, then the pointer lines (mission 9 keeps the level's lines)
    setControllerScreenText(0, -285.0f, -134.0f, JUSTIFY_LEFT);
    setControllerScreenText(1, -152.0f, -190.0f, JUSTIFY_RIGHT);
    setControllerScreenText(2, -65.0f, 13.0f, JUSTIFY_CENTRE);
    setControllerScreenText(3, -65.0f, -190.0f, JUSTIFY_RIGHT);
    setControllerScreenText(4, 83.0f, -162.0f, JUSTIFY_LEFT);
    setControllerScreenText(5, 83.0f, -128.0f, JUSTIFY_LEFT);
    setControllerScreenText(6, 87.0f, -32.0f, JUSTIFY_LEFT);
    setControllerScreenText(7, 86.0f, -59.0f, JUSTIFY_LEFT);
    setControllerScreenText(8, 110.0f, 12.0f, JUSTIFY_LEFT);
    setControllerScreenText(9, 86.0f, 21.0f, JUSTIFY_LEFT);
    setControllerScreenText(10, -152.0f, -190.0f, JUSTIFY_RIGHT);
    setControllerScreenText(11, 72.0f, -97.0f, JUSTIFY_LEFT);
    setControllerScreenText(12, 88.0f, -81.0f, JUSTIFY_LEFT);
    setControllerScreenText(13, 86.0f, 0.0f, JUSTIFY_LEFT);
    setControllerScreenText(14, -180.0f, 115.0f, JUSTIFY_LEFT);
    setControllerScreenText(15, -180.0f, 115.0f, JUSTIFY_LEFT);
    setControllerScreenText(16, -211.0f, -142.0f, JUSTIFY_LEFT);
    if (gGame.mMissionId != 9) {
        setControllerScreenLinePos(0, -212.0f, -109.0f);
        setControllerScreenLinePos(1, -141.0f, -147.0f);
        setControllerScreenLinePos(2, -114.0f, -33.0f);
        setControllerScreenLinePos(3, -53.0f, -147.0f);
        setControllerScreenLinePos(4, 59.0f, -99.0f);
        setControllerScreenLinePos(5, 59.0f, -134.0f);
        setControllerScreenLinePos(6, 73.0f, -45.0f);
        setControllerScreenLinePos(7, 49.0f, -2.0f);
        setControllerScreenLinePos(8, 88.0f, 26.0f);
        setControllerScreenLinePos(9, 65.0f, 34.0f);
        setControllerScreenLinePos(10, -141.0f, -147.0f);
        setControllerScreenLinePos(11, 0.0f, 0.0f);
        setControllerScreenLinePos(12, 0.0f, 0.0f);
        setControllerScreenLinePos(13, 65.0f, 14.0f);
        setControllerScreenLinePos(14, 0.0f, 0.0f);
        setControllerScreenLinePos(15, 0.0f, 0.0f);
        setControllerScreenLinePos(15, 0.0f, 0.0f);    // 15 twice: line 16 is never cleared
    }
#else
    setControllerScreenText(0, -289.0f, -145.0f, JUSTIFY_LEFT);
    setControllerScreenText(10, -140.0f, -187.0f, JUSTIFY_CENTRE);
    setControllerScreenText(2, -108.0f, 11.0f, JUSTIFY_RIGHT);
    setControllerScreenText(3, -80.0f, -184.0f, JUSTIFY_LEFT);
    setControllerScreenText(4, 84.0f, -162.0f, JUSTIFY_LEFT);
    setControllerScreenText(5, 84.0f, -128.0f, JUSTIFY_LEFT);
    setControllerScreenText(6, 91.0f, -32.0f, JUSTIFY_LEFT);
    setControllerScreenText(7, 84.0f, -59.0f, JUSTIFY_LEFT);
    setControllerScreenText(11, 84.0f, -97.0f, JUSTIFY_LEFT);
    setControllerScreenText(12, 84.0f, -81.0f, JUSTIFY_LEFT);
#endif
}

void cHUDVariables::setControllerScreenText(int index, f32 x, f32 y, s32 just) {
    sVec2* pos = &(&mControllerScreenTextPosFake0)[index];
    pos->x = x;
    pos->y = y;
    (&mControllerScreenTextJustFake0)[index] = just;
}

#if BUILD_VERSION >= BW2_JP
// JP
void cHUDVariables::setControllerScreenLinePos(int index, f32 x, f32 y) {
    sVec2* pos = &(&mControllerScreenLinePosFake0)[index];
    pos->x = x;
    pos->y = y;
}
#endif
#endif

extern "C" void hudVariablesShiftPositionsX(cHUDVariables* variables) {
    if (gWideScreen) {
        f32 left = -100.0f;
        f32 right = 100.0f;
        variables->mRadarScreenPos.x += right;
        variables->mPauseNotificationPos.x += right;
        variables->mCBFormationScreenPos.x += left;
        variables->mCBPlayerScreenPos.x += left;
        variables->mCBScreenPos.x += left;
        variables->mCBOffScreenPos.x += left;
        variables->mCBBuildingScreenPos.x += left;
        variables->mLeftSidePos.x += left;
        variables->mRightSidePos.x += left;
        variables->mMiddlePos.x += left;
        variables->mTextPos.x += right;
        variables->mCommanderPos.x += left;
        variables->mLighteningPos.x += left;
    }
}

int cHUDVariables::getPool() {
    return 1;
}

void cHUDVariables::endCreate() {
}

cHUDVariables::~cHUDVariables() {
}

void cHUDVariables::setPosition(sVec2* position, f32 x, f32 y) {
    position->x = x;
    position->y = y;
}

void cHUDVariables::setColour(sU8Color* colour, u8 r, u8 g, u8 b, u8 a) {
    colour->r = r;
    colour->g = g;
    colour->b = b;
    colour->a = a;
}

cReticuleState::cReticuleState() {
    m_primarySprite = 0;
    m_secondarySprite = 0;
    m_secondaryNonLockSprite = 0;
    m_powerbarSpriteLeft = 0;
    m_powerbarSprite = 0;
    m_powerbarSpriteBg = 0;
    m_powerbarStartColour.r = gProbeColour[0];
    m_powerbarStartColour.g = gProbeColour[1];
    m_powerbarStartColour.b = gProbeColour[2];
    m_powerbarStartColour.a = gProbeColour[3];
    m_powerbarNormalEndColour.r = gProbeColour[0];
    m_powerbarNormalEndColour.g = gProbeColour[1];
    m_powerbarNormalEndColour.b = gProbeColour[2];
    m_powerbarNormalEndColour.a = gProbeColour[3];
    m_powerbarAdvancedEndColour.r = gProbeColour[0];
    m_powerbarAdvancedEndColour.g = gProbeColour[1];
    m_powerbarAdvancedEndColour.b = gProbeColour[2];
    m_powerbarAdvancedEndColour.a = gProbeColour[3];
    m_powerbarBgColour.r = gProbeColour[0];
    m_powerbarBgColour.g = gProbeColour[1];
    m_powerbarBgColour.b = gProbeColour[2];
    m_powerbarBgColour.a = gProbeColour[3];
    m_eBlendMode = RBM_Additive;
}

cReticuleState::~cReticuleState() {
}

int cReticuleState::getPool() {
    return 1;
}

void cReticuleState::endCreate() {
}

void cReticuleState::onLevelLoaded() {
}

// --- static initialiser: the enums, each class's name, type list, descriptor and "Default" group, then the
// properties ---
static cEnumDescriptor sReticuleBlendMode("eReticuleBlendMode",
    cEnumValue("RBM_Modulated", RBM_Modulated) | cEnumValue("RBM_Additive", RBM_Additive));

REFLECT_STATICS(cReticuleState, cBase, cReticuleState::create, cTypeLink("cSprite") | cTypeLink("sU8Color"))

REFLECT_REGISTRAR(cReticuleStateRegistrar, sReticuleStateRegistrar)

inline cReticuleStateRegistrar::cReticuleStateRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cReticuleState, "cSprite", m_primarySprite, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cReticuleState, "cSprite", m_secondarySprite, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cReticuleState, "cSprite", m_secondaryNonLockSprite, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cReticuleState, "cSprite", m_powerbarSprite, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cReticuleState, "cSprite", m_powerbarSpriteLeft, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cReticuleState, "cSprite", m_powerbarSpriteBg, 1, 4);
    REFLECT_PROPERTY(cSU8ColorPropertyDef, cReticuleState, "sU8Color", m_powerbarStartColour, 1, 4);
    REFLECT_PROPERTY(cSU8ColorPropertyDef, cReticuleState, "sU8Color", m_powerbarNormalEndColour, 1, 4);
    REFLECT_PROPERTY(cSU8ColorPropertyDef, cReticuleState, "sU8Color", m_powerbarAdvancedEndColour, 1, 4);
    REFLECT_PROPERTY(cSU8ColorPropertyDef, cReticuleState, "sU8Color", m_powerbarBgColour, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cReticuleState, "eReticuleBlendMode", m_eBlendMode, 1, 4);
}

static cEnumDescriptor sTextJustification("eTextJustification",
    cEnumValue("JUSTIFY_LEFT", JUSTIFY_LEFT) | cEnumValue("JUSTIFY_CENTRE", JUSTIFY_CENTRE)
    | cEnumValue("JUSTIFY_RIGHT", JUSTIFY_RIGHT));

static cEnumDescriptor sMPTextMode("eMPTextMode",
    cEnumValue("MPTEXTMODE_BOTH", MPTEXTMODE_BOTH) | cEnumValue("MPTEXTMODE_SP", MPTEXTMODE_SP)
    | cEnumValue("MPTEXTMODE_MP", MPTEXTMODE_MP) | cEnumValue("MPTEXTMODE_MP_COOP", MPTEXTMODE_MP_COOP));

REFLECT_STATICS(cHUDVariables, cEntity, cHUDVariables::create, cTypeLink(0))

REFLECT_REGISTRAR_DIRECT(cHUDVariablesRegistrar, sHUDVariablesRegistrar)

// The resource member definition
inline cTequilaEffectResource::cTequilaEffectResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

// A group's description is a string buffer where a cFxString is expected (same layout)
#define DESCRIPTION(text) cFxStringBuf(text)

#define HUD_PROPERTY(DefClass, TypeName, Member, Count, ElemSize) \
    REFLECT_PROPERTY(DefClass, cHUDVariables, TypeName, Member, Count, ElemSize)

// One controller screen text's group "CS_Text_<n>"
#define CONTROLLER_SCREEN_TEXT(n)                                                                   \
    static cPropertyGroup sCSText##n(cFxString("CS_Text_" #n), DESCRIPTION("CS Data " #n),          \
                                     &cHUDVariables::sClass);                                       \
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mControllerScreenTextPosFake##n, 1, 8);                 \
    HUD_PROPERTY(cEnumPropertyDef, "eTextJustification", mControllerScreenTextJustFake##n, 1, 4);   \
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mControllerScreenLinePosFake##n, 1, 8);                 \
    HUD_PROPERTY(cSInt32PropertyDef, "sInt32", mControllerScreenTextIndexFake##n, 1, 4);                  \
    HUD_PROPERTY(cSInt32PropertyDef, "sInt32", mGVControllerScreenTextIndexFake##n, 1, 4);                \
    HUD_PROPERTY(cSInt32PropertyDef, "sInt32", mAVControllerScreenTextIndexFake##n, 1, 4);                \
    HUD_PROPERTY(cSInt32PropertyDef, "sInt32", mWVControllerScreenTextIndexFake##n, 1, 4);                \
    HUD_PROPERTY(cEnumPropertyDef, "eMPTextMode", mMPOnlyControllerScreenTextFake##n, 1, 4);        \
    static cPropertyGroupEnd sCSText##n##End

// cHUDVariables' property definitions, called by its registrar's constructor
inline void registerHUDVariablesProperties() {
    static cPropertyGroup sColours(cFxString("HUD_Colours"), DESCRIPTION("HUD Colours"), &cHUDVariables::sClass);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mNonSelectedGreen, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mMidGrey, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mYellow, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mNonBleedingRed, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mTextColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mEnemyTextColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mWFRadarColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mXYRadarColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mTURadarColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mSERadarColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mUWRadarColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mNuetralRadarColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mAGRadarColour, 1, 4);
    static cPropertyGroupEnd sColoursEnd;

    static cPropertyGroup sHealthBarColours(cFxString("HUD_Healthbar_Colours"), DESCRIPTION("HUD Health Bar Colours"),
        &cHUDVariables::sClass);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mWFHealthBarColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mXYHealthBarColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mTUHealthBarColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mSEHealthBarColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mUWHealthBarColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mNuetralHealthBarColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mAGHealthBarColour, 1, 4);
    static cPropertyGroupEnd sHealthBarColoursEnd;

    static cPropertyGroup sTextColours(cFxString("HUD_Text_Colours"), DESCRIPTION("HUD Text Colours"),
        &cHUDVariables::sClass);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mWFTextColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mXYTextColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mTUTextColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mSETextColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mUWTextColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mNuetralTextColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mAGTextColour, 1, 4);
    static cPropertyGroupEnd sTextColoursEnd;

    static cPropertyGroup sBackgroundColours(cFxString("HUD_Background_Colours"), DESCRIPTION("HUD Background Colours"),
        &cHUDVariables::sClass);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mWFBckGrndColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mXYBckGrndColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mTUBckGrndColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mSEBckGrndColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mUWBckGrndColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mNuetralBckGrndColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mAGBckGrndColour, 1, 4);
    static cPropertyGroupEnd sBackgroundColoursEnd;

    static cPropertyGroup sReticules(cFxString("HUD_Reticules"), DESCRIPTION("Reticle options"),
        &cHUDVariables::sClass);
    HUD_PROPERTY(cObjectPropertyDef, "cReticuleState", m_ReticuleStateData, 8, 4);
    static cPropertyGroupEnd sReticulesEnd;

    static cPropertyGroup sOverHeadIcons(cFxString("HUD_OverHead_Icons"), DESCRIPTION("Overhead Command Icons"),
        &cHUDVariables::sClass);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mOverHeadSpriteOffset, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mOverHeadSpriteScale, 1, 8);
    static cPropertyGroupEnd sOverHeadIconsEnd;

    static cPropertyGroup sCommandBar(cFxString("HUD_CommandBar"), DESCRIPTION("Command Bar Variables"),
        &cHUDVariables::sClass);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mCBScreenPos, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mCBOffScreenPos, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mCBSpacing, 1, 8);
    HUD_PROPERTY(cSFloatPropertyDef, "sFloat", mCBTime, 1, 4);
    HUD_PROPERTY(cSFloatPropertyDef, "sFloat", mCBStackTime, 1, 4);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mCBBuildingScreenPos, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mCBBuildingSpacing, 1, 8);
    static cPropertyGroupEnd sCommandBarEnd;

    static cPropertyGroup sCommandBarPlayer(cFxString("HUD_CommandBar_Player"), DESCRIPTION("Command Bar Player Icon"),
        &cHUDVariables::sClass);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mCBPlayerScreenPos, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mCBPlayerIconScale, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mCBPlayerIconScaleSel, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mCBPlayerHealthPos, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mCBPlayerHealthScale, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mCBPlayerStackPos, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mCBPlayerStackSpacing, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mCBPlayerStackBoxScale, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mCBFormationScreenPos, 1, 8);
    static cPropertyGroupEnd sCommandBarPlayerEnd;

    static cPropertyGroup sStack(cFxString("HUD_Stack"), DESCRIPTION("Stack variables"), &cHUDVariables::sClass);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mCBStackPos, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mCBStackSpacing, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mCBStackIconScale, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mCBStackIconScaleSelected, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mCBStackBoxScale, 1, 8);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mCBStackIconSelected, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mCBStackIconNormal, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mCBStackIconKnockedBack, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mCBStackBoxSelected, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mCBStackBoxNormal, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mCBStackDeathCross, 1, 4);
    static cPropertyGroupEnd sStackEnd;

    static cPropertyGroup sStackItem(cFxString("HUD_Stack_Item"), DESCRIPTION("Stack Item Variables"),
        &cHUDVariables::sClass);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mBStackItemIconScale, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mBStackItemIconScaleSel, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mBStackItemHealthPos, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mBStackItemHealthScale, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mBStackItemHealthScaleSel, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mBStackItemStatusPos, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mBStackItemStatusScale, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mBStackItemStatusScaleSel, 1, 8);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mBStackItemNormalColour, 1, 4);
    HUD_PROPERTY(cSU8ColorPropertyDef, "sU8Color", mBStackItemSelectedColour, 1, 4);
    static cPropertyGroupEnd sStackItemEnd;

    static cPropertyGroup sPlayerStackItem(cFxString("HUD_Player_Stack_Item"),
                                           DESCRIPTION("Player Stack Item Variables"), &cHUDVariables::sClass);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mBPStackItemIconScale, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mBPStackItemIconScaleSel, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mBPStackItemHealthPos, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mBPStackItemHealthScale, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mBPStackItemHealthScaleSel, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mBPStackItemStatusPos, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mBPStackItemStatusScale, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mBPStackItemStatusScaleSel, 1, 8);
    static cPropertyGroupEnd sPlayerStackItemEnd;

    static cPropertyGroup sRadar(cFxString("HUD_Radar"), DESCRIPTION("HUD Radar"), &cHUDVariables::sClass);
    HUD_PROPERTY(cEnumPropertyDef, "eBoolean", mShowRadar, 1, 4);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mRadarScreenPos, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mRadarScreenSize, 1, 8);
    static cPropertyGroupEnd sRadarEnd;

    static cPropertyGroup sCODialogBox(cFxString("HUD_CO_Dialog_Box"), DESCRIPTION("C/O Dialog Box"),
        &cHUDVariables::sClass);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mLeftSidePos, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mLeftSideScale, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mRightSidePos, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mRightSideScale, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mMiddlePos, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mMiddleScale, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mTextPos, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mCommanderPos, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mLighteningPos, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mLighteningScale, 1, 8);
    static cPropertyGroupEnd sCODialogBoxEnd;

    static cPropertyGroup sControllerScreen(cFxString("HUD_Controller_Screen"), DESCRIPTION("Controller Screen"),
        &cHUDVariables::sClass);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mControllerScreenSpriteOffset, 1, 8);
    static cPropertyGroupEnd sControllerScreenEnd;
    CONTROLLER_SCREEN_TEXT(0);
    CONTROLLER_SCREEN_TEXT(1);
    CONTROLLER_SCREEN_TEXT(2);
    CONTROLLER_SCREEN_TEXT(3);
    CONTROLLER_SCREEN_TEXT(4);
    CONTROLLER_SCREEN_TEXT(5);
    CONTROLLER_SCREEN_TEXT(6);
    CONTROLLER_SCREEN_TEXT(7);
    CONTROLLER_SCREEN_TEXT(8);
    CONTROLLER_SCREEN_TEXT(9);
    CONTROLLER_SCREEN_TEXT(10);
    CONTROLLER_SCREEN_TEXT(11);
    CONTROLLER_SCREEN_TEXT(12);
    CONTROLLER_SCREEN_TEXT(13);
    CONTROLLER_SCREEN_TEXT(14);
    CONTROLLER_SCREEN_TEXT(15);
    CONTROLLER_SCREEN_TEXT(16);

    static cPropertyGroup sMapScreen(cFxString("HUD_Map_Screen"), DESCRIPTION("Map Screen"), &cHUDVariables::sClass);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mMS_ControlSpritePos, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mMS_ControlTextPos, 3, 8);
    HUD_PROPERTY(cSInt32PropertyDef, "sInt32", mMS_ControlTextIndex, 3, 4);
    HUD_PROPERTY(cEnumPropertyDef, "eTextJustification", mMS_ControlTextJust, 3, 4);
    HUD_PROPERTY(cSFloatPropertyDef, "sFloat", mMS_ControlInitialFadeInTime, 1, 4);
    HUD_PROPERTY(cSFloatPropertyDef, "sFloat", mMS_ControlMaxAlpha, 1, 4);
    HUD_PROPERTY(cSFloatPropertyDef, "sFloat", mMS_ControlMaxAlphaTime, 1, 4);
    HUD_PROPERTY(cSFloatPropertyDef, "sFloat", mMS_ControlFinalFadeOutTime, 1, 4);
    HUD_PROPERTY(cSFloatPropertyDef, "sFloat", mMS_ControlFinalFadeOutAlpha, 1, 4);
    static cPropertyGroupEnd sMapScreenEnd;

    static cPropertyGroup sTmp(cFxString("HUD_tmp"), DESCRIPTION("tmp values"), &cHUDVariables::sClass);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mTmpPos, 1, 8);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mTmpScale, 1, 8);
    static cPropertyGroupEnd sTmpEnd;

    static cPropertyGroup sEffects(cFxString("HUD_effects"), DESCRIPTION("HUD Effects"), &cHUDVariables::sClass);
    HUD_PROPERTY(cTequilaEffectResource, "cTequilaEffect", mSendToPositionEffect, 1, 4);
    static cPropertyGroupEnd sEffectsEnd;

    static cPropertyGroup sNotifications(cFxString("HUD_Notifications"), DESCRIPTION("HUD Notifications"),
        &cHUDVariables::sClass);
    HUD_PROPERTY(cSVectorXZPropertyDef, "sVectorXZ", mPauseNotificationPos, 1, 8);
    HUD_PROPERTY(cSFloatPropertyDef, "sFloat", mPauseNotificationScale, 1, 4);
    static cPropertyGroupEnd sNotificationsEnd;
}

inline cHUDVariablesRegistrar::cHUDVariablesRegistrar() {
    registerHUDVariablesProperties();
}
