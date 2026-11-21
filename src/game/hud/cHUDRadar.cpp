// cHUDRadar: a HUD component with a map view (a list of object ids with colours, drawn on a view object).
#include "game/vec_ops.h"
#include "game/gNoObject.h"
#include "game/cHUDRadar.h"
#include "game/cProbeHit.h"
#include "game/net/sVec2.h"
#include "game/scene_renderer_calls.h"
#include "game/cHUDReticule.h"
#include "game/cHUD.h"
#include "game/cHUDVariables.h"
#include "game/cReticuleState.h"
#include "game/cSprite.h"
#include "game/cUnit.h"
#include "game/cUnitBase.h"
#include "game/cObject.h"
#include "game/cObjectHeader.h"
#include "game/net/cOrderUnit.h"
#include "game/net/cCoopMarkers.h"
#include "game/net/cNetPlayerUnits.h"
#include "game/net/cNetGame.h"
#include "game/net/cGame.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cPlayerController.h"
#include "game/cRadarBlipList.h"
#include "game/cViewer.h"
#include "game/cLevelSettings.h"
#include "game/sGUIState.h"
#include "game/msl_math_calls.h"
#include "game/fastSqrt.h"
#include "game/cWaterVehicle.h"
#include "game/findObject.h"
#include "game/kuju_ps.h"
#include "game/sDrawFlags.h"
#include "game/startup_calls.h"
#include "game/gameLoop_calls.h"
#include "game/cBuildingImp.h"
#include "game/cBuildingImpBase.h"
#include "game/cCapturePoint.h"
#include "game/cUnitHolder.h"
#include "game/cObjectiveMarker.h"
#include "game/net/sProbe.h"
#include "game/sMapView.h"
#include "game/hudUnitIcons.h"
#include "game/hudTargetMarker.h"
#include "game/drawState.h"
#include "game/engineConstants.h"
#include "game/video.h"
#include "game/soundEngine.h"

#pragma explicit_zero_data on

extern "C" {

// The radar's HUD variables, read again for the screen position
static inline cHUDVariables* variablesOf(const cHUDRadar* radar) { return radar->mpVariables; }
int unitCanDetectInvisOf(cUnit* viewer, cUnit* unit);
int unitIsCommandedByLocalPlayer(cPlayerControllers* root, cNetObject* entity);
}
extern const f32 kNearlyOne;
extern f32 gScreenSizeCopy[];              // the screen size (640, 480)
extern cViewer* gCurrentView;      // the view being drawn
extern u8 gWideScreen;                 // the 16:9 layout
extern const sVec2 kVec2Zero;
extern cMemTag gLevelTag;            // the level's tag
extern const sVec2 kRadarViewWindowSize;        // 150 x 150: the view object's window
extern f32 gGameTime;                // game time (seconds)
extern u32 gNumLocalViews;                // number of local views (at most 2)
extern cViewer* gLocalViews[];    // the views of the local players
extern f32 gFrameTime;                // time of one frame
extern s32 gDrawLayerCount;                // number of draw layers
extern const f32 sMapUnitBlipScale;          // 0.7: the markers' scale
extern const f32 sMapBuildingBlipScale;          // 1: the buildings' icons' scale

// the bounds of the timer, set by the static initialiser
struct sTimerBounds {
    sTimerBounds() {
        mMin = 0.0f;
        mMax = 0.25f;
        mReverseTime = 0.25f;
    }
    f32 mMin;
    f32 mMax;
    f32 mReverseTime;
    f32 mForwardTime;                         // never written
};
static sTimerBounds sTimerLimits;

static inline f32 clamp(f32 value, f32 lo, f32 hi) {
    if (value > hi) {
        value = hi;
    }
    if (value < lo) {
        value = lo;
    }
    return value;
}

static inline sVec2 vec2Of(sVec2 value) {
    return value;
}

static inline sVec2 copyOf(const sVec2& value) {
    return value;
}

// turns the sprite by the angle: its rotation is (sin, cos)
static inline void rotateSprite(cSprite* sprite, const f32& angle) {
    sVec2 turn;
    turn.x = (f32)sin(angle);
    turn.y = (f32)cos(angle);
    sprite->setRotation(turn);
}

static inline sVec2 operator-(const sVec2& a, const sVec2& b) {
    sVec2 difference;
    difference.x = a.x - b.x;
    difference.y = a.y - b.y;
    return difference;
}

static inline sVec2 halfOf(const sVec2& value) {
    sVec2 half;
    f32 k = 0.5f;
    half.x = value.x * k;
    half.y = value.y * k;
    return half;
}

static inline f32 clamp01(f32 value) {
    if (1.0f - value < 0.0f) {
        value = 1.0f;
    }
    if (value - 0.0f < 0.0f) {
        value = 0.0f;
    }
    return value;
}

static inline sU8Color colourOfWord(u32 word) {
    union {
        u32 word;
        sU8Color colour;
    } colour;
    colour.word = word;
    return colour.colour;
}

// clamp01 with its bounds in locals
static inline f32 clamp01b(f32 value) {
    f32 result;
    f32 high = 1.0f;
    f32 low = 0.0f;
    f32 over = high - value;
    if (over < 0.0f) {
        result = high;
    } else {
        result = value;
    }
    if (result - low < 0.0f) {
        result = low;
    }
    return result;
}

static inline f32 maxOf(f32 a, f32 b) {
    if (a - b < 0.0f) {
        a = b;
    }
    return a;
}

static inline f32 minOf(f32 a, f32 b) {
    if (b - a < 0.0f) {
        a = b;
    }
    return a;
}

static inline cViewer* getView(u32 index) {
    if (index < gNumLocalViews) {
        return gLocalViews[index];
    }
    return 0;
}

// atan2 of two members passed by reference, x read into a local first
static inline f32 atan2Of(const f32& y, const f32& x) {
    f32 across = x;
    return atan2(y, across);
}

// MSL's atanf (the imported math_double.h has none)
static inline f32 atanf(f32 x) {
    return (f32)atan(x);
}

static inline s32 idOf(const cNetObject* object) {
    return reinterpret_cast<const cObjectHeader*>(object)->mId;
}

// the power bar's scale (2.2), the screen size (640 x 480), the view object's size (160 x 160)
sVec2 gReticulePowerBarScale = {2.2f, 0.0f};
sVec2 kRadarMapViewSize = {640.0f, 480.0f};
sVec2 gMapRenderTargetSize = {160.0f, 160.0f};

static sVec2 sRadarViewSize = {180.0f, 180.0f};

