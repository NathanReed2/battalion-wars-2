// cHUDTutorial (layout in game/cHUDTutorial.h): the tutorial's control images on the HUD, the pause stack panel and the
// warning; reflection, construction, update and drawing, and the static initialiser with the property definitions.
#include "game/cHUDTutorial.h"
#include "game/cHUD.h"
#include "game/cHUDVariables.h"
#include "game/cSprite.h"
#include "game/cWriter.h"
#include "game/cFxStringBuf.h"
#include "game/cMemTag.h"
#include "game/cObjectCreateArgs.h"
#include "game/cReflectionManager.h"
#include "game/cClassDescriptor.h"
#include "game/ReflectClass.h"
#include "game/ReflectObject.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSVectorXZPropertyDef.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cPropertyGroup.h"
#include "game/cCheatCodeReader.h"
#include "game/cHUDMenuPage.h"
#include "game/startup_calls.h"
#include "game/engine_unit_calls.h"
#include "game/msl_math_calls.h"
#include "game/frame_time.h"
#include "game/findObject.h"
#include "game/cUnit.h"
#include "game/cUnitBase.h"
#include "game/cFontTable.h"
#include "game/net/cMissionData.h"
#include "game/net/cHUDInteractionPrompt.h"
#include "game/net/cOrderUnit.h"
#include "game/scalar_ops.h"
#include "game/vec_ops.h"
#include "game/sprite_calls.h"
#include "game/cFont.h"
#include "game/cShoreGrids.h"
#include "game/gNoObject.h"

extern s32 gDrawLayerCount;                    // number of draw layers
#if BUILD_VERSION >= BW2_JP
extern s32 kTextMultiByteGlyphSpacing;          // cFont: the gap after a wide glyph
extern s32 gBitmapFontLineGapExtra;             // cFont: added to a bitmap font's line height
#endif

static const sVec2 sButtonPos = {440.0f, 269.0f};
static const sVec2 sPanelShownPos = {320.0f, 270.0f};
static const sVec2 sPanelHiddenPos = {320.0f, 780.0f};
static const sVec2 sPanelSize = {500.0f, 250.0f};

f32 sButtonScale = 0.855f;
f32 sStackFrameScale = 1.0f;
f32 sPromptScale = 0.9f;
f32 sSelectedStatusScale = 0.9f;
f32 sStatusScale = 0.9f;

extern f32 gBarColourScaleR;                    // the health bars' colour scale factors (cHUDControllerScreenPage)
extern f32 gBarColourScaleG;
extern f32 gBarColourScaleB;
extern f32 gBarColourScaleA;

static inline sVec2 operator-(const sVec2& a, const sVec2& b) {
    sVec2 difference;
    difference.x = a.x - b.x;
    difference.y = a.y - b.y;
    return difference;
}

static inline sVec2 operator+(const sVec2& a, const sVec2& b) {
    sVec2 sum;
    sum.x = a.x + b.x;
    sum.y = a.y + b.y;
    return sum;
}

static inline sVec2 operator*(sVec2 v, f32 factor) {
    sVec2 product;
    product.x = v.x * factor;
    product.y = v.y * factor;
    return product;
}

static inline sVec2 vec2Sum(sVec2 a, sVec2 b) {
    sVec2 sum;
    sum.x = a.x + b.x;
    sum.y = a.y + b.y;
    return sum;
}

static inline void addStatusOffset(sVec2& pos, sVec2 status) {
    pos.x += status.x;
    pos.y += status.y;
    pos.x += 5.0f;
}

static inline void addVec2(sVec2& pos, sVec2 delta) {
    pos.x += delta.x;
    pos.y += delta.y;
}

static inline sVec2 vec2ByValue(sVec2 v) {
    return v;
}

union sBarColour {
    u32 packed;
    sU8Color rgba;
};

static inline f32 redScale(sBarColour c) {
    f32 scale = c.rgba.r / 255.0f;
    return scale;
}

static inline f32 greenScale(sBarColour c) {
    f32 scale = c.rgba.g / 255.0f;
    return scale;
}

static inline f32 blueScale(sBarColour c) {
    return c.rgba.b / 255.0f;
}

static inline void setBarScale(f32 r, f32 g, f32 b) {
    gBarColourScaleR = r;
    gBarColourScaleG = g;
    gBarColourScaleB = b;
    gBarColourScaleA = 1.0f;
}

