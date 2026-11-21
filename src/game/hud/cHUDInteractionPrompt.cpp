// The HUD's interaction prompt (cHUDInteractionPrompt: an icon and a line of text next to the cursor), a behaviour that
// reacts to two messages and the message handler lists of that behaviour.
#include "game/cTroopAnimationStateMachine.h"
#include "game/net/cMsgNode.h"
#include "game/net/cPlayerBackJumpOrder.h"
#include "game/net/cHUDInteractionPrompt.h"
#include "game/net/cSubmarineDiveControlOrder.h"
#include "game/net/cPlayerJumpOrder.h"
#include "game/net/sUnitProfile.h"
#include "game/cBuildingImp.h"
#include "game/cCharacterMovementController.h"
#include "game/cCapturePoint.h"
#include "game/net/cMissionData.h"
#include "game/net/cAttachedWeapon.h"
#include "game/cClassDescriptor.h"
#include "game/cFontTable.h"
#include "game/sVector4.h"
#include "game/net/sColour.h"
#include "game/engine_unit_calls.h"
#include "game/net/cHillSlideOrder.h"
#include "game/scalar_ops.h"
#include "game/cFont.h"

extern f32 gFrameRate;
extern f32 gFrameTime;                        // frame time
extern u8 gWideScreen;
extern s32 gDrawLayerCount;                        // draw order of the HUD layer
#if BUILD_VERSION >= BW2_JP
extern s32 kTextMultiByteGlyphSpacing;             // cFont: the gap after a wide glyph
extern s32 gBitmapFontLineGapExtra;                // cFont: added to a bitmap font's line height
#endif
extern cMsgClassId gOrderMsgClassId;                   // handler list of the base class

// type ids of the two messages (the statics live with the message senders)
extern s8 gOutOfBoundsMessageTypeIdGuard;
extern s32 gOutOfBoundsMessageTypeId;
extern s8 gFallingMessageTypeIdGuard;
extern s32 gFallingMessageTypeId;

extern "C" {
u32 textMeasureWidth(void* font, const wchar_t* text);
int unitFindFirstActionAnswer(void* object, int a, int b);
int unitIsCommandable(cOrderUnit* object);                                 // bit 4 of its flags is clear
void* unitGetMovement(cOrderUnit* entity);
void* unitGetAnimation(cOrderUnit* entity);
int unitIsJumping(void* block);
int unitSteerAlongDirection(void* block, const sVector4* direction, int, f32 value);
}

static f32 sBackgroundScale = 0.5f;
static f32 sIconScale = 0.65f;
static f32 sKeyScale = 1.0f;
static f32 sKeyTextScale = 1.0f;

static inline const wchar_t* getText(u32 id) {
    return gMissionData->getTextAux(id)->mpText;
}

extern f32 gJumpHeightScale;                            // 0.05

cHUDInteractionPrompt::cHUDInteractionPrompt(cHUD* hud, cHUDVariables* view) {
    mpHud = hud;
    mpView = view;
    mpIcon = 0;
    mpPrevIcon = 0;
    mIconAlpha = 1.0f;
    mIconFadeTime = 0.7f;
    mTextAlpha = 1.0f;
    mTextFadeTime = 0.7f;
    mpText = 0;
    mEnabled = 1;
    mPosX = 320.0f;
    mPosY = 240.0f;
    mState = 2;
    mMode = 1;
}

cHUDInteractionPrompt::~cHUDInteractionPrompt() {}

void cHUDInteractionPrompt::update() {
    if (mEnabled && isActive()) {
        updateState();
        updateFade();
    }
}

void cHUDInteractionPrompt::updateState() {
    if (mState == 0) {
        selectPrompt(mpHud, mMode, &mpIcon, &mpText, &mpBackground, mpHud->mpController->mTimer.mpTarget);
    } else if (mState == 2) {
        chooseTargetPrompt();
    }
}