// the lock beep's interval near (0.2 s) and far (1.25 s), its volume, the range margin (5), the
// frame's scale and the centre mark's
f32 gBeepIntervalNear = 0.2f;
f32 gBeepIntervalFar = 1.25f;
f32 gLockBeepVolume = 1.0f;
f32 gLockBeepRangeMargin = 5.0f;
f32 gRadarFrameScale = 1.175f;
f32 gRadarCentreMarkScale = 1.0f;
// the turn of the players' blips (0), the submerged submarines' scale (0.7), the blips' scale (1)
f32 gRadarPlayerBlipAngle = 0.0f;
f32 gRadarSubmergedBlipScale = 0.7f;
f32 gRadarBlipScale = 1.0f;
// two sets of four (0, 0.35, 0.7, 0.6) for the radar edge (mapComponentDrawSideBlips); the own marker's scale
// (0.7); the infantry markers' (0.5)
f32 gRadarTrackedBlipAngle = 0.0f;
f32 gRadarTrackedArrowScale = 0.35f;
f32 gRadarTrackedDiamondScale = 0.7f;
f32 gRadarTrackedSpriteScale = 0.6f;
f32 gRadarEdgeBlipAngle = 0.0f;
f32 gRadarEdgeArrowScale = 0.35f;
f32 gRadarEdgeDiamondScale = 0.7f;
f32 gRadarEdgeSpriteScale = 0.6f;
f32 sMapPlayerBlipScale = 0.7f;
f32 sMapInfantryBlipScale = 0.5f;

// the power bar's percent of the last frame
static f32 gReticulePowerBarLastFraction;
// not read or written
__declspec(export) u32 sRadarUnusedWord;
static f32 sRadarResetValue;

// the power bar of the reticule (game/cHUDReticule.h)
sReticuleBar::sReticuleBar() {}

// the reticule's power bar (sprites of reticule state `state`): the left piece in the dimmed background colour,
// the background piece turned by pi * (1 - percent) about the bar, the piece in the probe colour faded with the
// pointer; while the bar falls its colour dims; flag picks the bar's own left piece
extern "C" void reticuleDrawPowerBar(f32 percent, sReticuleBar* bar, const sVec2* pos, int state, int flag) {
    cReticuleState* states = bar->mpHUD->mVariables->m_ReticuleStateData[state];
    if (!states) {
        return;
    }
    cSprite* bg = states->m_powerbarSpriteBg;
    cSprite* fill;
    u8 sg;
    u8 sb;
    u8 sa;
    u8 eg;
    u8 eb;
    cSprite* left = states->m_powerbarSprite;
    fill = left;
    if (!bar->mbCharging) {
        left = states->m_powerbarSpriteLeft;
    } else if (flag) {
        fill = left;
    } else {
        fill = states->m_powerbarSpriteLeft;
    }
    if (!left || !bg || !fill) {
        return;
    }
    sU8Color colour;
    sU8Color shade;
    sGUIColour start;
    start.packed = *(u32*)&states->m_powerbarStartColour;
    sGUIColour end;
    end.packed = *(u32*)&states->m_powerbarNormalEndColour;
    sg = start.rgba.g;
    sb = start.rgba.b;
    sa = start.rgba.a;
    eg = end.rgba.g;
    eb = end.rgba.b;
    f32 scale = 1.0f;
    f32 y;
    f32 x = pos->x;
    bar->mPos.x = x;
    y = pos->y;
    bar->mPos.y = y;
    percent *= 0.01f;
    f32 fraction = percent;
    sVec2 arm;
    sVec2 scales;
    sVec2 at;
    at.x = x;
    at.y = y;
    scales.x = scale;
    scales.y = scale;
    sVec2 size = vec2Of(left->mSize);
    f32 half = scale * (0.5f * size.x);
    if (gWideScreen) {
        half = 0.75f * half;
    }
    f32 turn = 3.1415927f * (1.0f - fraction);
    f32 back = -turn;
    f32 none = 0.0f;
    sVec2 bgSize = vec2Of(bg->mSize);
    at.x -= half;
    arm.x = 2.2f * (0.5f * bgSize.x);
    arm.y = none;
    f32 armX;
    f32 armY;
    f32 sine = (f32)sin(back);
    f32 cosine = (f32)cos(back);
    armX = arm.x;
    armY = arm.y;
    arm.x = cosine * armX - sine * armY;
    arm.y = sine * armX + cosine * armY;
    f32 rotatedX = arm.x;
    arm.x = gWideScreen ? 0.75f * rotatedX : rotatedX;
    arm.x *= (gCurrentView->getWidth() / gScreenSizeCopy[0]);
    arm.y = arm.y * (gCurrentView->getHeight() / gScreenSizeCopy[1]);
    arm.x += bar->mPos.x;
    arm.y += bar->mPos.y;
    colour = colourOfWord(*(u32*)&states->m_powerbarBgColour);
    bool depthTest;
    bool depthUpdate;
    u8 alpha = (u8)(255.0f * controllerGetPointerAlpha(bar->mpHUD->mpController));
    cPlayerController* controller = bar->mpHUD->mpController;
    bool active = false;
    if (controller->mTimer.mpTarget && controller->mActive) {
        active = true;
    }
    if (active) {
        alpha = 0xFF;
    }
    if (!bar->mbCharging) {
        colour.r *= 0.2f;
        colour.g *= 0.2f;
        colour.b *= 0.2f;
        if (alpha < colour.a) {
            colour.a = alpha;
        }
    } else {
        if (flag) {
            colour.r *= 0.2f;
            colour.g *= 0.2f;
            colour.b *= 0.2f;
        } else {
            colour.r = gProbeColour[0];
            colour.g = gProbeColour[1];
            colour.b = gProbeColour[2];
            colour.a = gProbeColour[3];
        }
        if (alpha < colour.a) {
            colour.a = alpha;
        }
    }
    fill->mOrder = (u16)(2.0f + ((f32)(u16)(gDrawLayerCount - 5) - 0.015f));
    sVec2 flat;
    flat.x = (f32)sin(none);
    flat.y = (f32)cos(none);
    fill->setRotation(flat);
    fill->setPos(at);
    fill->setScale(scales);
    fill->setColour(colour);
    fill->draw(0, 0, 0);
    depthUpdate = gDrawFlags.mFlag7;
    depthTest = gDrawFlags.mFlag6;
    drawStateSetDepthUpdate(1);
    drawStateSetDepthTest(1);
    bg->mOrder = (u16)(2.0f + (f32)(u16)(gDrawLayerCount - 5));
    sVec2 tilt;
    tilt.x = (f32)sin(turn);
    tilt.y = (f32)cos(turn);
    bg->setRotation(tilt);
    bg->setPos(arm);
    sVec2 bgScale;
    bgScale.x = gReticulePowerBarScale.x;
    bgScale.y = gReticulePowerBarScale.x;
    bg->setScale(bgScale);
    bg->draw(0, 0, 0);
    shade.a = sa;
    int sr = start.rgba.r;
    shade.r = sr - (u8)(fraction * (sr - end.rgba.r));
    shade.g = sg - (u8)(fraction * (sg - eg));
    shade.b = sb - (u8)(fraction * (sb - eb));
    u8 probeR = gProbeColour[0];
    shade.r = probeR;
    u8 probeG = gProbeColour[1];
    shade.g = probeG;
    u8 probeB = gProbeColour[2];
    shade.b = probeB;
    u8 probeA = gProbeColour[3];
    shade.a = alpha;
    if (!bar->mbCharging) {
        if (fraction < 0.98f && gReticulePowerBarLastFraction < fraction) {
            shade.r *= 0.55f;
            shade.g *= 0.55f;
            shade.b *= 0.55f;
        }
    } else if (gReticulePowerBarLastFraction > fraction) {
        if (flag) {
            shade.r *= 0.75f;
            shade.g *= 0.75f;
            shade.b *= 0.75f;
        } else {
            shade.r = probeR;
            shade.g = probeG;
            shade.b = probeB;
            shade.a = probeA;
        }
    }
    gReticulePowerBarLastFraction = fraction;
    left->mOrder = (u16)(2.0f + ((f32)(u16)(gDrawLayerCount - 5) - 0.01f));
    sVec2 still;
    still.x = (f32)sin(none);
    still.y = (f32)cos(none);
    left->setRotation(still);
    left->setPos(at);
    left->setScale(scales);
    left->setColour(shade);
    left->mFlags &= ~0x40;
    left->draw(0, 0, 0);
    drawStateSetDepthUpdate(depthUpdate);
    drawStateSetDepthTest(depthTest);
}

