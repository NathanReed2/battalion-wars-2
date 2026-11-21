// cHUDMenuPage, the HUD page that fades and slides in and out (the base of cHUDObjectivesPage, cHUDMap and the other
// pages): slides a component in from off screen, draws a frame of nine sprites.
#include "game/cHUDMenuPage.h"
#include "game/version.h"
#include "game/cHUDClickableTextInl.h"
#include "game/net/cGame.h"
#include "game/net/cNetGame.h"
#include "game/cHUD.h"
#include "game/cPanelSprites.h"
#include "game/cHUDVariables.h"
#include "game/net/cOrderUnit.h"
#include "game/net/cHUDUnitSelector.h"
#include "game/net/cPlayerController.h"
#include "game/net/sVec2.h"
#include "game/startup_calls.h"
#include "game/gNoObject.h"
#include "game/cHUDMessageBox.h"
#include "game/cSprite.h"
#include "game/cFontTable.h"
#include "game/cSizeClassPool.h"
#include "game/cSceneRenderer.h"
#include "game/cHUDFramedText.h"
#include "game/sSpriteBounds.h"
#include "game/net/cMissionData.h"
#include "game/net/sFont.h"
#include "game/engine_unit_calls.h"
#include "game/msl_math_calls.h"
#include "game/scalar_ops.h"

extern f32 gFrameTime;                // time of one frame
extern s32 gDrawLayerCount;                // number of draw layers

extern const sVec2 gPanelRightItemOffset;    // defined below

static inline sVec2 operator-(const sVec2& a, const sVec2& b) {
    sVec2 difference;
    difference.x = a.x - b.x;
    difference.y = a.y - b.y;
    return difference;
}

// read by cHUDObjectivesPage, cHUDMap and cHUDControllerScreenPage
// -180, then 155 from the constant pair
sVec2 gPanelLeftItemOffset = {-180.0f, gPanelRightItemOffset.y};

cHUDMenuPage::cHUDMenuPage(int value, cHUD* hud) {
    mpHUD = hud;
    mpMenu = value;
    mFade = 0.0f;
    mShow = 0;
    mSlideKind = 0;
    mTitleTextId = 0x86;
}

void cHUDMenuPage::update() {
    updatePage();
    hudReduceFadeByFrameTime(this);
    hudComponentUpdateSlidePosition(this);
}

// x held at lo or above by a select on x - lo
static inline f32 maxBySelect(f32 x, f32 lo) { f32 d = x - lo; return d >= 0.0f ? x : lo; }
extern "C" void hudReduceFadeByFrameTime(cHUDMenuPage* self) {
    f32 dt = gFrameTime;
    self->mFade = self->mFade - dt;
    self->mFade = maxBySelect(self->mFade, 0.0f);
}

// the corners of the slide-in curve of hudComponentUpdateSlidePosition: the end point (screen centre) and the three places outside the screen
static const sVec2 sSlideCentre = {320.0f, 240.0f};
static const sVec2 sSlideFromLeft = {-500.0f, 240.0f};
static const sVec2 sSlideFromRight = {1200.0f, 240.0f};
static const sVec2 sSlideFromTop = {320.0f, -300.0f};

#if BUILD_VERSION == BW2_EU
extern const sVec2 gPanelRightItemOffset = {170.0f, 155.0f};    // EU: 10 further in (JP as US)
#else
extern const sVec2 gPanelRightItemOffset = {180.0f, 155.0f};    // read by other files too
#endif
extern const s32 gPanelItemTextId[1] = {21};    // text id of the clickable item (cHUDMessagesPage reads it too)

// the slide's overshoot: a sine arc over the progress
static inline f32 slideWave(f32 t) {
    f32 angle = 3.14159265f * (0.65368f * t);
    return 1.13f * (f32)sin(angle);
}