void cHUDInteractionPrompt::chooseTargetPrompt() {
    cPlayerController* controller = mpHud->mpController;
    s8 kind = hudEntityGetSelectedWidgetGroupType(mpHud->getUnitSelector());
    bool mounted = false;
    if (kind >= 0x12 && kind <= 0x18) {
        mounted = true;
    }
    mpPrevIcon = mpIcon;
    mpIcon = 0;
    mpText = 0;
    mpBackground = mpHud->getWidget(0x7B);
    if (!controller->mActive) {
        chooseDefault();
        return;
    }
    cOrderUnit* target = controller->mTimer.mpTarget;
    if (!target) {
        chooseDefault();
        return;
    }
    if (target->isKindOf(&cBuildingImp::sClass) && target->getUnitHolder() && target->getUnitHolder()->mpCapturePoint) {
        target = target->getUnitHolder()->mpCapturePoint;
    }
    if (interactionCanTargetUnit(&controller->interaction(), target, 0)) {
        if (mpHud->mpController->interaction().mbEnabled) {
            mpIcon = mpHud->getWidget(0x35);
            mpText = getText(0x67);
        } else if (target->isKindOf(&cCapturePoint::sClass) && !reinterpret_cast<cCapturePoint*>(target)->mActive) {
            mpIcon = mpHud->getWidget(0x39);
            mpText = getText(0x69);
        }
        return;
    }
    if (target->isKindOf(&cCapturePoint::sClass)) {
        if (mounted) {
            int textId;
            int phase = target->getCapturePointBase()->mCapturePointType;
            if (phase == 1) {
                textId = 0x62;
            } else if (phase == 2) {
                textId = 0x63;
            } else {
                if (armiesAreAllied(target->mArmy, controller->mpOwnUnit->mArmy) &&
                    target->mArmy != controller->mpOwnUnit->getArmy() && target->isManned()) {
                    return;
                }
                textId = 0x69;
            }
            mpIcon = mpHud->getWidget(0x39);
            mpText = getText(textId);
        } else {
            mpIcon = mpHud->getWidget(0x32);
            mpText = getText(0x64);
        }
        return;
    }
    if (armyIsHostile(target->getEffectiveArmy(), controller->mpOwnUnit->mArmy)) {
        mpIcon = mpHud->getWidget(0x32);
        mpText = getText(0x64);
        return;
    }
    if (target->isKindOf(&cBuildingImp::sClass)) {
        if (target->getSeatCount()) {
            if (target->getPassengerCount()) {
                mpIcon = mpHud->getWidget(0x2B);
                mpText = getText(0x6C);
            } else if (mounted) {
                mpIcon = mpHud->getWidget(0x38);
                mpText = getText(0x68);
            }
        }
        return;
    }
    if (unitIsCommandable(target) && !mpHud->mpController->mItemDisabled2B) {
        if ((target->mFlags2E8 & 1) && target->mContainerId == controller->mpOwnUnit->mId) {
            return;
        }
        mpIcon = target->getSprite();
        mpText = getText(0x6A);
        mpBackground = mpHud->getWidget(0x7E);
    }
}

void cHUDInteractionPrompt::selectPrompt(cHUD* hud, int mode, cSprite** icon, const wchar_t** text,
                                cSprite** background, cOrderUnit* target) {
    *background = hud->getWidget(0x7B);
    switch (mode) {
    case 0:
        *icon = hud->getWidget(0x32);
        *text = getText(0x64);
        break;
    case 1:
        *icon = hud->getWidget(0x2B);
        *text = getText(0x65);
        break;
    case 2:
        *icon = hud->getWidget(0x34);
        *text = getText(0x66);
        break;
    case 3:
        *icon = hud->getWidget(0x35);
        *text = getText(0x67);
        break;
    case 4:
        *icon = hud->getWidget(0x38);
        *text = getText(0x68);
        break;
    case 5:
        *icon = hud->getWidget(0x2B);
        *text = getText(0x6C);
        break;
    case 6:
        *icon = hud->getWidget(0x39);
        *text = getText(0x69);
        break;
    case 7:
    case 8:
        if (target) {
            *icon = target->getSprite();
        } else {
            *icon = hud->getWidget(0x14);
        }
        *text = getText(0x6A);
        *background = hud->getWidget(0x7E);
        break;
    case 9:
        *icon = 0;
        *text = getText(0x6D);
        break;
    case -1:
        *icon = 0;
        *text = 0;
        break;
    }
}