// the component for the HUD: no object, the radar's screen position from the variables, a 160 x 160 view
// object at 150 x 150 inside 640 x 480, zoom 4, turned pi / 2, with the level's four map sprites and widget 10
cHUDRadar::cHUDRadar(cHUD* hud, cHUDVariables* variables)
    : mFanTargetId(gNoObject[0]), mCentre(kVec2Zero), mViewSize(kVec2Zero), mbZooming(0), mbFanShown(0) {
    mbLocked = 0;
    mBeepInterval = 0.0f;
    mBeepTimer = 0.0f;
    mLastBeep = 0.0f;
    mpPartner = 0;
    mbPartnerInRange = 1;
    sRadarResetValue = 0.0f;
    mpHUD = hud;
    mpVariables = variables;
    mCentre.x = vec2Of(variables->mRadarScreenPos).x;
    mCentre.y = vec2Of(variables->mRadarScreenPos).y;
    mViewSize = gMapRenderTargetSize;
    mbZooming = 0;
    mTimer = 0.0f;
    mToggle = 1;
    mMaxMarkers = 32;
    mpWidget1D0 = hud->getWidget(0x9A);
    mpWidget1D4 = mpHUD->getWidget(0xB);
    mVisible = 1;
    sMapView* view = new (gLevelTag, 0) sMapView(mpHUD, 1);
    mpView = view;
    sVec2 half = copyOf(halfOf(gMapRenderTargetSize));
    view->mCentre = half;
    mapViewComputeCorners(view);
    mpView->mDrawCentre = kRadarViewWindowSize;
    mpView->mSize = kRadarMapViewSize;
    mapViewSetRenderTargetSize(mpView, &gMapRenderTargetSize);
    sMapView* hidden = mpView;
    hidden->mShowMarkedUnit = 0;
    hidden->mRecordLines.mVisible = 0;
    mpView->mZoom = 4.0f;
    mpView->mpMarkedUnit = 0;
    mpView->mRotation = 1.5707964f;
    mapViewSetMode(mpView, 1);
    mpView->mbPanWithPointer = 0;
    mapViewSetSprite(mpView, (int)gLevelSettings->mpMapSpriteTL, 0, 0);
    mapViewSetSprite(mpView, (int)gLevelSettings->mpMapSpriteTR, 0, 1);
    mapViewSetSprite(mpView, (int)gLevelSettings->mpMapSpriteTR, 1, 0);
    mapViewSetSprite(mpView, (int)gLevelSettings->mpMapSpriteBL, 1, 1);
    mapViewSetTextureFromSprite(mpView, mpHUD->getWidget(10));
}

cHUDRadar::~cHUDRadar() {
    mpView = 0;
}

// shows the other co-op player on the radar edge while it lives; with no menu open, sets the zoom from the own
// unit's radar range, refreshes the radar list around it (and the lock beep), centres the view on it and turns it with
// the local view
void cHUDRadar::update() {
    cOrderUnit* own;
    cRadarBlipList* radar;
    int me = cCoopMarkers::getLocalPlayer();
    if (me >= 0) {
        cNetObject* other = gGame.mpSession->mpPlayerUnits->getSlotObject(1 - me);
        if (other) {
            if (!objectIsLive((cObject*)other)) {
                cObjectId id = {(u32)idOf(other)};
                hudRemoveRadarEdgeObject(mpHUD, id);
                mpPartner = 0;
            } else if (!mpPartner || other != mpPartner) {
                if (mpPartner) {
                    cObjectId old = {(u32)idOf(mpPartner)};
                    hudRemoveRadarEdgeObject(mpHUD, old);
                }
                cObjectId id = {(u32)idOf(other)};
                hudAddRadarEdgeObject(mpHUD, id, *(const sU8Color*)gProbeColour, 3);
                mpPartner = other;
            }
        }
    }
    if (!hudIsPauseFrameActive(mpHUD)) {
        own = mpHUD->mpOwnUnit;
        if (own) {
            mRange = own->getInfo()->mRadarRange;
            f32 span = 2.0f * mRange / gMapRenderTargetSize.x;
            f32 width = mpView->mWorldSize.x;
            mpView->mZoom = width / 640.0f / span;
            radar = gRadarBlipList;
            radarListSetArmyOfUnit(radar, (cUnit*)own);
            radar->mRadius = mRange;
            radarListQueryAround(radar, &own->getBody()->mPosition);
            mapComponentUpdateLockBeep(this);
        }
        sVec2 centre;
        centre.x = mpHUD->mpOwnUnit->mPosition.x;
        centre.y = mpHUD->mpOwnUnit->mPosition.z;
        mpView->mRecordWorldPos = centre;
        mapViewSetCentre(mpView, &centre);
        mpView->mRotation = atan2Of(getView(mpHUD->mHUDNumber)->mAttach.mForward.x,
                                 getView(mpHUD->mHUDNumber)->mAttach.mForward.z);
        mapViewUpdate(mpView);
        hudUpdateToggleTimer(this);
    }
}

// how far inside the lock range dist is, 0 at the range, 1 five short of it
static inline f32 lockNearness(cUnit* own, f32 dist) {
    f32 span = ((cOrderUnit*)own)->getSightRange() - gLockBeepRangeMargin;
    return (((cOrderUnit*)own)->getSightRange() - dist) / span;
}

