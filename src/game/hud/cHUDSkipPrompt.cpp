// cHUDSkipPrompt: the HUD's cutscene skip prompt (a button sprite and a line of text that fade in and out).
#include "game/cHUDSkipPrompt.h"
#include "game/cSprite.h"
#include "game/cFontTable.h"
#include "game/sSpriteBounds.h"
#include "game/net/sColour.h"
#include "game/net/cMissionData.h"
#include "game/cCamera.h"
#include "game/scene_renderer_calls.h"
#include "game/scalar_ops.h"

extern f32 gFrameTime;                // time of one frame
extern s32 gDrawLayerCount;                // number of draw layers

#include "game/vec_ops.h"
#include "game/cFont.h"
#include "game/engineConstants.h"
// The fade times: 0 to 0.5 seconds, both ways
struct sFadeTimes {
    sFadeTimes() {
        mFrom = 0.0f;
        mTo = 0.5f;
        mLength = 0.5f;
    }
    f32 mFrom;
    f32 mTo;
    f32 mLength;
};

static f32 sSkipScale = 0.5f;           // scale of the button sprite with the skip text
static f32 sSentScale = 0.5f;           // the same with the "request sent" text
static sFadeTimes sFade;

// bit 2 of the view flags is set in every local view (2 players, two entries); same test as cGame::anyViewNotReady
static inline bool allViewsHaveBit2() {
    bool all = true;
    if (gLocalCameras[0] && !(gLocalCameras[0]->mFlags & 4)) {
        all = false;
    }
    if (gLocalCameras[1] && !(gLocalCameras[1]->mFlags & 4)) {
        all = false;
    }
    return all;
}

cHUDSkipPrompt::cHUDSkipPrompt(cHUD* hud, cHUDVariables* view) {
    mpHud = hud;
    mpView = view;
    mShowSent = 0;
    mShowSkip = 0;
    mShowCursor = 0;
    mFade = 0.0f;
}

cHUDSkipPrompt::~cHUDSkipPrompt() {}

void cHUDSkipPrompt::update() {
    f32 dt = gFrameTime;
    mFade = mFade + dt;
    mFade = clampInPlace(mFade, 0.0f, 0.5f);
}

void cHUDSkipPrompt::render() {
    drawPrompt();
}

// the fade's range a named local, the fraction clamped through clampByOd
void cHUDSkipPrompt::drawPrompt() {
    cSprite* widget = 0;
    const wchar_t* text = 0;
    bool visible = false;
    sColour colour;
    colour.r = 0x80;
    colour.g = 0;
    colour.b = 0;
    colour.a = 0x80;
    sVec2 pos = mpView->mPauseNotificationPos;
    sVec2 topLeft;
    sVec2 bottomRight;
    if (mShowCursor) {
        colour.r = gProbeColour[0];
        colour.g = gProbeColour[1];
        colour.b = gProbeColour[2];
        colour.a = gProbeColour[3];
        sVec2 radar = mpView->mRadarScreenPos;
        pos.x = radar.x;
        pos.y = 400.0f;
        widget = mpHud->getWidget(0x111);
        widget->setScale(mpView->mPauseNotificationScale);
        visible = !allViewsHaveBit2();
    }
    if (mShowSkip) {
        colour.r = gProbeColour[0];
        colour.g = gProbeColour[1];
        colour.b = gProbeColour[2];
        colour.a = gProbeColour[3];
        sVec2 anchor = mpView->mPauseNotificationPos;
        pos = anchor;
        widget = mpHud->getWidget(0x7B);
        widget->setScale(sSkipScale);
        text = gMissionData->getTextAux(0x28)->mpText;
        visible = allViewsHaveBit2();
    }
    if (mShowSent) {
        colour.r = gProbeColour[0];
        colour.g = gProbeColour[1];
        colour.b = gProbeColour[2];
        colour.a = gProbeColour[3];
        sVec2 anchor = mpView->mPauseNotificationPos;
        pos = anchor;
        widget = mpHud->getWidget(0x7B);
        widget->setScale(sSentScale);
        text = gMissionData->getTextAux(0x29)->mpText;
        visible = allViewsHaveBit2();
    }
    bool shown = mShowSkip || mShowSent || mShowCursor;
    f32 time = mFade;
    if (!shown) {
        time = sFade.mLength - time;
    }
    f32 range = sFade.mTo - sFade.mFrom;
    f32 alpha = clampByOd((time - sFade.mFrom) / range, 0.0f, 1.0f);
    colour.a = (u8)((f32)colour.a * alpha);
    if (visible) {
        if (widget) {
            widget->setPos(pos);
            widget->setColour(colour);
            widget->draw(1, 1, (sSpriteBounds*)&mBounds);   // sGUIBounds starts with the same fields
        }
        if (text) {
            pos.y += 45.0f;
            topLeft.x = pos.x - 40.0f;
            topLeft.y = pos.y - 32.0f;
            bottomRight.x = 40.0f + pos.x;
            bottomRight.y = 32.0f + pos.y;
            u16 order = gDrawLayerCount - 5;
            textDrawInBox(gFontTable.mpFonts[3], text, &topLeft, &bottomRight, &kVec2Zero, (const u8*)&colour, order, 1);
        }
    }
}