// The health bars drawn next in this colour (alpha kept); one word copy of the colour per channel
static inline void setBarColourScale(const sU8Color& colour) {
    sBarColour c = *(const sBarColour*)&colour;
    f32 b = blueScale(c);
    f32 g = greenScale(c);
    f32 r = redScale(c);
    setBarScale(r, g, b);
}

// The sprite turned by angle (radians), flagged rotated unless that is no rotation
static inline void setSpriteRotation(cSprite* sprite, const sVec2& rotation) {
    sprite->mRotation = rotation;
    if (sprite->mRotation.x == kSpriteNoRotation.x && sprite->mRotation.y == kSpriteNoRotation.y) {
        sprite->mFlags &= ~SPRPROP_ROTATED;
    } else {
        sprite->mFlags |= SPRPROP_ROTATED;
    }
}

static inline void setSpriteRotation(cSprite* sprite, f32 angle) {
    sVec2 rotation;
    rotation.x = sin(angle);
    rotation.y = cos(angle);
    setSpriteRotation(sprite, rotation);
}

// --- static initialiser: the class's name, type list, descriptor and "Default" group, then the properties ---
REFLECT_STATICS(cHUDTutorial, cEntity, cHUDTutorial::create, cTypeLink("cHUD") | cTypeLink("cHUDTutorialItem"))

REFLECT_REGISTRAR(cHUDTutorialRegistrar, sHUDTutorialRegistrar)

inline cHUDTutorialRegistrar::cHUDTutorialRegistrar() {
    static cPropertyGroup sButtons(cFxString("TUTORIAL_BUTTONS"), cFxStringBuf("Outline Buttons"), &cHUDTutorial::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlImageAll, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlImageDPad, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlImageA, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlTrigger, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlReturn, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlHome, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlPause, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControl1, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControl2, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlAnalogue, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlC, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlZ, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlTwist, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlFlick, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlNunchukAbove, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlNunchukFlickAbove, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlControlStickAbove, 1, 4);
    static cPropertyGroupEnd sButtonsEnd;
    static cPropertyGroup sSolidButtons(cFxString("TUTORIAL_BUTTONS_SOLID"), cFxStringBuf("Solid Buttons"), &cHUDTutorial::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlImageAllSolid, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlImageDPadSolid, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlImageASolid, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlTriggerSolid, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlReturnSolid, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlHomeSolid, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlPauseSolid, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControl1Solid, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControl2Solid, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlAnalogueSolid, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlCSolid, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlZSolid, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlTwistSolid, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlFlickSolid, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlNunchukAboveSolid, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlNunchukFlickAboveSolid, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cHUDTutorial, "cSprite", mControlControlStickAboveSolid, 1, 4);
    static cPropertyGroupEnd sSolidButtonsEnd;
    static cPropertyGroup sPositions(cFxString("TutorialPositions"), cFxStringBuf("Positions"), &cHUDTutorial::sClass);
    REFLECT_PROPERTY(cSVectorXZPropertyDef, cHUDTutorial, "sVectorXZ", mControlImageAllPos, 1, 8);
    REFLECT_PROPERTY(cSVectorXZPropertyDef, cHUDTutorial, "sVectorXZ", mControlImageDPadPos, 1, 8);
    REFLECT_PROPERTY(cSVectorXZPropertyDef, cHUDTutorial, "sVectorXZ", mControlImageAPos, 1, 8);
    REFLECT_PROPERTY(cSVectorXZPropertyDef, cHUDTutorial, "sVectorXZ", mControlTriggerPos, 1, 8);
    REFLECT_PROPERTY(cSVectorXZPropertyDef, cHUDTutorial, "sVectorXZ", mControlReturnPos, 1, 8);
    REFLECT_PROPERTY(cSVectorXZPropertyDef, cHUDTutorial, "sVectorXZ", mControlHomePos, 1, 8);
    REFLECT_PROPERTY(cSVectorXZPropertyDef, cHUDTutorial, "sVectorXZ", mControlPausePos, 1, 8);
    REFLECT_PROPERTY(cSVectorXZPropertyDef, cHUDTutorial, "sVectorXZ", mControl1Pos, 1, 8);
    REFLECT_PROPERTY(cSVectorXZPropertyDef, cHUDTutorial, "sVectorXZ", mControl2Pos, 1, 8);
    REFLECT_PROPERTY(cSVectorXZPropertyDef, cHUDTutorial, "sVectorXZ", mControlAnaloguePos, 1, 8);
    REFLECT_PROPERTY(cSVectorXZPropertyDef, cHUDTutorial, "sVectorXZ", mControlCPos, 1, 8);
    REFLECT_PROPERTY(cSVectorXZPropertyDef, cHUDTutorial, "sVectorXZ", mControlZPos, 1, 8);
    REFLECT_PROPERTY(cSVectorXZPropertyDef, cHUDTutorial, "sVectorXZ", mControlTwistPos, 1, 8);
    REFLECT_PROPERTY(cSVectorXZPropertyDef, cHUDTutorial, "sVectorXZ", mControlFlickPos, 1, 8);
    REFLECT_PROPERTY(cSVectorXZPropertyDef, cHUDTutorial, "sVectorXZ", mControlNunchukAbovePos, 1, 8);
    REFLECT_PROPERTY(cSVectorXZPropertyDef, cHUDTutorial, "sVectorXZ", mControlNunchukFlickAbovePos, 1, 8);
    REFLECT_PROPERTY(cSVectorXZPropertyDef, cHUDTutorial, "sVectorXZ", mControlControlStickAbovePos, 1, 8);
    static cPropertyGroupEnd sPositionsEnd;
}