// while the own unit (kind 7) has a lock (mpNearestHostile, squared distance mNearestHostileDistSq), beeps (sound 0x1C) at an
// interval from 1.25 s far off to 0.2 s within 5 of its range
extern "C" void mapComponentUpdateLockBeep(cHUDRadar* self) {
    cUnit* own = (cUnit*)self->mpHUD->mpOwnUnit;
    if (own && ((cOrderUnit*)own)->getGroupType() == 7) {
        f32 distSq = own->mNearestHostileDistSq;
        if (own->mpNearestHostile) {
            f32 nearness = lockNearness(own, psSqrtNewton(distSq));
            self->mBeepInterval = lerpf(gBeepIntervalFar, gBeepIntervalNear, clampByOd(nearness, 0.0f, 1.0f));
            f32 now = gGameTime;
            if (now > self->mLastBeep + self->mBeepInterval) {
                int voice = hudPlaySoundAtCamera(self->mpHUD, 0x1C, 0, 0);
                if (voice) {
                    soundSetVoiceVolume(voice, gLockBeepVolume);
                }
                self->mLastBeep = now;
            }
        }
    }
}

// while visible, the radar shown and no menu open: the view object, the frame, the own unit's
// marker, the waypoint of the controller and the object, along the view's heading
void cHUDRadar::render() {
    if (!mVisible || mpVariables->mShowRadar != 1 || hudIsPauseFrameActive(mpHUD)) {
        return;
    }
    sVec2 heading;
    heading.x = getView(mpHUD->mHUDNumber)->mAttach.mForward.x;
    heading.y = getView(mpHUD->mHUDNumber)->mAttach.mForward.z;
    f32 lengthSq = heading.x * heading.x + heading.y * heading.y;
    f32 length = psSqrtNewton(lengthSq);
    if (length > 1e-6f) {
        heading.x *= 1.0f / length;
        heading.y *= 1.0f / length;
    } else {
        heading.y = 0.0f;
        heading.x = 0.0f;
    }
    hudPlaceViewObject(this);
    mapComponentDrawFrame(this);
    mapComponentDrawOwnMarker(this);
    cPlayerController* controller =
        (cPlayerController*)gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : mpHUD->mHUDNumber];
    cOrderUnit* waypoint = controller->mpOwnUnit;
    if (waypoint) {
        mapComponentDrawBlips(this, &waypoint->getBody()->mPosition, &heading);
    }
    if (mFanTargetId != gNoObject[0]) {
        mapComponentDrawObjectFan(this, &heading);
    }
}

static inline void turnSprite(cSprite* sprite, f32 angle) {
    sVec2 turn;
    turn.x = (f32)sin(angle);
    turn.y = (f32)cos(angle);
    sprite->setRotation(turn);
}

// the frame (widget 0x0B) at the component's position, turned with the local view, faded with mAlphaScale
extern "C" void mapComponentDrawFrame(cHUDRadar* self) {
    f32 angle = atan2Of(getView(self->mpHUD->mHUDNumber)->mAttach.mForward.x,
                        getView(self->mpHUD->mHUDNumber)->mAttach.mForward.z);
    sU8Color colour;
    colour.r = 0xFF;
    colour.g = 0xFF;
    colour.b = 0xFF;
    colour.a = 0xFF;
    colour.a = (u8)(colour.a * self->mAlphaScale);
    cSprite* frame = (cSprite*)self->mpWidget1D4;
    frame->setColour(colour);
    ((cSprite*)self->mpWidget1D4)->setScale(gRadarFrameScale);
    turnSprite((cSprite*)self->mpWidget1D4, angle);
    ((cSprite*)self->mpWidget1D4)->mOrder = (u16)((f32)(u16)(gDrawLayerCount - 5) - 0.025f);
    ((cSprite*)self->mpWidget1D4)->mPos = self->mCentre;
    ((cSprite*)self->mpWidget1D4)->draw(1, 1, 0);
}

extern "C" void hudPlaceViewObject(cHUDRadar* self) {
    sVec2 centre = sRadarViewSize;
    sMapView* view = self->mpView;
    view->mDrawSize = centre;
    self->mpView->setColour(0x91, 0, 0, 255);
    self->mpView->mDrawCentre = self->mCentre;
    self->mpView->mDrawOrder = (f32)(u16)(gDrawLayerCount - 5) - 0.025f;
    mapViewDraw(self->mpView);
}

// the centre mark (widget 0xF4) and the own unit's marker in its army colour, turned by its heading
// against the local view's
extern "C" void mapComponentDrawOwnMarker(cHUDRadar* self) {
    sU8Color probe;
    probe.r = gProbeColour[0];
    probe.g = gProbeColour[1];
    probe.b = gProbeColour[2];
    probe.a = gProbeColour[3];
    cSprite* mark = self->mpHUD->getWidget(0xF4);
    mark->setColour(probe);
    sVec2 markScale;
    markScale.x = gRadarCentreMarkScale;
    markScale.y = gRadarCentreMarkScale;
    mark->setScale(markScale);
    mark->mPos.x = self->mCentre.x;
    mark->mPos.y = self->mCentre.y;
    mark->mOrder = (u16)((f32)(u16)(gDrawLayerCount - 5) - 0.025f);
    mark->draw(1, 1, 0);
    cOrderUnit* own = self->mpHUD->mpOwnUnit;
    cSprite* marker = hudGetUnitMapMarker((cUnit*)own, 1);
    if (marker) {
        probe = colourOfWord(unitGetArmyColour((cUnit*)own));
        marker->setColour(probe);
        f32 heading = atan2Of(own->mForward.x, own->mForward.z);
        f32 angle = atan2Of(getView(self->mpHUD->mHUDNumber)->mAttach.mForward.x,
                            getView(self->mpHUD->mHUDNumber)->mAttach.mForward.z) - heading;
        sVec2 turn;
        turn.x = (f32)sin(angle);
        turn.y = (f32)cos(angle);
        marker->setRotation(turn);
        marker->mPos.x = self->mCentre.x;
        marker->mPos.y = self->mCentre.y;
        marker->mOrder = (u16)((f32)(u16)(gDrawLayerCount - 5) - 0.025f);
        marker->draw(1, 1, 0);
    }
}

// One wedge of the object's fan: the component's centre and the radar's rim at the two angles (as shorts)
static inline void drawFanWedge(cHUDRadar* self, f32 from, f32 to, f32 halfX, f32 halfY, const sU8Color* inner,
                                const sU8Color* outer, s16* centre, s16* a, s16* b) {
    centre[0] = (s16)self->mCentre.x;
    centre[1] = (s16)self->mCentre.y;
    a[0] = (s16)(halfX * (f32)sin(from) + self->mCentre.x);
    a[1] = (s16)(self->mCentre.y - halfY * (f32)cos(from));
    b[0] = (s16)(halfX * (f32)sin(to) + self->mCentre.x);
    b[1] = (s16)(self->mCentre.y - halfY * (f32)cos(to));
    draw2dTriangleShorts(centre, a, b, (const u8*)inner, (const u8*)outer, (const u8*)outer, (u16)(gDrawLayerCount - 5));
}