void cHUDInteractionPrompt::chooseDefault() {
    bool lookingAtSomething;
    if (hudGetSelectedWidgetFlag(mpHud->getUnitSelector()) == 0) {
        if (hudEntityIsSelectedGroupFollowing(mpHud->mpController->mpCursorState->mpUnitSelector)) {
            lookingAtSomething = true;
        } else {
            lookingAtSomething = false;
        }
    } else {
        lookingAtSomething = unitFindFirstActionAnswer(mpHud->mpController->mpCursorState->mpSelected, 0, 1) == 2;
    }
    if (lookingAtSomething) {
        mpIcon = mpHud->getWidget(0x34);
        mpText = getText(0x66);
    } else {
        mpIcon = mpHud->getWidget(0x2B);
        mpText = getText(0x65);
    }
    mpBackground = mpHud->getWidget(0x7B);
}

// the fade time clamped by selects on the global itself
void cHUDInteractionPrompt::updateFade() {
    mTextFadeTime = clampBySelects(0.35f, 0.0f, 0.35f);
    f32 textFade = 0.35f;
    mTextAlpha = mTextFadeTime / textFade;
    if (mpPrevIcon != mpIcon && mState == 2) {
        mIconFadeTime = 0.0f;
    }
    f32 dt = gFrameTime;
    mIconFadeTime = clampInPlace(mIconFadeTime + dt, 0.0f, 0.7f);
    mIconAlpha = mIconFadeTime / 0.7f * mTextAlpha;
}

void cHUDInteractionPrompt::render() {
    if (!mEnabled) {
        return;
    }
    if (!isActive()) {
        return;
    }
    sVec2 pos;
    if (mState == 0) {
        pos.x = mPosX;
        pos.y = mPosY;
        if (gWideScreen == 0) {
            pos.x = pos.x - 100.0f;
        }
    } else {
        sVec2 radar = mpView->mRadarScreenPos;
        pos = radar;
        pos.y += 140.0f;
    }
    if (!mpText) {
        return;
    }
    sColour colour;
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    colour.a = (u8)((f32)colour.a * mTextAlpha);

    mpBackground->setScale(sBackgroundScale);
    mpBackground->setColour(colour);
    mpBackground->setPos(pos);
    mpBackground->mOrder = gDrawLayerCount - 5;
    mpBackground->draw(1, 1, 0);

#if BUILD_VERSION >= BW2_JP
    pos.y += 53.0f;                     // JP: the icon and text 6 px lower
#else
    pos.y += 47.0f;
#endif
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    colour.a = (u8)((f32)colour.a * mIconAlpha);
    if (mpIcon) {
        mpIcon->setScale(sIconScale);
        mpIcon->setColour(colour);
        mpIcon->setPos(pos);
        mpIcon->mOrder = gDrawLayerCount - 5;
        mpIcon->draw(1, 1, 0);
    }

    void* font = gFontTable.mpFonts[3];
    u32 width = textMeasureWidth(font, mpText);
#if BUILD_VERSION >= BW2_JP
    // JP: glyph spacing and line gap 1; the text 3 px left only beside the key (mode 2)
    s32 glyphSpacing = kTextMultiByteGlyphSpacing;
    s32 lineGap = gBitmapFontLineGapExtra;
    pos.x = pos.x - 0.5f * (f32)width - 3.0f;
    pos.y = pos.y - 38.0f;
    kTextMultiByteGlyphSpacing = 1;
    gBitmapFontLineGapExtra = 1;
    if (mState != 2) {
        pos.x += 3.0f;
    }
    textDrawWide(gFontTable.mpFonts[3], mpText, &pos, &colour, 0, (u16)(gDrawLayerCount - 5), 0);
    kTextMultiByteGlyphSpacing = glyphSpacing;
    gBitmapFontLineGapExtra = lineGap;
#else
    u16 order = gDrawLayerCount - 5;
    pos.x = pos.x - 0.5f * (f32)width;
    pos.y = pos.y - 34.0f;
    textDrawWide(gFontTable.mpFonts[3], mpText, &pos, &colour, 0, order, 0);
#endif

    if (mState == 2) {
#if BUILD_VERSION >= BW2_JP
        pos.x = pos.x - 5.0f;
        pos.x += 3.0f;                  // the key where it was (the text moved 3 left)
        pos.y += 7.0f;
#else
        pos.x = pos.x - 5.0f;
        pos.y += 10.0f;
#endif
        cSprite* key = mpHud->getWidget(0x84);
        key->setScale(sKeyScale);
        key->setColour(colour);
        key->setPos(pos);
        key->draw(1, 1, 0);

        u32 width2 = textMeasureWidth(gFontTable.mpFonts[3], mpText);
        pos.x = pos.x + (10.0f + (f32)width2);
        cSprite* keyText = mpHud->getWidget(0x85);
        keyText->setScale(sKeyTextScale);
        keyText->setColour(colour);
        keyText->setPos(pos);
        keyText->draw(1, 1, 0);
    }
}

