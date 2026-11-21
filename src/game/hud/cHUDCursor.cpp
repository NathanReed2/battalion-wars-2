// The HUD cursor: the player's cursor component (cHUDCursor) and the free cursor sprite hudDrawCursorAt.
#include "game/cHUDCursor.h"
#include "game/cSprite.h"
#include "game/gameLoop_calls.h"
#include "MSL/cmath"
#include "game/cViewer.h"

extern "C" {
extern u32 gNumLocalViews;                        // number of local views
extern cViewer* gLocalViews[];            // the views of the local players
extern s32 gDrawLayerCount;                        // number of draw layers
}

#pragma explicit_zero_data on

// the cursor sprite's turn (always 0 here)
static f32 sCursorAngle = 0.0f;

static inline cViewer* getView(u32 index) {
    return index < gNumLocalViews ? gLocalViews[index] : 0;
}

static inline const sVector4& forwardOf(u32 index) {
    return getView(index)->mAttach.mForward;
}

// by value: mRadarScreenPos is copied once per component
static inline sVec2 radarPosOf(const cHUDVariables* view) {
    return view->mRadarScreenPos;
}

cHUDCursor::cHUDCursor(cHUD* hud, cHUDVariables* view) {
    mpView = view;
    mpHUD = hud;
    mPos.x = radarPosOf(view).x;
    mPos.y = radarPosOf(view).y;
    mpSprite = 0;
    mScale.y = 1.2f;
    mScale.x = 1.2f;
}

cHUDCursor::~cHUDCursor() {}

void cHUDCursor::update() {}

// the cursor sprite (HUD widget 3) at mPos, faded with the component
void cHUDCursor::render() {
    if (!hudIsPauseFrameActive(mpHUD)) {
        mpSprite = mpHUD->getWidget(3);
        sU8Color colour;
        colour.r = gProbeColour[0];
        colour.g = gProbeColour[1];
        colour.b = gProbeColour[2];
        colour.a = gProbeColour[3];
        const sVector4& a = forwardOf(mpHUD->mHUDNumber);
        const sVector4& b = forwardOf(mpHUD->mHUDNumber);
        atan2f(a.x, b.z);
        colour.a = colour.a * mAlphaScale;
        mpSprite->setColour(colour);
        mpSprite->mOrder = (u16)(gDrawLayerCount - 5) - 0.024f;
        mpSprite->setPos(mPos);
        mpSprite->setScale(mScale);
        mpSprite->draw(1, 1, 0);
    }
}

// the cursor sprite (HUD widget 3) at a point, turned by sCursorAngle, coloured and scaled
extern "C" void hudDrawCursorAt(cHUD* hud, const sVec2* pos, const sGUIColour* colour, f32 scale) {
    cSprite* sprite = hud->getWidget(3);
    sVec2 rotation;
    rotation.x = sin(sCursorAngle);
    rotation.y = cos(sCursorAngle);
    sprite->setRotation(rotation);
    sGUIColour c = *colour;
    sprite->setColour(c.rgba);
    sprite->mOrder = (u16)(gDrawLayerCount - 5) - 0.024f;
    sprite->setPos(*pos);
    sprite->setScale(scale);
    sprite->draw(1, 1, 0);
}