// the vector's xyz all zero
static inline bool isZeroXyz(const sVector4& v) {
    if (v.x == 0.0f && v.y == 0.0f && v.z == 0.0f) {
        return true;
    }
    return false;
}

f32 radarCommandBarOffset(f32 value) {
    return value * 170.0f;
}

// the view object's window (150 x 150)
extern const sVec2 kRadarViewWindowSize = {150.0f, 150.0f};

// the fan towards the object (mFanTargetId) from the controller's unit: wedges of pi / 15 on both sides of its
// direction, wider and fainter the nearer it is (up to 0.95 of the radar's range squared)
extern "C" void mapComponentDrawObjectFan(cHUDRadar* self, const sVec2* heading) {
    f32 spin = 0.0f;
    sU8Color inner;
    inner.r = 0xEC;
    inner.g = 0xFF;
    inner.b = 0x10;
    inner.a = 0xC8;
    sU8Color outer;
    outer.r = 0xEC;
    outer.g = 0xFF;
    outer.b = 0x10;
    outer.a = 0;
    cObject* object = (cObject*)findObject(*(cObjectId*)&self->mFanTargetId);
    cPlayerController* controller =
        (cPlayerController*)gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : self->mpHUD->mHUDNumber];
    cOrderUnit* own = controller->mpOwnUnit;
    if (!object || !own) {
        return;
    }
    s16 centre[2];
    s16 a[2];
    s16 b[2];
    sVector4 back;
    back.x = 0.0f;
    back.y = 0.0f;
    back.z = -1.0f;
    back.w = 0.0f;
    cOrderUnit* from = own->getBody();
    sVector4 flat;
    cOrderUnit* to = ((cOrderUnit*)object)->getBody();
    sVector4 delta;
    psSubVec3(&delta, &to->mPosition, &from->mPosition);
    delta.w = to->mPosition.w;
    flat.x = delta.x;
    flat.z = delta.z;
    flat.w = delta.w;
    flat.y = 0.0f;
    f32 lengthSq = 0.0f;
    if (isZeroXyz(flat)) {
        psCopyVec4Pairs(flat, &back);
    } else {
        lengthSq = psLengthSq3(&flat);
    }
    f32 scale = 1.0f;
    if (scale - 0.01f < 0.0f) {
        scale = 0.01f;
    }
    lengthSq /= scale;
    f32 nearness = lengthSq / (self->mRange * self->mRange);
    if (kNearlyOne - nearness < 0.0f) {
        nearness = kNearlyOne;
    }
    f32 width = 3.1415927f * (1.0f - nearness);
    inner.a = (u8)(inner.a * (0.7f * nearness));
    drawStateSetBlendMode(2);
    int wedges = (int)(width / 0.20943952f);
    f32 halfY = gMapRenderTargetSize.y / 2.0f;
    f32 halfX = gMapRenderTargetSize.x / 2.0f;
    f32 direction;
    if (flat.z == 0.0f) {
        direction = 1.5707964f;
        if (flat.x < 0.0f) {
            direction = -1.5707964f;
        }
    } else {
        direction = atanf(flat.x / flat.z);
        if (flat.z < 0.0f) {
            direction += 3.1415927f;
        }
    }
    direction += spin;
    f32 angle = direction;
    for (int i = 0; i < wedges; i++) {
        drawFanWedge(self, angle, angle - 0.20943952f, halfX, halfY, &inner, &outer, centre, a, b);
        angle -= 0.20943952f;
    }
    drawFanWedge(self, angle, direction - width, halfX, halfY, &inner, &outer, centre, a, b);
    angle = direction;
    for (int i = 0; i < wedges; i++) {
        drawFanWedge(self, angle, 0.20943952f + angle, halfX, halfY, &inner, &outer, centre, a, b);
        angle += 0.20943952f;
    }
    drawFanWedge(self, angle, direction + width, halfX, halfY, &inner, &outer, centre, a, b);
    drawStateSetBlendMode(1);
}

extern "C" u32 radarGetArmyColour(void*, u32 army) {
    return armyGetColour(army);
}

static inline f32 clampHiLo(f32 x, f32 hi, f32 lo) { f32 r; f32 d = hi - x; if (d >= 0.0f) { r = x; } else { r = hi; } d = r - lo; if (d < 0.0f) { r = lo; } return r; }
// the radar's blips: every listed object (not an undetected invisible one, not the own unit) whose place
// relative to pos, turned with the heading, falls inside the radar, the other co-op player's last (on top),
// then the two edge markers
extern "C" void mapComponentDrawBlips(cHUDRadar* self, const sVector4* pos, const sVec2* heading) {
    cRadarBlip* entry;
    cRadarBlipList* radar;
    u32 i;
    u32 count;
    cNetObject* partner;
    radar = gRadarBlipList;
    f32 time = gGameTime;
    f32 now = (f32)(u32)time;
    int me = cCoopMarkers::getLocalPlayer();
    partner = 0;
    if (me >= 0) {
        partner = gGame.mpSession->mpPlayerUnits->getSlotObject(1 - me);
    }
    count = radar->mCount;
    f32 inverse = 1.0f / self->mRange;
    self->mbPartnerInRange = 0;
    int partnerIndex = -1;
    f32 radius = 0.5f * vec2Of(self->mpVariables->mRadarScreenSize).x;
    f32 scaleY = 0.5f * gMapRenderTargetSize.y * inverse;
    f32 scaleX = 0.5f * gMapRenderTargetSize.x * inverse;
    radius *= radius;
    entry = radar->mEntries;
    for (i = 0; i < count; entry++, i++) {
        if ((!entry->mpUnit || !entry->mpUnit->mbInvisible ||
             unitIsInvisDetectedByArmy(entry->mpUnit, ((cUnit*)self->mpHUD->mpOwnUnit)->mOwnerArmy)) &&
            (cOrderUnit*)entry->mpUnit != self->mpHUD->mpOwnUnit) {
            sVec2 delta;
            sVec2 screen;
            delta.x = entry->mX - pos->x;
            delta.y = entry->mZ - pos->z;
            f32 across = scaleX * (-heading->x * delta.y + heading->y * delta.x);
            f32 along = scaleY * (heading->x * delta.x + heading->y * delta.y);
            screen.x = across + vec2Of(self->mpVariables->mRadarScreenPos).x;
            screen.y = vec2Of(self->mpVariables->mRadarScreenPos).y - along;
            sVec2 off = screen - vec2Of(self->mpVariables->mRadarScreenPos);
            if (off.x * off.x + off.y * off.y < radius) {
                if ((cNetObject*)entry->mpUnit == partner) {
                    self->mbPartnerInRange = 1;
                    partnerIndex = i;
                } else {
                    mapComponentDrawBlip(self, entry, heading, &delta);
                }
            }
        }
    }
    if (self->mbPartnerInRange) {
        sVec2 delta;
        delta.x = radar->mEntries[partnerIndex].mX - pos->x;
        delta.y = radar->mEntries[partnerIndex].mZ - pos->z;
        mapComponentDrawBlip(self, &radar->mEntries[partnerIndex], heading, &delta);
    }
    mapComponentDrawSideBlips(self, pos, heading, 0);
    mapComponentDrawSideBlips(self, pos, heading, 1);
}

