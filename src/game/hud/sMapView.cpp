// The map view object sMapView: a rectangle of
// the screen that shows the map, with an optional render target.
#include "game/scalar_ops.h"
#include "game/cObject.h"
#include "game/sMapView.h"
#include "game/cTextureRenderTarget.h"
#include "game/sprite_unit_calls.h"
#include "game/cSprite.h"
#include "game/sSpriteBasetype.h"
#include "game/cHUD.h"
#include "game/frame_time.h"
#include "game/net/game_globals.h"
#include "game/net/cOrderUnit.h"
#include "game/net/cObjectPoolList.h"
#include "game/cPoolVisitor.h"
#include "game/cUnit.h"
#include "game/cUnitBase.h"
#include "game/sControllerStateSet.h"
#include "game/cHUDMap.h"
#include "game/msl_math_calls.h"
#include "game/cLevelSettings.h"
#include "game/cMapZone.h"
#include "game/cTexture.h"
#include "game/cMatrix4x4.h"
#include "game/cWaterVehicle.h"
#include "game/cCapturePoint.h"
#include "game/sGUIState.h"
#include "game/net/relation_calls.h"
#include "game/cHUDRadar.h"
#include "game/findObject.h"
#include "game/cObjectiveMarker.h"
#include "game/cUnitCarrier.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cPlayerController.h"
#include "game/net/cGame.h"
#include "game/net/cMissionData.h"
#include "game/cFontTable.h"
#include "game/cViewer.h"
#include "game/sGraphicsState.h"
#include "revolution/GX/GXTransform.h"
#include "revolution/GX/GXAttr.h"
#include "game/fastSqrt.h"
#include "game/vec_ops.h"
#include "MSL/cmath"
#include "game/sSprite.h"
#include "game/cFont.h"
#include "game/hudTargetMarker.h"
#include "game/drawState.h"
#include "game/hudUnitIcons.h"
#include "game/sU8ColorInit.h"

extern "C" {
int unitCanDetectInvisOf(cUnit* unit, cUnit* other);
int unitIsHostileTo(cUnit* unit, cUnit* other);                         // cUnit
int unitHasBuildingGroupType(cUnit* unit);
void hudDrawUnitMarker(cUnit* unit, sU8Color colour, f32 scale, sVec2* pos, cHUD* hud);
}

extern const sVec2 kVec2Zero;
extern "C" sVec2 controllerReadPointer(cPlayerController* self);
extern f32 gScreenSizeCopy[];                                               // the screen size (640, 480)
extern cViewer* gCurrentView;                                       // the view being drawn
extern s32 gNoObject[2];                                                 // the id of no object
extern u8 gAlphaLevel;
f32 gMapFacingArrowScale = 2.0f; // the scale of the facing arrow
// the angle of the unit's element: zero
#pragma push
#pragma explicit_zero_data on
f32 gMapUnitIconAngle = 0.0f;
#pragma pop
f32 gMapUnitIconScale = 1.0f; // and its scale
f32 gMapMessageBoxScale = 1.0f; // the scale of the message box
f32 gMapMessageMarkScale = 2.0f;
f32 gMapBlinkMarkerScale = 1.1f; // the markers' scale while drawn
f32 gMapBlinkMarkerRestScale = 1.0f;
f32 gMapMarkerRestScale = 1.0f; // the markers' scale after drawing

// the view's window size; not POD (a copy assignment of its own)
struct sWindowSize {
    f32 x;
    f32 y;
    sWindowSize& operator=(const sWindowSize& o) { x = o.x; y = o.y; return *this; }
};

// pi and -pi (as floats widened)
static const double sMapRotationAngle = 3.1415927410125732;
static const double sMapInverseRotationAngle = -3.1415927410125732;

// a 4-float vector without constructors: its implicit copy is four words
struct sVec4Pod {
    f32 x, y, z, w;
};

static inline sVec2 makeVec(const sVec2& value) {
    sVec2 result;
    result.x = value.x;
    result.y = value.y;
    return result;
}

static inline sVec2 negOf(const sVec2& value) {
    sVec2 result;
    result.x = -value.x;
    result.y = -value.y;
    return result;
}

static inline sVec2 copyOf(const sVec2& value) {
    return value;
}

static inline f32 widescreenX(f32 x, u8 wide) {
    if (wide) {
        f32 offset = 80.0f;
        f32 scale = 0.75f;
        x = scale * x + offset;
    }
    return x;
}

static inline sU8Color colourOfWord(u32 word) {
    union {
        u32 word;
        sU8Color colour;
    } colour;
    colour.word = word;
    return colour.colour;
}

static inline sVec2 vec2Of(sVec2 value) {
    return value;
}

// the neutral markers' colour, built by the static initialiser with its constructor, as
// sUnitGroupData's colour
static sU8ColorInit sPowMarkerColour(0x80, 0x80, 0x80, 0xFF);

// the view for a HUD: zero pairs, 320 x 240 at 640 x 480, a 4096-unit world from -2048, no sprite and no
// render target
sMapView::sMapView(cHUD* hud, s8 index)
    : mCentre(kVec2Zero), mSize(kVec2Zero), mWorldFocus(kVec2Zero), mZoom(4.0f), mpTarget(0) {
    mCentre.x = 320.0f;
    mCentre.y = 240.0f;
    mDrawCentre.x = 320.0f;
    mDrawCentre.y = 240.0f;
    mSize.x = 640.0f;
    mSize.y = 480.0f;
    mBlueTint.r = 0;
    mBlueTint.g = 0;
    mBlueTint.b = 0xFF;
    mBlueTint.a = 200;
    mMagentaTint.r = 0xFF;
    mMagentaTint.g = 0;
    mMagentaTint.b = 0xFF;
    mMagentaTint.a = 200;
    mRecordWorldPos.x = 0.0f;
    mRecordWorldPos.y = 0.0f;
    mWorldCentre.y = 0.0f;
    mWorldCentre.x = 0.0f;
    for (int a = 0; a < 1; a++) {
        for (int b = 0; b < 1; b++) {
            mpSprites[a][b] = 0;
        }
    }
    mpHud = hud;
    mVisible = 1;
    mTargetSize.y = 0.0f;
    mTargetSize.x = 0.0f;
    mMarkedUnitScreenPos.y = 0.0f;
    mMarkedUnitScreenPos.x = 0.0f;
    mpMarkedUnit = 0;
    mOwnScreenPos.y = 0.0f;
    mOwnScreenPos.x = 0.0f;
    mOtherPlayerScreenPos.y = 0.0f;
    mOtherPlayerScreenPos.x = 0.0f;
    mpOtherPlayerUnit = 0;
    mBlinkTime = 0.5f;
    mbClosing = 0;
    mShowMarkedUnit = 0;
    mIndex = index;
    mDrawOrder = (u16)(gDrawLayerCount - 5);
    mbHasSprite = 0;
    mpTargetTexture = 0;
    mpTexture = 0;
    mpTargetSprite = 0;
    mColour.r = gProbeColour[0];
    mColour.g = gProbeColour[1];
    mColour.b = gProbeColour[2];
    mColour.a = gProbeColour[3];
    mMode = 0;
    mbPanWithPointer = 1;
    mDrawSize = mTargetSize;
    mWorldSize.y = 4096.0f;
    mWorldSize.x = 4096.0f;
    mWorldHalf = 0.5f * mWorldSize.x;
    mWorldMin.y = -2048.0f;
    mWorldMin.x = -2048.0f;
    mPanRamp = 1.0f;
}