void cHUDTutorial::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cHUDTutorial::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cHUDTutorial::create(const cObjectCreateArgs* args) {
    cHUDTutorial* object = new (gReflectedTag, getPool()) cHUDTutorial;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cHUDTutorial::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cEntity::isKindOf(descriptor);
}

REFLECT_RESOLVE(cHUDTutorial, cEntity)

const cClassDescriptor* cHUDTutorial::getClass() const {
    return &sClass;
}

const cFxString* cHUDTutorial::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cHUDTutorial, cEntity)

int cHUDTutorial::getPool() {
    return 1;
}

void cHUDTutorial::endCreate() {
}

cHUDTutorial::cHUDTutorial() : mActiveControl(-1), mStackUnitId(reinterpret_cast<const cObjectId&>(gNoObject)) {
    for (int i = 0; i < 17; i++) {
        mControlImages[i] = 0;
        mControlSolidImages[i] = 0;
    }
    mVariables = 0;
    mItemScale = 1.0f;
    mControlImageAllPos.x = 0.0f;
    mControlImageAllPos.y = 0.0f;
    mControlImageDPadPos.x = 89.0f;
    mControlImageDPadPos.y = -53.0f;
    mControlImageAPos.x = 89.0f;
    mControlImageAPos.y = -20.0f;
    mControlTriggerPos.x = 46.0f;
    mControlTriggerPos.y = -41.0f;
    mControlReturnPos.x = 74.0f;
    mControlReturnPos.y = 8.0f;
    mControlHomePos.x = 62.0f;
    mControlHomePos.y = -11.0f;
    mControlPausePos.x = 103.0f;
    mControlPausePos.y = 7.0f;
    mControl1Pos.x = 89.0f;
    mControl1Pos.y = 58.0f;
    mControl2Pos.x = 88.0f;
    mControl2Pos.y = 82.0f;
    mControlAnaloguePos.x = -83.0f;
    mControlAnaloguePos.y = -27.0f;
    mControlCPos.x = -38.0f;
    mControlCPos.y = -11.0f;
    mControlZPos.x = -37.0f;
    mControlZPos.y = 9.0f;
    mControlTwistPos.x = 74.0f;
    mControlTwistPos.y = 14.0f;
    mControlFlickPos.x = -91.0f;
    mControlFlickPos.y = 16.0f;
    mControlNunchukAbovePos.x = 0.0f;
    mControlNunchukAbovePos.y = 0.0f;
    mControlNunchukFlickAbovePos.x = 0.0f;
    mControlNunchukFlickAbovePos.y = 0.0f;
    mControlControlStickAbovePos.x = 0.0f;
    mControlControlStickAbovePos.y = 0.0f;
    mBButtonPos.y = 0.0f;
    mBButtonPos.x = 0.0f;
    mbBButtonShown = 0;
    mHintTime = 0.0f;
    mShowTime = 0.0f;
    mWarningTime = 0.0f;
    mbShown = 0;
    mWarningPulse = 0.0f;
    mbWarning = 0;
    mWarningFade = 0.0f;
    mWarningRise = 0.0f;
    mPanelPos = sPanelHiddenPos;
    mbPauseStackShown = 0;
    mbShowUnitName = 0;
    mStackUnitId = reinterpret_cast<const cObjectId&>(gNoObject);
    mStackMode = -1;
    mbWarningAlt = 0;
}