// a map offset turned into the heading's frame and scaled to the radar: the screen steps across and along the heading
static inline void radarStep(f32& across, f32& along, f32 inverse, const sVec2* heading, sVec2* delta) {
    f32 x = 0.5f * gMapRenderTargetSize.x * inverse * (-heading->x * delta->y + heading->y * delta->x);
    f32 y = 0.5f * gMapRenderTargetSize.y * inverse * (heading->x * delta->x + heading->y * delta->y);
    across = x;
    along = y;
}

// one blip, when inside the radar: the unit's map marker in its army's colour (the probe colour for
// the widgets 0x14-0x16), faded with the unit and the component, turned by its heading against the view's (not for the
// local player's units and the players: gRadarPlayerBlipAngle); a submerged submarine shows as widget 0x11 (its colour brighter)
// when the own unit detects it, else not at all
extern "C" void mapComponentDrawBlip(cHUDRadar* self, cRadarBlip* __restrict entry, const sVec2* heading, sVec2* delta) {
    sU8Color colour;
    sU8Color bright;
    f32 angle;
    sVec2 screen;
    f32 inverse = 1.0f / self->mRange;
    f32 across;
    f32 along;
    radarStep(across, along, inverse, heading, delta);
    screen.x = across + vec2Of(self->mpVariables->mRadarScreenPos).x;
    screen.y = vec2Of(self->mpVariables->mRadarScreenPos).y - along;
    sVec2 off = screen - vec2Of(self->mpVariables->mRadarScreenPos);
    f32 lengthSq = off.x * off.x + off.y * off.y;
    if (psSqrtNewton(lengthSq) > 0.5f * vec2Of(self->mpVariables->mRadarScreenSize).x) {
        return;
    }
    cSprite* sprite = hudGetUnitMapMarker(entry->mpUnit, 0);
    if (sprite) {
        int army = ((cOrderUnit*)entry->mpUnit)->getEffectiveArmy();
        if (!(sprite == self->mpHUD->getWidget(0x14) || sprite == self->mpHUD->getWidget(0x15) ||
            sprite == self->mpHUD->getWidget(0x16))) {
            colour = colourOfWord(radarGetArmyColour(self, army));
        } else {
            colour.r = gProbeColour[0];
            colour.g = gProbeColour[1];
            colour.b = gProbeColour[2];
            colour.a = gProbeColour[3];
        }
        colour.a = (u8)(colour.a * entry->mpUnit->getInvisibilityAlpha());
        colour.a = (u8)(colour.a * self->mAlphaScale);
        f32 unitAngle = 0.0f;
        f32 viewAngle = unitAngle;
        sprite->setColour(colour);
        if (entry->mpUnit->getGroupType() != 0x19) {
            unitAngle = atan2Of(((cOrderUnit*)entry->mpUnit)->mForward.x, ((cOrderUnit*)entry->mpUnit)->mForward.z);
            viewAngle = atan2Of(getView(self->mpHUD->mHUDNumber)->mAttach.mForward.x,
                                getView(self->mpHUD->mHUDNumber)->mAttach.mForward.z);
        }
        if (unitIsCommandedByLocalPlayer(gPlayerControllers, (cNetObject*)entry->mpUnit) ||
            gGame.mpSession->mpPlayerUnits->isPlayerObject((cNetObject*)entry->mpUnit)) {
            rotateSprite(sprite, gRadarPlayerBlipAngle);
        } else {
            angle = viewAngle - unitAngle;
            rotateSprite(sprite, angle);
        }
        bool submerged = false;
        if (entry->mpUnit->isKindOf(&cWaterVehicle::sClass) && ((cWaterVehicle*)entry->mpUnit)->mSubmerged > 0.9f) {
            submerged = true;
        }
        if (submerged) {
            if (unitCanDetectInvisOf((cUnit*)self->mpHUD->mpOwnUnit, entry->mpUnit)) {
                bright = colourOfWord(*(u32*)&sprite->mColour);
                bright.r = (u8)(1.1f * bright.r);
                bright.g = (u8)(1.1f * bright.g);
                bright.b = (u8)(1.1f * bright.b);
                sprite = self->mpHUD->getWidget(0x11);
                sprite->setColour(bright);
                sprite->setScale(gRadarSubmergedBlipScale);
                sprite->mPos.x = screen.x;
                sprite->mPos.y = screen.y;
                sprite->mOrder = (u16)((f32)(u16)(gDrawLayerCount - 5) - 0.025f);
                sprite->draw(1, 1, 0);
            }
        } else {
            sprite->mOrder = (u16)((f32)(u16)(gDrawLayerCount - 5) - 0.025f);
            sprite->mPos.x = screen.x;
            sprite->mPos.y = screen.y;
            sprite->draw(1, 1, 0);
        }
        sprite->setScale(gRadarBlipScale);
    }
}

static inline f32 gameSeconds() { return gGameTime; }

// the draw order of the radar's sprites: five layers below the top
static inline u16 radarOrder() {
    return (u16)((f32)(u16)(gDrawLayerCount - 5) - 0.025f);
}

// The listed object mapComponentDrawSideBlips is working on (later the unit its marker is attached to).
struct sListedObject {
    cObject* mpObject;
};