sMapView::~sMapView() {
    mapViewReleaseTarget(this);
}

extern "C" void mapViewReleaseTarget(sMapView* view) {
    if (view->mpTarget) {
        view->mpTarget->release();
        delete view->mpTarget;
        view->mpTarget = 0;
    }
}

extern "C" void mapViewSetMode(sMapView* view, int mode) {
    view->mMode = mode;
    if (mode == 0) {
        mapViewReleaseTarget(view);
    } else if (mode == 1) {
        if (view->mpTarget == 0) {
            view->mpTarget = new cTextureRenderTarget;
        }
    }
}

// takes a map sprite (corner a, b; the view keeps the first): drawn at the view's position, its layers wrapped,
// its UV corners turned into world units; then the world extent from the level's map zone, made square about its middle
extern "C" void mapViewSetSprite(sMapView* view, int spriteArg, u32 a, u32 b) {
    sSprite* inner;
    cSprite* sprite = (cSprite*)spriteArg;
    if (a < 1 && b < 1) {
        view->mpSprites[a][b] = sprite;
    }
    if (sprite) {
        inner = sprite->mpSprite;
        sprite->mOrder = (u16)(gDrawLayerCount - 5);
        sprite->mPos.x = view->mCentre.x;
        sprite->mPos.y = view->mCentre.y;
        if (inner) {
            spriteSetLayerWrap(inner, 0, 5);
            spriteSetLayerWrap(inner, 1, 5);
        }
        sVec2 from;
        from = copyOf(makeVec(sprite->mTopLeftUV));
        sVec2 to;
        to = copyOf(makeVec(sprite->mBottomRightUV));
        mapViewSpriteUVToWorld(view, from, &view->mWorldTopLeftX, &view->mWorldTopLeftY, sprite);
        mapViewSpriteUVToWorld(view, to, &view->mWorldBottomRightX, &view->mWorldBottomRightY, sprite);
        mapViewUpdateScale(view);
        mapViewComputeCorners(view);
    }
    cMapZone* zone = gLevelSettings->mMapScreenLimits;
    if (zone) {
        sVec2 min;
        sVec2 max;
        zoneGetGroundExtent(zone, &min.x, &max.x);
        f32 sizeX = max.x - min.x;
        f32 sizeZ = max.y - min.y;
        if (sizeZ > sizeX) {
            f32 grow = sizeZ - sizeX;
            sizeX = sizeZ;
            min.x = min.x - 0.5f * grow;
            max.x = 0.5f * grow + max.x;
        } else {
            f32 grow = sizeX - sizeZ;
            sizeZ = sizeX;
            min.y = min.y - 0.5f * grow;
            max.y = 0.5f * grow + max.y;
        }
        view->mWorldMin.x = min.x;
        view->mWorldMin.y = min.y;
        view->mWorldSize.x = sizeX;
        view->mWorldSize.y = sizeZ;
        view->mWorldHalf = 0.5f * view->mWorldSize.x;
        view->mWorldCentre.x = 0.5f * view->mWorldSize.x + view->mWorldMin.x;
        view->mWorldCentre.y = 0.5f * view->mWorldSize.y + view->mWorldMin.y;
    }
}

extern "C" void mapViewSetTextureFromSprite(sMapView* view, cSprite* widget) {
    view->mpTexture = widget->mBase->texture;
}

extern "C" void mapViewComputeCorners(sMapView* view) {
    view->mCorners[2].x = view->mCentre.x - view->mSize.x / 2.0f;
    view->mCorners[2].y = view->mCentre.y - view->mSize.y / 2.0f;
    view->mCorners[0].x = view->mCentre.x + view->mSize.x / 2.0f;
    view->mCorners[0].y = view->mCentre.y - view->mSize.y / 2.0f;
    view->mCorners[1].x = view->mCentre.x + view->mSize.x / 2.0f;
    view->mCorners[1].y = view->mCentre.y + view->mSize.y / 2.0f;
    view->mCorners[3].x = view->mCentre.x - view->mSize.x / 2.0f;
    view->mCorners[3].y = view->mCentre.y + view->mSize.y / 2.0f;
}

extern "C" void mapViewDrawGroundIfVisible(sMapView* view) {
    if (view->mVisible) {
        if (mapViewHasSprite(view)) {
            mapViewDrawGroundQuad(view);
        }
    }
}

extern "C" void mapViewDraw(sMapView* view) {
    if (mapViewHasSprite(view)) {
        if (view->mMode == 0) {
            mapViewDrawDirect(view);
        } else if (view->mMode == 1) {
            mapViewDrawTargetSprite(view);
        }
    }
}

// mode 1: the render target's sprite as a quad of mDrawSize's size turned by mRotation about mDrawCentre, its UVs the
// target's pixels
extern "C" void mapViewDrawTargetSprite(sMapView* view) {
    if (view->mpTargetSprite) {
        spriteBindWithTevColour3(view->mpTargetSprite);
        if (gGraphicsState.mTexCoordGen[1] != 0x1F47841) {
            gGraphicsState.mTexCoordGen[1] = 0x1F47841;
            GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, 0x3C, 0, 0x7D);
        }
        sVec2 size;
        size.x = view->mTargetSize.x * (view->mDrawSize.x / view->mTargetSize.x);
        size.y = view->mTargetSize.y * (view->mDrawSize.y / view->mTargetSize.y);
        sVec2 half;
        half.x = 0.5f * size.x;
        half.y = 0.5f * size.y;
        sVec2 rot;
        rot.x = (f32)sin(view->mRotation);
        rot.y = (f32)cos(view->mRotation);
        sVec2 uv0 = {0.0f, 0.0f};
        sVec2 uv1 = {0.0f, 0.0f};
        uv1.x = view->mTargetSize.x;
        sVec2 uv3 = {0.0f, 0.0f};
        uv3.y = view->mTargetSize.y;
        sVec2 uv2;
        uv2.x = view->mTargetSize.x;
        uv2.y = view->mTargetSize.y;
        sVec2 p0;
        sVec2 p1;
        sVec2 p3;
        sVec2 p2;
        sVec2 corner = negOf(half);
        p0.x = corner.x * rot.y + corner.y * rot.x;
        p0.y = corner.y * rot.y + -(corner.x * rot.x);
        p2 = negOf(p0);
        corner.x = half.x;
        p1.x = corner.x * rot.y + corner.y * rot.x;
        p1.y = corner.y * rot.y + -(corner.x * rot.x);
        p3 = negOf(p1);
        p0.x += view->mDrawCentre.x;
        p0.y += view->mDrawCentre.y;
        p1.x += view->mDrawCentre.x;
        p1.y += view->mDrawCentre.y;
        p3.x += view->mDrawCentre.x;
        p3.y += view->mDrawCentre.y;
        p2.x += view->mDrawCentre.x;
        p2.y += view->mDrawCentre.y;
        u8 wide = gWideScreen;
        p0.x = widescreenX(p0.x, wide);
        p1.x = widescreenX(p1.x, wide);
        p2.x = widescreenX(p2.x, wide);
        p3.x = widescreenX(p3.x, wide);
        if (gAlphaLevel != 0xFF) {
            gAlphaLevel = 0xFF;
        }
        draw2dTexturedQuad(&p0, &p1, &p2, &p3, &uv0, &uv1, &uv2, &uv3, (u16)view->mDrawOrder, (sU8Color*)gProbeColour);
    }
}