cHUDTutorialItem::cHUDTutorialItem() {
    startFade(1, 0.0f, 1);
    mColour.a = 255;
    mScale = 1.0f;
    mColour.b = 255;
    mColour.g = 255;
    mColour.r = 255;
    mpSprite = 0;
    mpSolidSprite = 0;
    mbSolid = 0;
}

cHUDTutorialItem::~cHUDTutorialItem() {
}

void cHUDTutorial::onLevelLoaded() {
    for (int player = 0; player < 4; player++) {
        cHUD* hud = hudGetByPlayerIndex(player);
        if (hud) {
            hudSetTutorial(hud, this);
        }
    }
    for (int i = 0; i < 17; i++) {
        mControls[i].setSprites(mControlImages[i], mControlSolidImages[i]);
    }
}

// items 17-33 are the tutorial's (cHUD's hudSetItemState)
extern "C" void tutorialSetItemState(cHUDTutorial* tutorial, int item, int state, f32 value, f32 x, f32 y, f32 scale) {
    int index = item - 17;
    tutorial->mControls[index].startFade(state, value, 0);
    tutorial->mItemScale = scale;
    if (state == 2) {
        tutorial->mActiveControl = index;
    }
    for (int i = 0; i < 17; i++) {
        tutorial->mControls[i].mScale = scale;
    }
}

extern "C" void tutorialSetItemSolid(cHUDTutorial* tutorial, int item, bool solid) {
    tutorial->mControls[item - 17].mbSolid = solid;
}

extern "C" int tutorialGetItemState(cHUDTutorial* tutorial, int item) {
    return tutorial->mControls[item - 17].mMode;
}

extern "C" void tutorialUpdate(cHUDTutorial* tutorial) {
    u8 wasShown = tutorial->mbShown;
    cHUD* hud = tutorial->mVariables->mpHud;
    tutorial->mbShown = hud->mpMenu->mbTutorialPause;
    if (!wasShown && tutorial->mbShown) {
        hudPlaySoundAtCamera(hud, 0x10, 0, 0);
    }
    tutorial->updateTimers();
    tutorial->updatePanel();
    sVec2 pos;
    pos.x = 310.0f + tutorial->mPanelPos.x;
    pos.y = 90.0f + tutorial->mPanelPos.y;
#if BUILD_VERSION >= BW2_EU
    if (gWideScreen) {
        pos.x -= 100.0f;   // EU: the prompt follows the panel in wide screen
    }
#endif
    hudSetTargetPromptPosition(hud, pos.x, pos.y);
    if (tutorial->mbShown) {
        sVec2 offset = {0.0f, 0.0f};
        hudSetTargetPromptState(hud, 0);
        f32 itemScale = 0.85f;
        for (int i = 0; i < 17; i++) {
            f32 scale = tutorial->mItemScale;
            pos.x = offset.x + (itemScale * (scale * tutorial->mControlPositions[i].x) + tutorial->mPanelPos.x);
            pos.y = offset.y + (itemScale * (scale * tutorial->mControlPositions[i].y) + tutorial->mPanelPos.y);
            tutorial->mControls[i].mScale = itemScale;
            tutorial->mControls[i].mPosA = pos;
            tutorial->mControls[i].mPosB = pos;
            tutorial->mControls[i].step();
        }
        if (tutorial->mActiveControl >= 0) {
            textSetColourCodeBlend(tutorial->mControls[tutorial->mActiveControl].getAlphaScale());
        }
    } else {
        textSetColourCodeBlend(0.0f);
        hudSetTargetPromptState(hud, 2);
    }
}