// the listed objects of one side (0: kinds other than 0, the blip widget 0x13; 1: kind 0, with the arrow widget 0xD7
// faded in and out with the toggle timer): each object (a flashing one only for half of its period of 0.5 (in hundreds of ids)) placed
// on the radar from its offset to pos turned by heading; inside the radar's circle at its place, outside it on the edge,
// turned towards it. Kind 2 is drawn with the blip, kind 3 with widget 0x16 unless mbPartnerInRange is set, the others with widget 1;
// an objective marker attached to a unit takes the unit's marker colour
extern "C" void mapComponentDrawSideBlips(cHUDRadar* self, const sVector4* pos, const sVec2* heading, u32 side) {
    sListedObject listed;
    f32 inverse = 1.0f / self->mRange;
    cSprite* arrow;
    if (side) {
        arrow = self->mpHUD->getWidget(0xD7);
    } else {
        arrow = 0;
    }
    cSprite* blip;
    if (side) {
        blip = 0;
    } else {
        blip = self->mpHUD->getWidget(0x13);
    }
    cSprite* square = self->mpHUD->getWidget(1);
    cSprite* diamond = self->mpHUD->getWidget(0x16);
    f32 timer = self->mTimer;
    if (self->mToggle) {
        timer = sTimerLimits.mReverseTime - timer;
    }
    f32 range = sTimerLimits.mMax - sTimerLimits.mMin;
    f32 fade = clamp01b((timer - sTimerLimits.mMin) / range);
    for (int i = 0; i < 32; i++) {
        if (side != (self->mValues[i] == 0)) {
            continue;
        }
        s32 current = self->mIds[i].mValue;
        if (current == gNoObject[0]) {
            continue;
        }
        listed.mpObject = (cObject*)findObject(*(cObjectId*)&self->mIds[i]);
        if (!listed.mpObject) {
            continue;
        }
        if (listed.mpObject->isRadarFlashing() &&
            (f32)fmod((f32)(s32)listed.mpObject->mId / 100.0f + gameSeconds(), 0.5) > 0.25f) {
            continue;
        }
        sVec2 delta;
        delta.x = listed.mpObject->getBody()->mTransform[3][0] - pos->x;
        delta.y = listed.mpObject->getBody()->mTransform[3][2] - pos->z;
        cSprite* sprite = square;
        if (self->mValues[i] == 2) {
            sprite = blip;
        } else if (self->mValues[i] == 3) {
            if (self->mbPartnerInRange) {
                continue;
            }
            sprite = diamond;
        }
        sVec2 screen;
        screen.x = 0.5f * gMapRenderTargetSize.x * inverse * (-heading->x * delta.y + heading->y * delta.x);
        screen.y = 0.5f * gMapRenderTargetSize.y * inverse * (heading->x * delta.x + heading->y * delta.y);
        screen.x += vec2Of(self->mpVariables->mRadarScreenPos).x;
        screen.y = vec2Of(self->mpVariables->mRadarScreenPos).y - screen.y;
        sVec2 off = screen - vec2Of(self->mpVariables->mRadarScreenPos);
        f32 offsetLengthSq = off.x * off.x + off.y * off.y;
        if (psSqrtNewton(offsetLengthSq) < 0.5f * vec2Of(self->mpVariables->mRadarScreenSize).x) {
            // inside: at its place (the direction to it is worked out and not used)
            sVec2 direction;
            direction.x = -heading->x * delta.y + heading->y * delta.x;
            direction.y = -heading->x * delta.x - heading->y * delta.y;
            f32 lengthSq = direction.x * direction.x + direction.y * direction.y;
            if (lengthSq > 0.0f) {
                f32 length = psSqrtNewton(lengthSq);
                if (length > 1e-6f) {
                    f32 scale = 1.0f / length;
                    direction.x *= scale;
                    direction.y *= scale;
                } else {
                    direction.y = 0.0f;
                    direction.x = 0.0f;
                }
            } else {
                direction.x = 0.0f;
                direction.y = 1.0f;
            }
            direction.y = -direction.y;
            direction.x = -direction.x;
            rotateSprite(sprite, gRadarTrackedBlipAngle);
            sU8Color colour = self->mColours[i];
            colour.a = (u8)(colour.a * self->mAlphaScale);
            if (self->mValues[i] == 2 && listed.mpObject->isKindOf(&cObjectiveMarker::sClass)) {
                cUnit* unit = (cUnit*)((cObjectiveMarker*)listed.mpObject)->mAttachedTo;
                if (unit && unit->isKindOf(&cUnit::sClass)) {
                    colour = colourOfWord(*(u32*)&unit->mMarkerColour);
                }
            }
            if (side) {
                sU8Color probe;
                probe.r = gProbeColour[0];
                probe.g = gProbeColour[1];
                probe.b = gProbeColour[2];
                probe.a = gProbeColour[3];
                probe.a = (u8)(probe.a * fade);
                arrow->setColour(probe);
                arrow->setPos(screen);
                arrow->mFlags |= 0x40;
                arrow->mOrder = radarOrder();
                arrow->setScale(gRadarTrackedArrowScale);
                arrow->draw(1, 1, 0);
            }
            sprite->setColour(colour);
            sprite->setPos(screen);
            sprite->mOrder = radarOrder();
            if (diamond == sprite) {
                sprite->setScale(gRadarTrackedDiamondScale);
            } else {
                sprite->setScale(gRadarTrackedSpriteScale);
            }
            sprite->draw(1, 1, 0);
        } else {
            // outside: on the edge, towards it
            sVec2 direction;
            direction.x = -heading->x * delta.y + heading->y * delta.x;
            direction.y = -heading->x * delta.x - heading->y * delta.y;
            f32 lengthSq = direction.x * direction.x + direction.y * direction.y;
            if (lengthSq > 0.0f) {
                f32 length = psSqrtNewton(lengthSq);
                if (length > 1e-6f) {
                    f32 scale = 1.0f / length;
                    direction.x *= scale;
                    direction.y *= scale;
                } else {
                    direction.y = 0.0f;
                    direction.x = 0.0f;
                }
            } else {
                direction.x = 1.0f;
            }
            sVec2 edge;
            f32 centreX, centreY, dirY, halfY, dirX, halfX, x;
            dirX = direction.x;
            x = (centreX = vec2Of(variablesOf(self)->mRadarScreenPos).x) +
                dirX * (halfX = 0.5f * vec2Of(variablesOf(self)->mRadarScreenSize).x);
            edge.x = x;
            edge.y = (centreY = vec2Of(variablesOf(self)->mRadarScreenPos).y) +
                     (dirY = direction.y) * (halfY = 0.5f * vec2Of(variablesOf(self)->mRadarScreenSize).y);
            direction.y = -direction.y;
            direction.x = -direction.x;
            rotateSprite(sprite, gRadarEdgeBlipAngle);
            if (side) {
                sU8Color probe;
                probe.r = gProbeColour[0];
                probe.g = gProbeColour[1];
                probe.b = gProbeColour[2];
                probe.a = gProbeColour[3];
                probe.a = (u8)(probe.a * fade);
                arrow->setColour(probe);
                arrow->mFlags |= 0x40;
                arrow->setPos(edge);
                arrow->mOrder = radarOrder();
                arrow->setScale(gRadarEdgeArrowScale);
                arrow->draw(1, 1, 0);
            }
            sU8Color colour = self->mColours[i];
            if (self->mValues[i] == 2 && listed.mpObject->isKindOf(&cObjectiveMarker::sClass)) {
                cUnit* unit = (cUnit*)((cObjectiveMarker*)listed.mpObject)->mAttachedTo;
                if (unit && unit->isKindOf(&cUnit::sClass)) {
                    colour = colourOfWord(*(u32*)&unit->mMarkerColour);
                }
            }
            colour.a = (u8)(colour.a * self->mAlphaScale);
            sprite->setColour(colour);
            sprite->mOrder = radarOrder();
            sprite->setPos(edge);
            if (diamond == sprite) {
                sprite->setScale(gRadarEdgeDiamondScale);
            } else {
                sprite->setScale(gRadarEdgeSpriteScale);
            }
            sprite->draw(1, 1, 0);
        }
    }
}