// mode 0: the map drawn straight to the screen, scissored to the view (kept on the screen; one pixel in for the
// second view), the current view's viewport moved there meanwhile
extern "C" void mapViewDrawDirect(sMapView* view) {
    if (view->mVisible) {
        sVec2 corner;
        sVec2 centre = view->mCentre;
        sVec2 edge;
        sVec2 size = view->mTargetSize;
        edge.x = view->mCentre.x - 0.5f * size.x;
        if (edge.x < 1.0f) {
            centre.x = 0.5f * size.x;
        }
        edge.x = 0.5f * size.x + view->mCentre.x;
        if (edge.x > gScreenSizeCopy[0]) {
            centre.x = gScreenSizeCopy[0] - 0.5f * size.x;
        }
        edge.y = view->mCentre.y - 0.5f * size.y;
        if (edge.y < 1.0f) {
            centre.y = 0.5f * size.y;
        }
        edge.y = 0.5f * size.y + view->mCentre.y;
        if (edge.y > gScreenSizeCopy[1]) {
            centre.y = gScreenSizeCopy[1] - 0.5f * size.y;
        }
        gCurrentView->mbDrawingMap = 1;
        corner.x = centre.x - 0.5f * size.x;
        corner.y = centre.y - 0.5f * size.y;
        if (view->mIndex == 1) {
            corner.x += 1.0f;
            corner.y += 1.0f;
        }
        gCurrentView->mViewportX = corner.x;
        gCurrentView->mViewportY = corner.y;
        gCurrentView->mScissorWidth = size.x;
        gCurrentView->mScissorHeight = size.y;
        u32 x, y, w, h;
        GXGetScissor(&x, &y, &w, &h);
        if (gGraphicsState.mClipMode) {
            gGraphicsState.mClipMode = 0;
            GXSetClipMode((GXClipMode)0);
        }
        GXSetScissor((u32)corner.x, (u32)corner.y, (u32)size.x, (u32)size.y);
        if (size.y > 3.0f) {
            mapViewDrawGroundQuad(view);
        }
        GXSetScissor(x, y, w, h);
        if (gGraphicsState.mClipMode != 1) {
            gGraphicsState.mClipMode = 1;
            GXSetClipMode((GXClipMode)1);
        }
        gCurrentView->mbDrawingMap = 0;
        gCurrentView->mViewportX = (f32)x;
        gCurrentView->mViewportY = (f32)y;
        gCurrentView->mScissorWidth = (f32)w;
        gCurrentView->mScissorHeight = (f32)h;
    }
}

// cMatrix4x4's float-by-float copy constructor
struct sMatrixCopyStepped {
    f32 m[4][4];
    sMatrixCopyStepped(const cMatrix4x4& other) {
        f32* row0 = &m[0][0];
        f32* row0zw = &m[0][2];
        f32* row1 = &m[1][0];
        f32* row1zw = &m[1][2];
        f32* row2 = &m[2][0];
        f32* row2zw = &m[2][2];
        f32* row3 = &m[3][0];
        *row0++ = other.m[0][0]; *row0++ = other.m[0][1]; *row0zw++ = other.m[0][2]; *row0zw++ = other.m[0][3];
        *row1++ = other.m[1][0]; *row1++ = other.m[1][1]; *row1zw++ = other.m[1][2]; *row1zw++ = other.m[1][3];
        *row2++ = other.m[2][0]; *row2++ = other.m[2][1]; *row2zw++ = other.m[2][2]; *row2zw++ = other.m[2][3];
        *row3++ = other.m[3][0]; *row3++ = other.m[3][1]; *row3++ = other.m[3][2]; *row3 = other.m[3][3];
    }
};

// cMatrix4x4's operator= (four row copies)
static inline void setMatrixRows(cMatrix4x4* dst, const sMatrixCopyStepped& src) {
    psCopyVec4SrcFirst(src.m[0], dst->m[0]);
    psCopyVec4SrcFirst(src.m[1], dst->m[1]);
    psCopyVec4SrcFirst(src.m[2], dst->m[2]);
    psCopyVec4SrcFirst(src.m[3], dst->m[3]);
}

// mode 1: renders the map into the render target (mTargetSize's size) with an identity camera, cleared to mColour,
// then sets up the target's sprite
extern "C" void mapViewRenderToTarget(sMapView* view) {
    cTextureRenderTarget* target = view->mpTarget;
    if (target && view->mMode == 1) {
        if (target->create((u32)view->mTargetSize.x, (u32)view->mTargetSize.y, 4, 0)) {
            cViewer* pass = view->mpTarget->begin(0, 0, (u32)view->mTargetSize.x, (u32)view->mTargetSize.y, 0, 0);
            if (pass) {
                pass->mSlot = 0;
                setMatrixRows(reinterpret_cast<cMatrix4x4*>(&pass->mAttach), sMatrixCopyStepped(gIdentityMatrix));
                view->mpTarget->clear((const u8*)&view->mColour, 1);
                mapViewDrawGroundIfVisible(view);
                view->mpTarget->mbFilterCopy = 0;
                view->mpTarget->end(1, 1, 1);
                mapViewSetupTargetSprite(view);
            }
        }
    }
}

extern "C" void mapViewSetupTargetSprite(sMapView* view) {
    view->mpTargetSprite = view->mpTarget->mSprite;
    view->mpTargetTexture = view->mpTarget->mTexture;
    if (view->mpTexture && view->mpTargetTexture) {
        spriteSetLayerWrap(view->mpTargetSprite, 0, 5);
        spriteSetKind(view->mpTargetSprite, 0, 1);
        spriteSetLayerTexture(view->mpTargetSprite, view->mpTexture, 1);
        spriteSetLayerWrap(view->mpTargetSprite, 1, 5);
        spriteSetKind(view->mpTargetSprite, 1, 1);
        spriteSetBlend(view->mpTargetSprite, 0x10);
        spriteUpdateLayerState(view->mpTargetSprite);
    }
}

// mapViewShowUnit's callers hand the type flags on (it reads three arguments)
static inline void showUnit(sMapView* view, const sVec2* pos, cUnit* unit, u32 typeFlags) {
    ((void (*)(sMapView*, const sVec2*, cUnit*, u32))mapViewShowUnit)(view, pos, unit, typeFlags);
}