extern "C" void hudComponentUpdateSlidePosition(cHUDMenuPage* self) {
    f32 progress = clampLowThenHigh(self->mFade / 0.3f, 0.0f, 1.0f);
    if (self->mShow) {
        progress = 1.0f - progress;
    }
    sVec2 delta;
    sVec2 start;
    s8 kind = self->mSlideKind;
    if (kind == 1) {
        if (!self->mShow) {
            delta = sSlideCentre - sSlideFromLeft;
            start = sSlideFromLeft;
        } else {
            delta = sSlideCentre - sSlideFromRight;
            start = sSlideFromRight;
        }
    } else if (kind == 2) {
        if (!self->mShow) {
            delta = sSlideCentre - sSlideFromRight;
            start = sSlideFromRight;
        } else {
            delta = sSlideCentre - sSlideFromLeft;
            start = sSlideFromLeft;
        }
    } else {
        delta = sSlideCentre - sSlideFromTop;
        start = sSlideFromTop;
    }
    slideValueClamp01(self, &progress);
    s8 slide = self->mSlideKind;
    if (slide) {
        delta.y = progress * delta.y + start.y;
        delta.x = delta.x * slideWave(progress) + start.x;
    } else {
        delta.x = 0.5f + (progress * delta.x + start.x);
        delta.y = delta.y * slideWave(progress) + start.y;
    }
    self->mPosA = delta;
    self->mPosB = delta;
}

// x kept within [lo, hi], the upper bound first
static inline f32 clampHighThenLow(f32 x, f32 lo, f32 hi) {
    f32 e;
    f32 d = hi - x;
    double m = d >= 0.0f ? x : hi;
    f32 y = m;
    e = y - lo;
    return e >= 0.0f ? y : lo;
}

extern "C" void slideValueClamp01(cHUDMenuPage*, f32* value) {
    *value = clampHighThenLow(*value, 0.0f, 1.0f);
}

void cHUDMenuPage::show(s8 flag, bool feedback) {
    mShow = 1;
    mFade = 0.3f;
    mSlideKind = flag;
    if (feedback) {
        hudPlaySoundAtCamera((cHUD*)mpHUD, 0x10, 0, 0);
    }
}

void cHUDMenuPage::hide(s8 flag, bool feedback) {
    mShow = 0;
    mFade = 0.3f;
    mSlideKind = flag;
    if (feedback) {
        hudPlaySoundAtCamera((cHUD*)mpHUD, 0x10, 0, 0);
    }
}

bool cHUDMenuPage::isShown() {
    if (mShow && mFade <= 0.0f) {
        return true;
    }
    return false;
}

bool cHUDMenuPage::isHidden() {
    if (!mShow && mFade <= 0.0f) {
        return true;
    }
    return false;
}

void cHUDMenuPage::drawFrame(const sVec2* pos, f32 x, f32 y, int flag) {
    sVec2 size;
    size.x = x;
    size.y = y;
    sVec2 at;
    if (pos) {
        at = *pos;
    } else {
        at = *getShownPosition();
    }
    hudDrawNineSpriteFrame(mpHUD, &at, &size, flag);
}

static inline sVec2 operator*(const sVec2& v, f32 factor) {
    sVec2 product;
    product.x = v.x * factor;
    product.y = v.y * factor;
    return product;
}