extern "C" void hudUpdateToggleTimer(cHUDRadar* self) {
    f32 dt = gFrameTime;
    self->mTimer += dt;
    self->mTimer = clampHiLo(self->mTimer, sTimerLimits.mMax, sTimerLimits.mMin);
    f32 most = sTimerLimits.mMax;
    if (self->mTimer >= most) {
        self->mTimer = 0.0f;
        self->mToggle = !self->mToggle;
    }
}

// the unit's marker on the map: none for a unit hidden from the map (draw flag 0x1000); the own or a player's
// unit (index 0) its HUD element at the own scale; otherwise the widget of its group type (a submerged submarine its own;
// a building its icon)
extern "C" cSprite* hudGetUnitMapMarker(cUnit* unit, int index) {
    cSprite* sprite;
    if (unit->mDrawFlags & 0x1000) {
        sprite = 0;
    } else {
        cHUD* hud = hudGetByPlayerIndex(0);
        if (index == 0 && (unitIsCommandedByLocalPlayer(gPlayerControllers, (cNetObject*)unit) ||
                           gGame.mpSession->mpPlayerUnits->isPlayerObject((cNetObject*)unit))) {
            sprite = hudGetUnitElement(unit, hud);
            if (sprite) {
                sprite->setScale(sMapPlayerBlipScale);
            }
        } else {
            switch (unit->getGroupType()) {
            case 0:
            case 1:
            case 4:
                sprite = hud->getWidget(0xE8);
                sprite->setScale(sMapUnitBlipScale);
                break;
            case 2:
            case 3:
                sprite = hud->getWidget(0xE9);
                sprite->setScale(sMapUnitBlipScale);
                break;
            case 10:
            case 11:
            case 12:
            case 13:
            case 14:
            case 16:
            case 17:
                sprite = hud->getWidget(0xE7);
                sprite->setScale(sMapUnitBlipScale);
                break;
            case 18:
            case 19:
            case 20:
            case 21:
            case 22:
            case 23:
            case 24:
                sprite = hud->getWidget(0xE);
                sprite->setScale(sMapInfantryBlipScale);
                break;
            case 5:
            case 6:
            case 7:
            case 9:
            case 15:
                sprite = hud->getWidget(0xEB);
                sprite->setScale(sMapUnitBlipScale);
                break;
            case 8:
                if (unit->isKindOf(&cWaterVehicle::sClass)) {
                    if (((cWaterVehicle*)unit)->mSubmerged > 0.9f) {
                        sprite = hud->getWidget(0x11);
                        sprite->setScale(sMapUnitBlipScale);
                    } else {
                        sprite = hud->getWidget(0xEC);
                        sprite->setScale(sMapUnitBlipScale);
                    }
                } else {
                    sprite = hud->getWidget(0xEC);
                    sprite->setScale(sMapUnitBlipScale);
                }
                break;
            case 25:
                sprite = hudGetBuildingRadarIcon(unit);
                if (sprite) {
                    sprite->setScale(sMapBuildingBlipScale);
                }
                break;
            default:
                sprite = hud->getWidget(0xE);
                sprite->setScale(sMapUnitBlipScale);
                break;
            }
        }
    }
    return sprite;
}

// a building's icon on the map: a holder's by its state (a capture point's the plain one), else the building's
// by its icon type (none for eNoIconType)
extern "C" cSprite* hudGetBuildingRadarIcon(cUnit* unit) {
    if (!unit->isKindOf(&cBuildingImp::sClass)) {
        return 0;
    }
    cHUD* hud = hudGetByPlayerIndex(0);
    cBuildingImp* building = reinterpret_cast<cBuildingImp*>(unit);
    cUnitHolder* holder = building->getUnitHolder();
    cSprite* sprite = 0;
    if (holder) {
        if (unit->isKindOf(&cCapturePoint::sClass)) {
            sprite = hud->getWidget(0x79);
        } else {
            switch (holder->mType) {
            case 0:
                sprite = hud->getWidget(0xED);
                break;
            case 1:
                sprite = hud->getWidget(0xEE);
                break;
            case 2:
                sprite = hud->getWidget(0xEF);
                break;
            case 3:
                sprite = hud->getWidget(0xF0);
                break;
            case 4:
                sprite = hud->getWidget(0xF1);
                break;
            }
        }
    } else {
        switch (building->getBase()->mBuildingIconType) {
        case 0:
            sprite = hud->getWidget(0xF6);
            break;
        case 1:
            sprite = hud->getWidget(0xF7);
            break;
        case 2:
            sprite = hud->getWidget(0xF5);
            break;
        case 3:
            sprite = hud->getWidget(0xF3);
            break;
        case -1:
            sprite = 0;
            break;
        default:
            sprite = hud->getWidget(0x79);
            break;
        }
    }
    return sprite;
}

extern "C" void hudSetObjectColour(cHUDRadar* self, const cObjectId* id, const sU8Color* colour, int value) {
    for (int i = 0; i < 32; i++) {
        s32 current = self->mIds[i].mValue;
        if (current == (s32)id->mValue) {
            self->mColours[i] = *colour;
            return;
        }
    }
    for (int i = 0; i < 32; i++) {
        s32 current = self->mIds[i].mValue;
        if (current == gNoObject[0]) {
            self->mIds[i].mValue = id->mValue;
            self->mColours[i] = *colour;
            self->mValues[i] = value;
            return;
        }
    }
}

extern "C" void hudRemoveObjectColour(cHUDRadar* self, const cObjectId* id) {
    for (int i = 0; i < 32; i++) {
        s32 current = self->mIds[i].mValue;
        if (current == (s32)id->mValue) {
            self->mIds[i].mValue = gNoObject[0];
            return;
        }
    }
}

void cHUDRadar::renderToTarget() {
    int saved = tevExchangeColourScale(0);
    mapViewRenderToTarget(mpView);
    tevExchangeColourScale(saved);
}

void cHUDRadar::drawView() {
    mapViewDraw(mpView);
}

// named consts, defined after their users: the markers' scale (0.7) and
// the buildings' icons' (1)
const f32 sMapUnitBlipScale = 0.7f;
const f32 sMapBuildingBlipScale = 1.0f;