// draws the map's contents in the view, scissored as mapViewDrawDirect: the listed objects, the local player's unit at
// mBodyPosition, mpOtherPlayerUnit, the units, the marked unit, the record's lines and the messages
extern "C" void mapViewDrawContents(sMapView* view) {
    if (view->mVisible) {
        sVec2 corner;
        sVec2 centre = view->mCentre;
        sVec2 edge;
        sVec2 size = view->mTargetSize;
        edge.x = view->mCentre.x - 0.5f * size.x;
        if (edge.x < 1.0f) {
            centre.x = 0.5f * size.x;
        }
        edge.x = 0.5f * size.x + view->mCentre.x;
        if (edge.x > gScreenSizeCopy[0]) {
            centre.x = gScreenSizeCopy[0] - 0.5f * size.x;
        }
        edge.y = view->mCentre.y - 0.5f * size.y;
        if (edge.y < 1.0f) {
            centre.y = 0.5f * size.y;
        }
        edge.y = 0.5f * size.y + view->mCentre.y;
        if (edge.y > gScreenSizeCopy[1]) {
            centre.y = gScreenSizeCopy[1] - 0.5f * size.y;
        }
        gCurrentView->mbDrawingMap = 1;
        corner.x = centre.x - 0.5f * size.x;
        gCurrentView->mViewportX = corner.x;
        corner.y = centre.y - 0.5f * size.y;
        gCurrentView->mViewportY = corner.y;
        gCurrentView->mScissorWidth = size.x;
        gCurrentView->mScissorHeight = size.y;
        u32 x, y, w, h;
        GXGetScissor(&x, &y, &w, &h);
        if (gGraphicsState.mClipMode) {
            gGraphicsState.mClipMode = 0;
            GXSetClipMode((GXClipMode)0);
        }
        GXSetScissor((u32)corner.x, (u32)corner.y, (u32)size.x, (u32)size.y);
        if (size.y > 3.0f) {
            mapViewVisitListedObjects(view);
            cPlayerController* controller =
                (cPlayerController*)gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : view->mpHud->mHUDNumber];
            cUnit* ownUnit = (cUnit*)controller->mpOwnUnit;
            sVec2 own = view->mOwnScreenPos;
            mapViewDrawUnitArrow(view, &own, ownUnit);
            sVec2 other = view->mOtherPlayerScreenPos;
            mapViewDrawUnitArrow(view, &other, (cUnit*)view->mpOtherPlayerUnit);
            mapViewDrawMarkers(view);
            if (view->mpMarkedUnit && view->mShowMarkedUnit) {
                showUnit(view, &view->mMarkedUnitScreenPos, (cUnit*)view->mpMarkedUnit, 0);
            }
            hudDrawRecordLines(&view->mRecordLines);
            mapViewDrawMessageBox(view);
        }
        GXSetScissor(x, y, w, h);
        if (gGraphicsState.mClipMode != 1) {
            gGraphicsState.mClipMode = 1;
            GXSetClipMode((GXClipMode)1);
        }
        gCurrentView->mbDrawingMap = 0;
        gCurrentView->mViewportX = (f32)x;
        gCurrentView->mViewportY = (f32)y;
        gCurrentView->mScissorWidth = (f32)w;
        gCurrentView->mScissorHeight = (f32)h;
    }
}

// a live unit on the map: the facing arrow (widget 0xD4) turned to the unit's heading (of the unit in its first
// seat when it has seats), and for the first view its HUD element
extern "C" void mapViewDrawUnitArrow(sMapView* view, const sVec2* pos, cUnit* unit) {
    cSprite* icon;
    if (unit && objectIsLive((cObject*)unit)) {
        cSprite* arrow = view->mpHud->getWidget(0xD4);
        arrow->mOrder = (u16)(gDrawLayerCount - 5);
        cUnit* facing = unit;
        cUnitCarrier* carrier = (cUnitCarrier*)unit;
        if (carrier->getSeats()) {
            cUnit* seated = carrier->getSeatUnit(0);
            if (seated) {
                facing = seated;
            }
        }
        cOrderUnit* body = (cOrderUnit*)facing;
        f32 z = body->mForward.z;
        f32 angle = -(f32)atan2(body->mForward.x, z);
        arrow->setPos(*pos);
        sVec2 arrowScale;
        arrowScale.x = gMapFacingArrowScale;
        arrowScale.y = gMapFacingArrowScale;
        arrow->setScale(arrowScale);
        sVec2 turn;
        turn.x = (f32)sin(angle);
        turn.y = (f32)cos(angle);
        arrow->setRotation(turn);
        arrow->setColour(colourOfWord(*(u32*)gProbeColour));
        arrow->draw(1, 1, 0);
        if (!view->mIndex) {
            icon = (cSprite*)hudGetUnitElement(unit, view->mpHud);
            if (icon) {
                icon->setPos(*pos);
                sVec2 tilt;
                tilt.x = (f32)sin(gMapUnitIconAngle);
                tilt.y = (f32)cos(gMapUnitIconAngle);
                icon->setRotation(tilt);
                icon->setScale(gMapUnitIconScale);
                icon->setColour(colourOfWord(*(u32*)gProbeColour));
                icon->draw(1, 1, 0);
            }
        }
    }
}

// the message box (widget 0x8D, faded with mStepAheadDistance) with text 0x26 55 below its top, and widget 0xC
static inline f32 clampHiLo(f32 x, f32 hi, f32 lo) { f32 r; f32 d = hi - x; if (d >= 0.0f) { r = x; } else { r = hi; } d = r - lo; if (d < 0.0f) { r = lo; } return r; }
extern "C" void mapViewDrawMessageBox(sMapView* view) {
    cSprite* box = view->mpHud->getWidget(0x8D);
    sVec2 pos = {320.0f, 360.0f};
    sU8Color colour;
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    f32 fade = view->mMessageFade;
    colour.a = (u8)(255.0f * clampHiLo(fade, 1.0f, 0.0f));
    box->setColour(colour);
    sVec2 scale;
    scale.x = gMapMessageBoxScale;
    scale.y = gMapMessageBoxScale;
    box->setScale(scale);
    box->setPos(pos);
    box->draw(1, 1, 0);
    const wchar_t* text = gMissionData->getTextAux(0x26)->mpText;
    pos.y += 55.0f;
    textDrawWide(gFontTable.mpFonts[3], text, &pos, &colour, 1, (u16)(gDrawLayerCount - 5), 0);
    cSprite* mark = view->mpHud->getWidget(0xC);
    pos.x = 320.0f;
    pos.y = 75.0f;
    sVec2 markScale;
    markScale.x = gMapMessageMarkScale;
    markScale.y = gMapMessageMarkScale;
    mark->setScale(markScale);
    mark->setColour(colourOfWord(*(u32*)gProbeColour));
    mark->setPos(pos);
    mark->draw(1, 1, 0);
}