extern "C" void tutorialRender(cHUDTutorial* tutorial) {
    if (!(cCheatCodeReader::sInstance->mField3C & 4)) {
        if (tutorial->mbShown) {
            tutorial->drawPanel();
            tutorial->drawBButton();
            bool slidIn = tutorial->mShowTime >= 0.4f;
            if (slidIn) {
                for (int i = 0; i < 17; i++) {
                    tutorial->mControls[i].render();
                }
            }
            tutorial->drawPauseStack();
        }
        tutorial->drawWarning();
    }
}

// the warning sprite's angle; past one turn it swings by a sine of a phase that grows to 1
f32 cHUDTutorial::warningAngle() {
    static f32 sPhase;
    f32 angle = 6.2831855f * mWarningFade;
    if (angle >= 6.2831855f) {
        sPhase = clampByOd(8.0f * frameTime() + sPhase, 0.0f, 1.0f);
        angle = 0.17453292f * (f32)sin(6.2831855f * sPhase) + 6.2831855f;
    } else {
        sPhase = 0.0f;
    }
    return angle;
}

void cHUDTutorial::drawWarning() {
    f32 grow = 0.5f * mWarningFade + 0.5f;
    cHUD* hud = mVariables->mpHud;
    sVec2 pos = sButtonPos;
    if (mbWarningAlt) {
        pos.x = 320.0f;
        pos.y = 249.0f;
    } else {
        pos.x = 120.0f * mWarningFade + 320.0f;
    }
    if (mbWarning) {
        sU8Color colour;
        colour.r = gProbeColour[0];
        colour.g = gProbeColour[1];
        colour.b = gProbeColour[2];
        f32 angle = warningAngle();
        cSprite* sprite;
        f32 scale;
        if (mbWarningAlt) {
            sprite = hud->getWidget(0x86);
            scale = 0.1f * (1.0f - mWarningPulse) + 0.85f;
        } else {
            sprite = hud->getWidget(0x88);
            scale = 0.1f * (1.0f - mWarningPulse) + 3.4f;
        }
        scale *= grow;
        colour.a = 255.0f * mWarningPulse * mWarningFade;
        sprite->setColour(colour);
        sprite->setScale(scale);
        setSpriteRotation(sprite, angle);
        sprite->mOrder = (u16)(gDrawLayerCount - 5) + 5;
        sprite->setPos(pos);
        sprite->draw(1, 1, 0);

        if (mbWarningAlt) {
            sprite = mControlNunchukAbove;
        } else {
            sprite = hud->getWidget(0x87);
        }
        f32 iconScale = 0.855f * grow;
        colour.a = 255.0f * mWarningFade;
        sprite->setColour(colour);
        setSpriteRotation(sprite, angle);
        sprite->setScale(iconScale);
        sprite->mOrder = (u16)(gDrawLayerCount - 5) + 5;
        sprite->setPos(pos);
        sprite->draw(1, 1, 0);
    }
}

// the B button sprite while the tutorial is shown and no warning runs
void cHUDTutorial::drawBButton() {
    if (!mbWarning && mbShown) {
        cHUD* hud = mVariables->mpHud;
        cSprite* sprite;
        sVec2 pos;
        if (mbWarningAlt) {
            pos.x = 320.0f;
            pos.y = 249.0f;
            sprite = mControlNunchukAbove;
        } else {
            sprite = hud->getWidget(0x87);
            pos = sButtonPos;
        }
        u32 packed = *(u32*)gProbeColour;  // copied as one word: gProbeColour is a u8[4] in its header
        sprite->setColour(*(sU8Color*)&packed);
        sprite->setScale(sButtonScale);
        sprite->mOrder = (u16)(gDrawLayerCount - 5) + 5;
        sprite->setPos(pos);
        sprite->draw(1, 1, 0);
    }
}

void cHUDTutorial::drawPanel() {
    hudDrawNineSpriteFrame(mVariables->mpHud, &mPanelPos, &sPanelSize, 0);
}

// the panel slides in with mShowTime; the warning's pulse and fade
void cHUDTutorial::updatePanel() {
    sVec2 travel;
    sVec2 from;
    sVec2 difference = sPanelShownPos - sPanelHiddenPos;
    f32 t = mShowTime / 0.4f;
    t = clampInPlace(t, 0.0f, 1.0f);
    from.x = sPanelHiddenPos.x;
    from.y = sPanelHiddenPos.y;
    travel.y = difference.y;
    travel.x = difference.x;
    mPanelPos.x = 0.5f + (t * travel.x + from.x);
    mPanelPos.y = travel.y * (1.13f * (f32)sin(3.1415927f * (0.65368f * t))) + from.y;
    f32 wave = (f32)cos(25.132742f * (mWarningTime / 2.0f));
    f32 fade = mWarningRise;
    mWarningPulse = 1.0f - (0.5f * wave + 0.5f);
    mWarningFade = clampInPlace(fade, 0.0f, 1.0f);
}

