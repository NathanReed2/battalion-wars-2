// The view object that the map HUD component (cHUDRadar) creates; two of them
// belong to cHUDMap. The functions of sMapView take it as their first argument.
#ifndef GAME_SMAPVIEW_H
#define GAME_SMAPVIEW_H

#include "game/gtypes.h"
#include "game/net/sVec2.h"
#include "game/sU8Color.h"
#include "game/sCrosshairLines.h"

class cHUDMap;
class cUnit;
struct sVec2;
struct sVector4;

class cHUD;
class cSprite;
class cOrderUnit;
class cTextureRenderTarget;
struct sTexture;
struct sSprite;
class cTexture;

struct sMapView {
    sMapView(cHUD* hud, s8 index);          // placed by new (gLevelTag, 0)
    ~sMapView();

  sVec2 mCentre;                    // half of 160 x 160 after construction
  sVec2 mSize;                    // 640 x 480 after construction
  sVec2 mDrawCentre;                    // 150 after construction; the component's position pair is copied here
  sU8Color mBlueTint;                // (0, 0, 0xFF, 200) after construction
  sU8Color mMagentaTint;                // (0xFF, 0, 0xFF, 200)
  sU8Color mColour;                // (0x91, 0, 0, 0xFF)
    union {
  cSprite* mpSprite;               // its UV corners are copied
  cSprite* mpSprites[1][1];
    };
  sVec2 mCorners[4];               // the rectangle as a strip
  f32 mUvTopRightU;
  f32 mUvTopRightV;
  sVec2 mUvTopLeft;
  f32 mUvBottomLeftU;
  f32 mUvBottomLeftV;
  sVec2 mUvBottomRight;
  f32 mRotation;                      // pi / 2
  u8 pad_6C[4];
  f32 mWorldTopLeftX;                      // the sprite's UV corners in world units, x of the top left
  f32 mWorldBottomRightY;                      // y of the bottom right
  f32 mWorldBottomRightX;                      // x of the bottom right
  f32 mWorldTopLeftY;                      // y of the top left
  sVec2 mScale;                    // the size over the UV extent
  u8 pad_88[8];
  sVec2 mDrawSize;
  sCrosshairLines mRecordLines;             // the record lines
  sVec2 mRecordWorldPos;                    // the HUD component's record position
  sVec2 mWorldFocus;                    // returns its address
  sVec2 mWorldCentre;             // the middle of the zone's ground extent
  f32 mZoom;                      // the level's map zoom
  cHUD* mpHud;                     // its mpOwnUnit is read
  u32 mpMarkedUnit;
  u8 mVisible;
  u8 pad_DD[3];
  sVec2 mTargetSize;
  sVec2 mMarkedUnitScreenPos;
  sVec2 mOwnScreenPos;                    // the owner's position on the screen
  sVec2 mOtherPlayerScreenPos;
  cOrderUnit* mpOtherPlayerUnit;
  f32 mBlinkTime;                    // counted down, at least 0
  u8 mbClosing;                     // the component's closing flag
  u8 mShowMarkedUnit;
  s8 mIndex;                      // the constructor's third argument
  u8 mbHasSprite;                     // 1 while mpSprite is set
  f32 mDrawOrder;                    // the draw layer count - 5, minus a constant
  sVec2 mWorldSize;                  // the zone's ground size, 4096 after construction
  f32 mWorldHalf;                 // half of mWorldSize.x
  sVec2 mWorldMin;               // the zone's ground extent's corner; -2048 after construction
  f32 mPanRamp;                    // stepped up to 1
  f32 mMessageFade;                    // counted down
  int mMode;                      // 0 no render target, 1 the target is made
  u8 mbPanWithPointer;                     // 1 after construction
  u8 pad_131[3];
  cTextureRenderTarget* mpTarget;
  sTexture* mpTargetTexture;      // the target's texture and sprite
  cTexture* mpTexture;            // the texture of a widget's base type
  sSprite* mpTargetSprite;
  u8 pad_144[4];

    void setColour(u8 r, u8 g, u8 b, u8 a) {
        mColour.r = r;
        mColour.g = g;
        mColour.b = b;
        mColour.a = a;
    }
};

extern "C" {
bool mapViewHasSprite(sMapView* view);
bool mapViewIsOtherObject(sMapView* view, cOrderUnit* unit);
bool mapViewIsScreenPosInside(sMapView* view, const sVec2* pos);
void mapHudDrawViewExtras(cHUDMap*);
void mapViewAddUnit(sMapView* view, cUnit* unit, u32 typeFlags, const sVector4* pos);
void mapViewBuildGridCellCorners(sMapView*, int a, int b, f32* out, f32* grid);
void mapViewComputeCorners(sMapView* view);  // one parameter
void mapViewDraw(sMapView* view);
void mapViewDrawContents(sMapView* view);
void mapViewDrawDirect(sMapView* view);
void mapViewDrawGroundIfVisible(sMapView* view);
void mapViewDrawGroundQuad(sMapView* view);
void mapViewDrawMarkedUnit(sMapView* view);
void mapViewDrawMarkers(sMapView* view);
void mapViewDrawMessageBox(sMapView* view);
void mapViewDrawTargetSprite(sMapView* view);
void mapViewDrawUnitArrow(sMapView* view, const sVec2* pos, cUnit* unit);
void mapViewDrawUnitMarker(sMapView* view, sVec2* pos, cUnit* unit, int army);
void mapViewDrawUnitSprite(sMapView* view, cUnit* unit, const sVec2* pos, int alpha, int marker, f32 scale, cHUD* hud, cSprite* sprite);
void mapViewReleaseTarget(sMapView* view);
void mapViewRenderToTarget(sMapView* view);
void mapViewScreenToWorld(sMapView* view, f32 x, f32 y, sVec2* out);
void mapViewSetCentre(sMapView* view, sVec2* value);
void mapViewSetMode(sMapView* view, int mode);
void mapViewSetRecordWindow(sMapView* view);
void mapViewSetRenderTargetSize(sMapView* view, const sVec2* value);
void mapViewSetTextureFromSprite(sMapView* view, cSprite* widget);
void mapViewSetupTargetSprite(sMapView* view);
void mapViewShowUnit(sMapView* view, sVec2* pos, cUnit* unit);
void mapViewSpriteUVToWorld(sMapView* view, sVec2 uv, f32* outX, f32* outY, cSprite* sprite);
void mapViewUpdate(sMapView* view);
void mapViewUpdateScale(sMapView* view);
void mapViewUpdateScaleOnShow(sMapView* view);
void mapViewVisitListedObjects(sMapView* view);
void mapViewWorldToScreen(sMapView* view, f32 x, f32 z, sVec2* out);
sVec2* mapViewGetCentre(sMapView* view);  // the view's pair
void mapViewSetSprite(sMapView* view, int spriteArg, u32 a, u32 b);
}

#endif