// the map sprite as a quad over the world's ground extent: the corners of the one grid cell turned to the screen
// (squeezed for the 4:3 layout when drawn straight), with the sprite's UV corners
extern "C" void mapViewDrawGroundQuad(sMapView* view) {
    if (mapViewHasSprite(view)) {
        sVec2 grid[3];
        mapViewWorldToScreen(view, -view->mWorldHalf + view->mWorldCentre.x, view->mWorldHalf + view->mWorldCentre.y, &grid[0]);
        mapViewWorldToScreen(view, view->mWorldCentre.x, view->mWorldCentre.y, &grid[1]);
        mapViewWorldToScreen(view, view->mWorldHalf + view->mWorldCentre.x, -view->mWorldHalf + view->mWorldCentre.y, &grid[2]);
        sVec2 scaled;
        scaled.x = view->mWorldCentre.x * view->mScale.x;
        scaled.y = view->mWorldCentre.y * view->mScale.y;
        for (u32 x = 0; x < 1; x++) {
            for (u32 y = 0; y < 1; y++) {
                if (view->mpSprite) {
                    spriteSetLayerWrap(view->mpSprite->mpSprite, 0, 5);
                    view->mpSprite->prepare();
                    sVec2 quad[4];
                    mapViewBuildGridCellCorners(view, 0, 0, &quad[0].x, &grid[0].x);
                    sVec2 world;
                    f32 cellY0;
                    f32 cellX0 = (f32)x;
                    cellY0 = (f32)(1 - y);
                    world.x = view->mWorldSize.x * cellX0 + view->mWorldMin.x;
                    world.y = view->mWorldSize.y * cellY0 + view->mWorldMin.y;
                    mapViewWorldToScreen(view, world.x, world.y, &quad[0]);
                    f32 minX;
                    f32 scaleX = view->mWorldSize.x;
                    f32 nextX = (f32)(x + 1);
                    minX = view->mWorldMin.x;
                    world.y = view->mWorldSize.y * (f32)(1 - y) + view->mWorldMin.y;
                    world.x = scaleX * nextX + minX;
                    mapViewWorldToScreen(view, world.x, world.y, &quad[1]);
                    f32 cellY2;
                    f32 cellX2 = (f32)(x + 1);
                    cellY2 = (f32)(-y);
                    world.x = view->mWorldSize.x * cellX2 + view->mWorldMin.x;
                    world.y = view->mWorldSize.y * cellY2 + view->mWorldMin.y;
                    mapViewWorldToScreen(view, world.x, world.y, &quad[2]);
                    f32 cellY3;
                    f32 cellX3 = (f32)x;
                    cellY3 = (f32)(-y);
                    world.x = view->mWorldSize.x * cellX3 + view->mWorldMin.x;
                    world.y = view->mWorldSize.y * cellY3 + view->mWorldMin.y;
                    mapViewWorldToScreen(view, world.x, world.y, &quad[3]);
                    if (view->mMode != 1) {
                        u8 wide = gWideScreen;
                        quad[0].x = widescreenX(quad[0].x, wide);
                        quad[1].x = widescreenX(quad[1].x, wide);
                        quad[2].x = widescreenX(quad[2].x, wide);
                        quad[3].x = widescreenX(quad[3].x, wide);
                    }
                    draw2dTexturedQuad(&quad[0], &quad[1], &quad[2], &quad[3], &view->mUvTopLeft, (const sVec2*)&view->mUvTopRightU,
                                       &view->mUvBottomRight, (const sVec2*)&view->mUvBottomLeftU, (u16)view->mDrawOrder, (sU8Color*)gProbeColour);
                }
            }
        }
    }
}

extern "C" void mapViewBuildGridCellCorners(sMapView*, int a, int b, f32* out, f32* grid) {
    sVec2* corner = (sVec2*)out;
    const f32* row = grid + b * 2;
    const f32* column = grid + a * 2;
    corner[0].x = column[0];
    corner[0].y = row[1];
    corner[1].x = column[2];
    corner[1].y = row[1];
    corner[2].x = column[2];
    corner[2].y = row[3];
    corner[3].x = column[0];
    corner[3].y = row[3];
    u8 wide = gWideScreen;
    for (int i = 0; i < 4; i++) {
        corner[i].x = widescreenX(corner[i].x, wide);
    }
}

// the visitor hands the objects of the list to the view
class cMapViewUnitVisitor : public cPoolVisitor {
public:
    cMapViewUnitVisitor(sMapView* view) : mpView(view) {}
    virtual void visit(void* part);

  sMapView* mpView;
};

// slot i of an array by byte offset (an offset counter in the loops)
template <class T> static inline T& slotAt(T* slots, int i) { return *(T*)((u8*)slots + i * sizeof(T)); }

// the map component's markers whose objects are on the view: widget 0x13 for kind 2 (an objective
// marker takes the colour of the unit it is attached to; 20 higher), widget 1 otherwise, blinking with mBlinkTime
extern "C" void mapViewDrawMarkers(sMapView* view) {
    cHUDRadar* map = view->mpHud->mpMapView;
    s32* id = &map->mIds[0].mValue;
    sU8Color* c = map->mColours;
    for (u32 i = 0; i < (u32)map->mMaxMarkers; id++, c++, i++) {
        if (*id != gNoObject[0]) {
            cOrderUnit* object = (cOrderUnit*)findObject(*(cObjectId*)id);
            if (mapViewIsOtherObject(view, object)) {
                sVec2 pos;
                mapViewWorldToScreen(view, object->getBody()->mPosition.x, object->getBody()->mPosition.z, &pos);
                if (mapViewIsScreenPosInside(view, &pos)) {
                    sU8Color colour;
                    colour.r = c->r;
                    colour.g = c->g;
                    colour.b = c->b;
                    cSprite* sprite;
                    if (slotAt(map->mValues, i) == 2) {
                        sprite = view->mpHud->getWidget(0x13);
                        pos.y -= 20.0f;
                        if (object->isKindOf(&cObjectiveMarker::sClass)) {
                            cOrderUnit* owner = (cOrderUnit*)((cObjectiveMarker*)object)->mAttachedTo;
                            if (owner && owner->isKindOf(&cUnit::sClass)) {
                                sU8Color unitColour = colourOfWord(*(u32*)&((cUnit*)owner)->mMarkerColour);
                                colour.r = unitColour.r;
                                colour.g = unitColour.g;
                                colour.b = unitColour.b;
                            }
                        }
                    } else {
                        sprite = view->mpHud->getWidget(1);
                    }
                    sprite->mOrder = (u16)(gDrawLayerCount - 5);
                    colour.a = (u8)(255.0f * (f32)sin(3.1415927f * (view->mBlinkTime / 0.5f)));
                    sprite->setColour(colour);
                    sprite->setPos(pos);
                    sprite->setScale(gMapBlinkMarkerScale);
                    sprite->draw(1, 1, 0);
                    sprite->setScale(gMapBlinkMarkerRestScale);
                }
            }
        }
    }
}

extern "C" bool mapViewIsOtherObject(sMapView* view, cOrderUnit* unit) {
    if (unit == view->mpOtherPlayerUnit || unit == view->mpHud->mpOwnUnit) {
        return false;
    }
    return true;
}

extern "C" void mapViewVisitListedObjects(sMapView* view) {
    cMapViewUnitVisitor visitor(view);
    visitListedObjects(&visitor);
}