void cHUDTutorial::updateTimers() {
    if (mbShown) {
        mShowTime += frameTime();
    } else {
        mShowTime -= frameTime();
    }
    mShowTime = clampInPlace(mShowTime, 0.0f, 0.4f);
    if (mbWarning) {
        mWarningTime += frameTime();
        mWarningRise += frameTime();
        if (mWarningTime >= 2.0f) {
            mbWarning = 0;
        }
        mWarningRise = clampInPlace(mWarningRise, 0.0f, 2.0f);
        mWarningTime = clampInPlace(mWarningTime, 0.0f, 2.0f);
    }
}

extern "C" void tutorialActivateWarning(cHUDTutorial* tutorial, bool on) {
    tutorial->mbWarning = 1;
    tutorial->mWarningTime = 0.0f;
    tutorial->mWarningFade = 0.0f;
    tutorial->mWarningRise = 0.0f;
    tutorial->mbWarningAlt = on;
}

// the pause stack panel (hudSetupPauseTutorialStack): the stack's frame, the unit's icon and name, then the
// prompt of the stack's mode, or (mode 10) the selected and the normal stack item with their health bars
void cHUDTutorial::drawPauseStack() {
    if (mbPauseStackShown) {
        sVec2 offset = {-200.0f, 50.0f};
        sVec2 pos = mPanelPos;
        cHUD* hud = mVariables->mpHud;
        cSprite* sprite;
        const wchar_t* text = 0;
        pos.x += offset.x;
        pos.y += offset.y;
        if (mStackMode != 8) {
            sprite = hud->getWidget(0x54);
            sprite->setScale(sStackFrameScale);
            sprite->setPos(pos);
            sprite->draw(1, 1, 0);
        }
        cUnit* unit = static_cast<cUnit*>(findObject(mStackUnitId));
        if (unit && unit->isKindOf(&cUnit::sClass)) {
            sprite = unit->getInfo()->mUnitSprite;
            if (unit->getInfo()->mDisplayNameStringID != -1) {
                cMissionData* data = gMissionData;
                text = data->getTextAux(unit->getInfo()->mDisplayNameStringID)->mpText;
            }
        } else {
            sprite = hudGetMarkerSpriteOfHud(hud, hud->mpOwnUnit->mArmy);
            text = gMissionData->getTextAux(0x6B)->mpText;
        }
        pos.y -= 33.0f;
        sprite->mFlags &= ~SPRPROP_ADDITIVE;
        u32 packed = *(u32*)gProbeColour;
        sprite->setColour(*(sU8Color*)&packed);
        sprite->setPos(pos);
        sprite->draw(1, 1, 0);
        if (text && mbShowUnitName) {
            u32 width = textMeasureWidth(gFontTable.mpFonts[3], text);
            pos.x -= 0.5f * (f32)width;
            pos.y += 50.0f;
#if BUILD_VERSION >= BW2_JP
            // JP: 4 px lower, drawn with glyph spacing and line gap 1
            s32 glyphSpacing = kTextMultiByteGlyphSpacing;
            s32 lineGap = gBitmapFontLineGapExtra;
            kTextMultiByteGlyphSpacing = 1;
            gBitmapFontLineGapExtra = 1;
            pos.y += 4.0f;
            textDrawWide(gFontTable.mpFonts[3], text, &pos, (sU8Color*)gProbeColour, 0, (u16)(gDrawLayerCount - 5), 0);
            kTextMultiByteGlyphSpacing = glyphSpacing;
            gBitmapFontLineGapExtra = lineGap;
#else
            textDrawWide(gFontTable.mpFonts[3], text, &pos, (sU8Color*)gProbeColour, 0, (u16)(gDrawLayerCount - 5), 0);
#endif
        }
        if (mStackMode != 10) {
            sprite = 0;
            text = 0;
            cSprite* background = 0;
            cHUDInteractionPrompt::selectPrompt(hud, mStackMode, &sprite, &text, &background, 0);
            pos = mPanelPos + offset;
            pos.y -= 80.0f;
            if (sprite) {
                sprite->setScale(sPromptScale);
                u32 packed = *(u32*)gProbeColour;
                sprite->setColour(*(sU8Color*)&packed);
                sVec2 iconPos = pos;
                if (sprite == hud->getWidget(0x14)) {
                    iconPos.x -= 20.0f;
                    iconPos.y += 15.0f;
                }
                sprite->setPos(iconPos);
                sprite->draw(1, 1, 0);
            }
            if (text) {
                u32 width = textMeasureWidth(gFontTable.mpFonts[3], text);
                pos.x -= 0.5f * (f32)width;
#if BUILD_VERSION >= BW2_JP
                // JP: 6 px higher, glyph spacing and line gap 1
                s32 glyphSpacing = kTextMultiByteGlyphSpacing;
                s32 lineGap = gBitmapFontLineGapExtra;
                kTextMultiByteGlyphSpacing = 1;
                gBitmapFontLineGapExtra = 1;
                pos.y -= 43.0f;
                textDrawWide(gFontTable.mpFonts[3], text, &pos, (sU8Color*)gProbeColour, 0, (u16)(gDrawLayerCount - 5), 0);
                kTextMultiByteGlyphSpacing = glyphSpacing;
                gBitmapFontLineGapExtra = lineGap;
#else
                pos.y -= 37.0f;
                textDrawWide(gFontTable.mpFonts[3], text, &pos, (sU8Color*)gProbeColour, 0, (u16)(gDrawLayerCount - 5), 0);
#endif
            }
        } else {
            pos = vec2Sum(mPanelPos + offset, mVariables->mBStackItemHealthPos);
            pos.y -= 80.0f;
            setBarColourScale(mVariables->mBStackItemSelectedColour);
            hudDrawUnitHealthBar(hud->mpOwnUnit, &pos, (cUnit*)hud->mpOwnUnit, vec2ByValue(mVariables->mBStackItemHealthScaleSel).x, hud,
                                 1, 1);
            addStatusOffset(pos, mVariables->mBStackItemStatusPos);
            sprite = hud->getWidget(0x32);
            sprite->setScale(sSelectedStatusScale);
            sprite->setPos(pos);
            sprite->setScale(mVariables->mBStackItemStatusScaleSel * 2.0f);
            sprite->draw(1, 1, 0);

            pos = vec2Sum(mPanelPos + offset, mVariables->mBStackItemHealthPos);
            pos.y -= 80.0f;
            addVec2(pos, mVariables->mCBStackSpacing);
            setBarColourScale(mVariables->mBStackItemNormalColour);
            hudDrawUnitHealthBar(hud->mpOwnUnit, &pos, (cUnit*)hud->mpOwnUnit, vec2ByValue(mVariables->mBStackItemHealthScale).x, hud, 1,
                                 1);
            addStatusOffset(pos, mVariables->mBStackItemStatusPos);
            sprite = hud->getWidget(0x17);
            sprite->setScale(sStatusScale);
            sprite->setPos(pos);
            sprite->setScale(vec2ByValue(mVariables->mBStackItemStatusScale));
            sprite->draw(1, 1, 0);
        }
    }
}

void cHUDTutorialItem::update() {
    sU8Color colour = mColour;
    const sVec2 unit = {1.0f, 1.0f};
    sVec2 scale;
    scale.x = mScale * unit.x;
    scale.y = mScale * unit.y;
    if (mpSolidSprite) {
        mpSolidSprite->setScale(scale);
        mpSolidSprite->setColour(colour);
        mpSolidSprite->setPos(*getShownPosition());
    }
    colour.a = colour.a * mAlphaScale;
    if (mpSprite) {
        mpSprite->setScale(scale);
        mpSprite->setColour(colour);
        mpSprite->setPos(*getShownPosition());
    }
}

void cHUDTutorialItem::render() {
    if (mpSolidSprite && mbSolid) {
        mpSolidSprite->draw(1, 1, 0);
    }
    if (mpSprite) {
        mpSprite->draw(1, 1, 0);
    }
}

cHUDTutorial::~cHUDTutorial() {
}