void cHUDInteractionPrompt::setEnabled(u8 enabled) {
    mEnabled = enabled;
}

bool cHUDInteractionPrompt::isActive() {
    if (mState == 2) {
        return mpHud->mpController->mpCursorState->mPageCount > 1;
    }
    return true;
}

bool cPlayerBackJumpOrder::onMsgA(sMsgA* msg) {
    return cOrder::onMsgA(msg);
}

cPlayerBackJumpOrder::cPlayerBackJumpOrder(cOrderUnit* owner) : cOrder(owner, 5, 0) {
    if (!unitIsJumping(unitGetMovement(mpOwner))) {
        unitPlayAnimation(unitGetAnimation(mpOwner), 0x52);
        unitSteerAlongDirection(unitGetMovement(mpOwner), &gOrigin, 0, 0.0f);
    }
}

bool cPlayerBackJumpOrder::update(f32) {
    cCharacterMovementController* entity = mpOwner->getMoveController();
    if (mpOwner->getAnimationStateMachine()->mState != 0x52) {
        f32 scale = gFrameRate;
        characterControllerSetVelocityAndTurn(entity, &gOrigin, 3.1415927f * scale);
        return true;
    }
    return false;
}

bool cPlayerBackJumpOrder::onMsgB(sMsgB* msg) {
    cActionStack* actions = mpActions;
    cAttachedWeapon* attached = unitSelectWeapon(mpOwner, 1);
    if (attached) {
        attached->stopFiring();
    }
    f32 rect[4];
    const f32* ownerRect = &mpOwner->mRect.x;
    rect[0] = ownerRect[0];
    rect[1] = ownerRect[1];
    rect[2] = ownerRect[2];
    rect[3] = ownerRect[3];
    rect[1] = gJumpHeightScale * mpOwner->getTypeData()->mJumpHeight;
    cPlayerJumpOrder* action = new cPlayerJumpOrder(mpOwner, rect, 0, 0, 0.0f, 0);
    if (action) {
        actionStackStopCurrentOfKind5(actions);
        actionStackPushAction(actions, action);
    }
    return false;
}

cPlayerBackJumpOrder::~cPlayerBackJumpOrder() {}

// the static initialiser: the handler list and its two nodes
template <class M> s32 msgTypeId();

// the nodes take the type id from the message
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}
template <> inline s32 msgTypeId<sMsgA>() { return getMsgTypeId(gOutOfBoundsMessageTypeIdGuard, gOutOfBoundsMessageTypeId); }
template <> inline s32 msgTypeId<sMsgB>() { return getMsgTypeId(gFallingMessageTypeIdGuard, gFallingMessageTypeId); }

cMsgClassId gPlayerBackJumpOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cPlayerBackJumpOrder, sMsgA> sMsgANode(gPlayerBackJumpOrderMsgClassId, &cPlayerBackJumpOrder::onMsgA);
static cMsgNode<cPlayerBackJumpOrder, sMsgB> sMsgBNode(gPlayerBackJumpOrderMsgClassId, &cPlayerBackJumpOrder::onMsgB);