// a unit for the map (from the listed objects' visitor): placed on the view (a player's unit other than the HUD's
// own is kept as mpOtherPlayerUnit); drawn when on the view: as its HUD element zoomed in (mZoom at least 6) or when it is
// the marked unit, as a map marker (mapViewDrawUnitMarker) without a holder or as a capture point, else small through mapViewDrawUnitSprite
extern "C" void mapViewAddUnit(sMapView* view, cUnit* unit, u32 typeFlags, const sVector4* pos) {
    sVec2 screen;
    if (unit->getInfo()->mNoMap == 0) {
        mapViewWorldToScreen(view, pos->x, pos->z, &screen);
        if (gGame.mpSession->mpPlayerUnits->isPlayerObject(reinterpret_cast<cNetObject*>(unit)) &&
            (cOrderUnit*)unit != view->mpHud->mpOwnUnit) {
            view->mOtherPlayerScreenPos = screen;
            view->mpOtherPlayerUnit = (cOrderUnit*)unit;
        }
        if (mapViewIsScreenPosInside(view, &screen)) {
            if (view->mZoom < 6.0f) {
                if (unit->getUnitHolder() && !unit->isKindOf(&cCapturePoint::sClass)) {
                    if ((u32)unit != view->mpMarkedUnit) {
                        sVec2 where = screen;
                        mapViewDrawUnitSprite(view, unit, &where, 0xFF, 0, 0.65f, view->mpHud, unit->getSprite());
                    } else {
                        showUnit(view, &screen, unit, typeFlags);
                    }
                } else {
                    mapViewDrawUnitMarker(view, &screen, unit, unit->mOwnerArmy);
                }
            } else {
                showUnit(view, &screen, unit, typeFlags);
            }
        }
        if ((u32)unit == view->mpMarkedUnit) {
            view->mMarkedUnitScreenPos = screen;
        }
    }
}

// a unit's map marker in its army's colour (neutral grey for mbPOW, the probe colour for
// a neutral-looking unit), turned to its heading unless a player's or of group 0x19, hidden when a submerged submarine the
// HUD's unit cannot detect
extern "C" void mapViewDrawUnitMarker(sMapView* view, sVec2* pos, cUnit* unit, int army) {
    if (unit->getInfo()->mNoMap != 0 || (u32)unit == view->mpMarkedUnit) {
        return;
    }
    cUnit* own = (cUnit*)view->mpHud->mpOwnUnit;
    if (own != unit) {
        if (own) {
            unitOwnersAreAllied(reinterpret_cast<cNetObject*>(own), reinterpret_cast<cNetObject*>(unit));
        }
        sGUIColour colour;
        colour.rgba = colourOfWord(unitGetArmyColour(unit));
        if (unit->mbPOW) {
            colour.rgba.r = sPowMarkerColour.r;
            colour.rgba.g = sPowMarkerColour.g;
            colour.rgba.b = sPowMarkerColour.b;
            colour.rgba.a = sPowMarkerColour.a;
        }
        if (unit->getInfo()->mAppearNeutral && unit->getInfo()->mDontUseNeutralColour) {
            colour.rgba.r = gProbeColour[0];
            colour.rgba.g = gProbeColour[1];
            colour.rgba.b = gProbeColour[2];
            colour.rgba.a = gProbeColour[3];
        }
        sVec2 scale;
        scale.x = 1.0f;
        scale.y = 1.0f;
        cSprite* sprite = hudGetUnitMapMarker(unit, 0);
        f32 angle = 0.0f;
        if (unit->getGroupType() != 0x19 && !gGame.mpSession->mpPlayerUnits->isPlayerObject(reinterpret_cast<cNetObject*>(unit))) {
            f32 forwardZ = ((cOrderUnit*)unit)->mForward.z;
            angle = -(f32)atan2(((cOrderUnit*)unit)->mForward.x, forwardZ);
        }
        bool submerged = false;
        if (unit->isKindOf(&cWaterVehicle::sClass) && ((cWaterVehicle*)unit)->mSubmerged > 0.9f) {
            submerged = true;
        }
        if (!unitCanDetectInvisOf(own, unit) && submerged) {
            colour.rgba.a = 0;
        }
        if (sprite) {
            sprite->mOrder = (u16)(gDrawLayerCount - 5);
            sprite->setScale(scale);
            sprite->setColour(colour.rgba);
            sVec2 turn;
            turn.x = (f32)sin(angle);
            turn.y = (f32)cos(angle);
            sprite->setRotation(turn);
            sprite->setPos(*pos);
            sprite->draw(1, 1, 0);
            sprite->setScale(gMapMarkerRestScale);
        }
    }
}

#pragma opt_lifetimes off
extern "C" void mapViewShowUnit(sMapView* view, sVec2* pos, cUnit* unit) {
    if (unit->getInfo()->mNoMap == 0) {
        f32 scale = view->mZoom / 10.0f;
        f32 scaleDelta = scale - 1.0f;
        scale = scaleDelta < 0.0f ? 1.0f : scale;
        sVec2 where = *pos;
        mapViewDrawUnitSprite(view, unit, &where, 0xFF, 0, scale, view->mpHud, unit->getSprite());
    }
}
#pragma opt_lifetimes reset

// a unit as its sprite (its own sprite without one) at pos with scale: in the probe colour (the neutral grey for
// mbPOW) unless it is a holder of the army's, faded by its visibility when hostile and not detected; with marker also
// its HUD marker
extern "C" void mapViewDrawUnitSprite(sMapView* view, cUnit* unit, const sVec2* pos, int alpha, int marker, f32 scale,
                            cHUD* hud, cSprite* sprite) {
    cSprite* drawn = sprite;
    if (!drawn) {
        drawn = unitGetSprite(unit);
    }
    if (drawn) {
        drawn->setPos(*pos);
        sGUIColour colour;
        if (unitHasBuildingGroupType(unit)) {
            if (unit->getUnitHolder()) {
                colour.rgba = colourOfWord(unitGetArmyColour(unit));
            } else {
                colour.rgba.r = gProbeColour[0];
                colour.rgba.g = gProbeColour[1];
                colour.rgba.b = gProbeColour[2];
                colour.rgba.a = gProbeColour[3];
            }
        } else if (unit->mbPOW) {
            colour.rgba = sPowMarkerColour;
        } else {
            colour.rgba.r = gProbeColour[0];
            colour.rgba.g = gProbeColour[1];
            colour.rgba.b = gProbeColour[2];
            colour.rgba.a = gProbeColour[3];
        }
        if (!unitCanDetectInvisOf((cUnit*)hud->mpOwnUnit, unit) && unitIsHostileTo(unit, (cUnit*)hud->mpOwnUnit)) {
            colour.rgba.a = (u8)(colour.rgba.a * unit->getInvisibilityAlpha());
        }
        drawn->setColour(colour.rgba);
        drawn->setScale(scale);
        drawn->mOrder = (u16)(gDrawLayerCount - 5);
        drawn->mFlags &= ~0x40;
        drawn->draw(1, 1, 0);
        if (marker) {
            sVec2 at = *pos;
            hudDrawUnitMarker(unit, colourOfWord(*(u32*)gProbeColour), 0.0f, &at, hud);
        }
    }
}

// the wide-screen squeeze
static inline f32 squeezed(f32 x) {
    f32 offset = 80.0f;
    return 0.75f * x + offset;
}