extern "C" void hudDrawNineSpriteFrame(cHUD* hud, const sVec2* pos, const sVec2* size, int flag) {
    sU8Color white;
    white.r = 255;
    white.g = 255;
    white.b = 255;
    white.a = 255;
    f32 flip = flag ? -1.0f : 1.0f;
    sVec2 temp;

    cSprite* fill = hud->getWidget(eMapBackground);
    fill->mOrder = gDrawLayerCount - 5;
    fill->setPos(*pos);
    temp.x = size->x / fill->getSize().x;
    temp.y = size->y / fill->getSize().y;
    fill->setScale(temp * flip);
    fill->setColour(white);
    fill->draw(1, 1, 0);

    bool upright = flag == 0;
    cSprite* bottomRight;
    cSprite* top = hud->getWidget(upright ? eMapBorderTop : eMapBorderBottom);
    top->mOrder = gDrawLayerCount - 5;
    temp.x = pos->x;
    temp.y = pos->y - size->y / 2.0f - 0.5f * top->getSize().y;
    top->setPos(temp);
    top->drawFrame();
    temp.x = size->x / top->getSize().x;
    temp.y = 1.0f;
    top->setScale(temp * flip);
    top->setColour(white);
    top->draw(1, 1, 0);

    cSprite* bottom = hud->getWidget(upright ? eMapBorderBottom : eMapBorderTop);
    bottom->mOrder = gDrawLayerCount - 5;
    temp.x = pos->x;
    temp.y = 0.5f * bottom->getSize().y + (size->y / 2.0f + pos->y);
    bottom->setPos(temp);
    bottom->drawFrame();
    temp.x = size->x / bottom->getSize().x;
    temp.y = 1.0f;
    bottom->setScale(temp * flip);
    bottom->setColour(white);
    bottom->draw(1, 1, 0);

    cSprite* left = hud->getWidget(upright ? eMapBorderLeft : eMapBorderRight);
    left->mOrder = gDrawLayerCount - 5;
    temp.x = pos->x - size->x / 2.0f - 0.5f * left->getSize().x;
    temp.y = pos->y;
    left->setPos(temp);
    left->drawFrame();
    temp.x = 1.0f;
    temp.y = size->y / left->getSize().y;
    left->setScale(temp * flip);
    left->setColour(white);
    left->draw(1, 1, 0);

    cSprite* right = hud->getWidget(upright ? eMapBorderRight : eMapBorderLeft);
    right->mOrder = gDrawLayerCount - 5;
    temp.x = size->x / 2.0f + pos->x + 0.5f * right->getSize().x;
    temp.y = pos->y;
    right->setPos(temp);
    right->drawFrame();
    temp.x = 1.0f;
    temp.y = size->y / right->getSize().y;
    right->setScale(temp * flip);
    right->setColour(white);
    right->draw(1, 1, 0);

    cSprite* topLeft = hud->getWidget(upright ? eMapBorderTL : eMapBorderBR);
    topLeft->mOrder = gDrawLayerCount - 5;
    temp.x = pos->x - size->x / 2.0f - 0.5f * topLeft->getSize().x;
    temp.y = pos->y - size->y / 2.0f - 0.5f * topLeft->getSize().y;
    topLeft->setPos(temp);
    topLeft->drawFrame();
    temp.x = 1.0f;
    temp.y = 1.0f;
    topLeft->setScale(temp * flip);
    topLeft->setColour(white);
    topLeft->draw(1, 1, 0);

    cSprite* bottomLeft = hud->getWidget(upright ? eMapBorderBL : eMapBorderTR);
    bottomLeft->mOrder = gDrawLayerCount - 5;
    temp.x = pos->x - size->x / 2.0f - 0.5f * bottomLeft->getSize().x;
    temp.y = 0.5f * bottomLeft->getSize().y + (size->y / 2.0f + pos->y);
    bottomLeft->setPos(temp);
    bottomLeft->drawFrame();
    temp.x = 1.0f;
    temp.y = 1.0f;
    bottomLeft->setScale(temp * flip);
    bottomLeft->setColour(white);
    bottomLeft->draw(1, 1, 0);

    cSprite* topRight = hud->getWidget(upright ? eMapBorderTR : eMapBorderBL);
    topRight->mOrder = gDrawLayerCount - 5;
    temp.x = size->x / 2.0f + pos->x + 0.5f * topRight->getSize().x;
    temp.y = pos->y - size->y / 2.0f - 0.5f * topRight->getSize().y;
    topRight->setPos(temp);
    topRight->drawFrame();
    temp.x = 1.0f;
    temp.y = 1.0f;
    topRight->setScale(temp * flip);
    topRight->setColour(white);
    topRight->draw(1, 1, 0);

    bottomRight = hud->getWidget(upright ? eMapBorderBR : eMapBorderTL);
    bottomRight->mOrder = gDrawLayerCount - 5;
    temp.x = size->x / 2.0f + pos->x + 0.5f * bottomRight->getSize().x;
    temp.y = 0.5f * bottomRight->getSize().y + (size->y / 2.0f + pos->y);
    bottomRight->setPos(temp);
    bottomRight->drawFrame();
    temp.x = 1.0f;
    temp.y = 1.0f;
    bottomRight->setScale(temp * flip);
    bottomRight->setColour(white);
    bottomRight->draw(1, 1, 0);
}