static inline f32 squeezeX(f32 x) {
    return gWideScreen ? squeezed(x) : x;
}
// the marked unit (mpMarkedUnit) while visible and on the view: its HUD marker (white) when the HUD's unit sees it
// (unitArmiesAreEqualOrArmy5), and its label 18 left of and 5 below it
extern "C" void mapViewDrawMarkedUnit(sMapView* view) {
    if (!view->mbClosing && view->mpMarkedUnit && ((cUnit*)view->mpMarkedUnit)->getInfo()->mNoMap == 0 &&
        !(((cUnit*)view->mpMarkedUnit)->getInvisibilityAlpha() <= 0.0f)) {
        cOrderUnit* own = view->mpHud->mpOwnUnit;
        if (mapViewIsScreenPosInside(view, &view->mMarkedUnitScreenPos)) {
            sVec2 label;
            label.x = view->mMarkedUnitScreenPos.x - 18.0f;
            label.y = 5.0f + view->mMarkedUnitScreenPos.y;
            sU8Color white;
            white.r = 0xFF;
            white.g = 0xFF;
            white.b = 0xFF;
            white.a = 0xFF;
            if (unitArmiesAreEqualOrArmy5(own, (cOrderUnit*)view->mpMarkedUnit, 0)) {
                sVec2 at = view->mMarkedUnitScreenPos;
                hudDrawUnitMarker((cUnit*)view->mpMarkedUnit, white, 0.8f, &at, view->mpHud);
            }
            if (gWideScreen) {
                label.x = squeezeX(label.x);
            }
            sVec2 where = label;
            hudDrawUnitTargetMarker((cUnit*)view->mpMarkedUnit, where, view->mpHud, 1.0f);
        }
    }
}

extern "C" void mapViewSetRecordPosition(sMapView* view) {
    sVec2 pos;
    mapViewWorldToScreen(view, view->mRecordWorldPos.x, view->mRecordWorldPos.y, &pos);
    mapViewSetRecordWindow(view);
    crosshairLinesSetPosition(&view->mRecordLines, &pos);
    crosshairLinesRefresh(&view->mRecordLines);
}

static inline f32 nonZero(f32 value) {
    if (value == 0.0f) {
        return 1.0f;
    }
    return value;
}

extern "C" void mapViewUpdateScale(sMapView* view) {
    f32 width = view->mWorldSize.x;
    f32 height = view->mWorldSize.y;
    f32 divisorX = nonZero(width);
    f32 divisorY = nonZero(height);
    view->mScale.x = view->mZoom * view->mSize.x / divisorX;
    view->mScale.y = view->mZoom * view->mSize.y / divisorY;
}

extern "C" void mapViewLoadSpriteUV(sMapView* view) {
    cSprite* sprite = view->mpSprite;
    view->mUvTopLeft = copyOf(makeVec(sprite->mTopLeftUV));
    view->mUvBottomRight = copyOf(makeVec(sprite->mBottomRightUV));
    view->mUvTopRightV = view->mUvTopLeft.y;
    view->mUvBottomLeftV = view->mUvBottomRight.y;
    view->mUvTopRightU = view->mUvBottomRight.x;
    view->mUvBottomLeftU = view->mUvTopLeft.x;
    mapViewUpdateScale(view);
}

extern "C" void mapViewAdvanceAndSubmit(sMapView* view) {
    f32 dt = gFrameTime;
    view->mPanRamp = clampByOd(0.3f * dt + view->mPanRamp, 0.0f, 1.0f);
    controllerStateSetGetCurrent()->viewTaker()->take(view);
}

extern "C" void mapViewUpdate(sMapView* view) {
    if (mapViewHasSprite(view)) {
        mapViewAdvanceAndSubmit(view);
        mapViewLoadSpriteUV(view);
        mapViewSetRecordPosition(view);
        f32 dt = gFrameTime;
        f32 time = view->mBlinkTime - dt;
        view->mBlinkTime = time;
        if (time < 0.0f) {
            view->mBlinkTime = 0.5f;
        }
        cOrderUnit* unit = view->mpHud->mpOwnUnit;
        if (unit) {
            mapViewWorldToScreen(view, unit->mPosition.x, unit->mPosition.z, &view->mOwnScreenPos);
        }
        view->mpOtherPlayerUnit = 0;
        dt = gFrameTime;
        view->mMessageFade = view->mMessageFade - dt;
    }
}

extern "C" void mapViewUpdateScaleOnShow(sMapView* view) {
    mapViewUpdateScale(view);
}

// 660 x 480
static const sWindowSize sRecordWindowSize = {660.0f, 480.0f};

// the record window round the view's centre (660 x 480, its corners as shorts)
extern "C" void mapViewSetRecordWindow(sMapView* view) {
    sVec2 center;
    sWindowSize size = sRecordWindowSize;
    sShort2 from;
    sShort2 to;
    from.x = (int)(view->mCentre.x - 0.5f * size.x);
    from.y = (int)(view->mCentre.y - 0.5f * size.y);
    to.x = (int)((f32)from.x + size.x);
    to.y = (int)((f32)from.y + size.y);
    center.x = view->mCentre.x;
    center.y = view->mCentre.y;
    sShort2 fromCopy = from;
    sShort2 toCopy = to;
    crosshairLinesSetPositionAndWindow(&view->mRecordLines, &center, &fromCopy, &toCopy, 3, 3);
}

extern "C" bool mapViewIsScreenPosInside(sMapView* view, const sVec2* pos) {
    f32 x = pos->x;
    if (gWideScreen) {
        f32 offset = 80.0f;
        x = 0.75f * x + offset;
    }
    if (x < view->mCorners[1].x && x > view->mCorners[2].x && pos->y < view->mCorners[1].y && pos->y > view->mCorners[2].y) {
        return true;
    }
    return false;
}

extern "C" void mapViewSetRenderTargetSize(sMapView* view, const sVec2* value) {
    view->mTargetSize = *value;
}

// a UV point of a map sprite (the view's own without one) in world units about the world's middle
extern "C" void mapViewSpriteUVToWorld(sMapView* view, sVec2 uv, f32* outX, f32* outY, cSprite* sprite) {
    if (sprite) {
        *outX = -view->mWorldHalf + uv.x * view->mWorldSize.x / (f32)sprite->mBase->texture->getWidth();
        *outY = view->mWorldHalf - uv.y * view->mWorldSize.y / (f32)sprite->mBase->texture->getHeight();
    } else {
        *outX = -view->mWorldHalf + uv.x * view->mWorldSize.x / (f32)view->mpSprite->mBase->texture->getWidth();
        *outY = view->mWorldHalf - uv.y * view->mWorldSize.y / (f32)view->mpSprite->mBase->texture->getHeight();
    }
    *outX = *outX - view->mWorldCentre.x;
    *outY = *outY - view->mWorldCentre.y;
}

extern "C" void mapViewWorldToScreen(sMapView* view, f32 x, f32 z, sVec2* out) {
    f32 sine = sin(sMapRotationAngle);
    f32 cosine = cos(sMapRotationAngle);
    f32 dx = view->mWorldFocus.x - x;
    f32 dz = z - view->mWorldFocus.y;
    f32 rx = cosine * dx - sine * dz;
    f32 ry = sine * dx + cosine * dz;
    rx *= view->mScale.x;
    ry *= view->mScale.y;
    out->x = rx + view->mCentre.x;
    out->y = ry + view->mCentre.y;
}

extern "C" void mapViewScreenToWorld(sMapView* view, f32 x, f32 y, sVec2* out) {
    f32 sine;
    f32 dx = x - view->mCentre.x;
    f32 dy = y - view->mCentre.y;
    dx /= view->mScale.x;
    dy /= view->mScale.y;
    sine = sin(sMapInverseRotationAngle);
    f32 cosine = cos(sMapInverseRotationAngle);
    f32 across = cosine * dx - sine * dy;
    f32 along = sine * dx + cosine * dy;
    out->x = view->mWorldFocus.x - across;
    out->y = along + view->mWorldFocus.y;
}

extern "C" void mapViewSetCentre(sMapView* view, sVec2* value) {
    view->mWorldFocus.x = value->x;
    view->mWorldFocus.y = value->y;
}

extern "C" sVec2* mapViewGetCentre(sMapView* view) {
    return &view->mWorldFocus;
}

// the map view shows a unit that is not carried, is usable and has a flag set
void cMapViewUnitVisitor::visit(void* part) {
    cUnit* unit = (cUnit*)part;
    if ((unit->mFlags2E8 & 3) != 1 && objectIsLive(reinterpret_cast<cObject*>(unit))) {
        if (unit->State != 0 || unit->mbKeepOnMap != 0) {
            sVec4Pod pos = *reinterpret_cast<const sVec4Pod*>(&unit->mPosition);
            mapViewAddUnit(mpView, unit, unit->getTypeFlags(), reinterpret_cast<const sVector4*>(&pos));
        }
    }
}

extern "C" void mapHudDrawViewExtras(cHUDMap*) {}

static inline bool hasSpriteOf(const sMapView* view) { return view->mpSprite != 0; }

extern "C" bool mapViewHasSprite(sMapView* view) {
    int state = 0;
    if (view->mpSprite) {
        state = 1;
    }
    if (state == 1 && hasSpriteOf(view)) {
        view->mbHasSprite = 1;
        return true;
    }
    view->mbHasSprite = 0;
    return state == 1;
}

// the wide screen's width scale (4:3 layouts are squeezed to 0.75)
static inline f32 wideScreenWidthScale() {
    f32 scale;
    f32 width;
    if (gWideScreen) {
        scale = 0.75f;
        width = 1.0f;
        width = scale * width;
    } else {
        width = 1.0f;
    }
    return width;
}

// pans the view with the pointer (when mbPanWithPointer): its offset from the screen's middle past a 0.2 dead zone, eased
// through tan and scaled by mPanRamp's, at 3000 units a second over the zoom; then keeps the view on the ground extent
void cMapPanState::take(sMapView* view) {
    if (view->mbPanWithPointer) {
        f32 frame = gFrameTime;
        f32 speed = 3000.0f * frame / view->mZoom;
        cPlayerController* controller =
            (cPlayerController*)gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : view->mpHud->mHUDNumber];
        sVec2 stick = controllerReadPointer(controller);
        stick.x = (stick.x - 320.0f) / 320.0f;
        stick.y = (stick.y - 240.0f) / 240.0f;
        s32 signX = stick.x >= 0.0f ? 1 : -1;
        int signY = stick.y <= 0.0f ? 1 : -1;
        stick.x = (std::fabs(stick.x) - 0.2f) / 0.8f;
        f32 beyondY = std::fabs(stick.y) - 0.2f;
        stick.y = beyondY / 0.8f;
        stick.x = clampInPlace(stick.x, 0.0f, 1.0f);
        stick.y = clampInPlace(stick.y, 0.0f, 1.0f);

        stick.x = (f32)tan(0.5f * (1.5707964f * stick.x));
        stick.y = (f32)tan(0.5f * (1.5707964f * stick.y));
        stick.x *= (f32)signX;
        stick.y *= (f32)signY;
        f32 angleX = 0.5f * (1.5707964f * view->mPanRamp);
        stick.x *= (f32)tan(angleX);
        f32 angleY = 0.5f * (1.5707964f * view->mPanRamp);
        stick.y *= (f32)tan(angleY);
        view->mWorldFocus.x = speed * stick.x + view->mWorldFocus.x;
        view->mWorldFocus.y = speed * stick.y + view->mWorldFocus.y;
        sVec2 topLeft;
        mapViewScreenToWorld(view, 0.0f, 0.0f, &topLeft);
        sVec2 bottomRight;
        mapViewScreenToWorld(view, 660.0f, 490.0f, &bottomRight);
        f32 halfW = std::fabs(0.5f * (bottomRight.x - topLeft.x));
        f32 halfH = std::fabs(0.5f * (topLeft.y - bottomRight.y));
        f32 aspect = wideScreenWidthScale();
        f32 width = halfW / aspect;
        sVec2 min;
        sVec2 max;
        zoneGetGroundExtent(gLevelSettings->mMapScreenLimits, &min.x, &max.x);
        f32 loX;
        f32 hiX;
        f32 loY;
        f32 hiY;
        hiX = max.x - 1.01f * width;
        hiY = max.y - halfH;
        loX = 1.01f * width + min.x;
        loY = min.y + halfH;
        view->mWorldFocus.x = clampInPlace(view->mWorldFocus.x, loX, hiX);
        view->mWorldFocus.y = clampInPlace(view->mWorldFocus.y, loY, hiY);
    }
}

// the map state that steps the view (slot 6 of cControllerStateSets's state tables)
class cMapViewTrackState : public cMapViewState {
public:
    virtual void take(sMapView* view);
};

// moves the view's centre a quarter of the way past a 120 / zoom dead zone towards mRecordWorldPos
#pragma opt_lifetimes off
void cMapViewTrackState::take(sMapView* view) {
    f32 dead = 120.0f / view->mZoom;
    sVec2 centre;
    sVec2 target;
    mapViewWorldToScreen(view, view->mRecordWorldPos.x, view->mRecordWorldPos.y, &target);
    mapViewWorldToScreen(view, view->mWorldFocus.x, view->mWorldFocus.y, &centre);
    f32 dx = target.x - centre.x;
    f32 dy = target.y - centre.y;
    f32 stepX, stepY;
    f32 ax, ay;
    f32 signY, signX;
    if (dx > 0.0f) {
        signX = 1.0f;
    } else {
        signX = -0.35f;
    }
    if (dy > 0.0f) {
        signY = 1.0f;
    } else {
        signY = -0.5f;
    }
    double sq = __fabs(dx * dx + dy * dy);
    f32 dist = fastSqrtIntoX((f32)sq);
    if (dist >= dead) {
        stepX = dist - dead;
        stepY = stepX;
        ax = (f32)__fabs(dx);
        ay = (f32)__fabs(dy);
        f32 ratio = ax / dead;
        stepX *= maxSelectByReturn(minSelectByReturn(ratio, 1.0f), 0.0f);
        stepX *= signX;
        ratio = ay / dead;
        stepY *= maxSelect(minSelect(ratio, 1.0f), 0.0f);
        stepY *= signY;
    } else {
        stepX = 0.0f;
        stepY = stepX;
    }
    centre.x = 0.25f * stepX + centre.x;
    centre.y = 0.25f * stepY + centre.y;
    mapViewScreenToWorld(view, centre.x, centre.y, &view->mWorldFocus);
}
#pragma opt_lifetimes reset
