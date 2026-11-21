// A view. The renderer
// (cSceneRenderer) makes two of them for the local players and a full-screen one for the overlays. Each has two
// frustum objects.
#ifndef GAME_CVIEWER_H
#define GAME_CVIEWER_H

#include "game/gtypes.h"
#include "game/cAttachPoint.h"
#include "game/net/sVec2.h"
#include "game/cFrustum.h"

class cViewer {
public:
    cViewer(const sVec2* size, const sVec2* origin);
    ~cViewer();
    static void* operator new(u32 size);
    static void operator delete(void* p);
    f32 getWidth() const { return mWidth; }
    f32 getHeight() const { return mHeight; }
    f32 getFarClip() const { return mFarClip; }

  f32 mCameraMatrix[4][4];           // the third column is read
  f32 mScreenMatrix[4][4];           // viewUpdateProjection: the screen matrix (x by mRadiusScaleX, y by -mRadiusScaleY, 2048 offsets, the depth range)
  f32 mScaledScreenMatrix[4][4];           // viewUpdateProjection: the same, scaled, with its own depth range
  u8 pad_0C0[0x140 - 0xC0];
  f32 mProjectionTransposed[4][4];           // viewUpdateProjection: mProjection transposed (the identity, then the perspective terms)
  f32 mProjection[4][4];      // 4x4 projection: viewUpdateProjection fills it (C_MTXOrtho on one path)
  f32 mGXProjection[4][4];    // the copy handed to GXSetProjection
  f32 mViewMatrix[3][4];      // view matrix: C_MTXLookAt, then PSMTXTrans / Scale / Concat in place
  u8 pad_230[0x2B0 - 0x230];
  f32 mDepthPlane[4];              // fadeComputeAlpha reads it as two pairs
  cAttachPoint mAttach;       // the camera effect follows it
  f32 mScreenExtent[2];              // viewUpdateProjection: 2048, 2048
  f32 mDepthScale;            // a projected point's depth is mDepthScale / w + mDepthBias
  f32 mFogScale;               // viewUpdateProjection: maps the fog range (mFogStart, mFogEnd) to (255, 0)
  f32 mFogExtent[2];
  f32 mDepthBias;
  f32 mFogOffset;
  f32 mScreenScaleX;                 // viewUpdateProjection: mScaledScreenMatrix[0][0], and -mScaledScreenMatrix[1][1]
  f32 mScreenScaleY;
  f32 mFarRangeScale;                 // viewUpdateProjection: the scale and offset that map the far range to (1, 0)
  f32 mFarRangeOffset;
  cFrustum mFrustum;      // frustum of the view
  cFrustum mFrustum2;
  u8 pad_550[0x560 - 0x550];
  f32 mPlane[4];              // a plane (normal xyz, distance w): joint spheres and the world chunks' boxes are tested against it
  f32 mFovTangent[4];             // renderParamsApplyToViews passes it to frustumBuildFromCamera
  f32 mRadiusScaleX;           // a sphere's radius on the screen, per axis
  f32 mRadiusScaleY;
  u32 mPosMtxSlot;                // 3 after construction
  u32 mSlot;                  // 0 first local player, 1 second
  f32 mScaleX;                // 640 / width of the view
  f32 mScaleY;                // 480 / height
  f32 mViewportX;              // GXSetViewport's origin and GXSetScissor's
  f32 mViewportY;
  f32 mScissorWidth;
  f32 mScissorHeight;
    union {
        struct {
  f32 mWidth;
            f32 mHeight;
        };
  sVec2 mSize;                // the clip rectangle's size and centre
    };
  sVec2 mCentre;
  f32 mGXFarClip;                // the far clip; saved, scaled and restored around special passes
  f32 mNearClip;
  f32 mFarClip;
  f32 mFogStart;              // passed to GXSetFog
  f32 mFogEnd;
  f32 mAlphaDistance;
  f32 mFieldOfView;               // copied from the view that was current
  f32 mRangeScale;                // a fade distance is multiplied by it
  f32 mRangeBias;                // 0 after construction
  f32 mZoom;                  // set together with its reciprocal
  f32 mZoomInverse;
  s32 mId;                    // 1-based index in the renderer's view list
  u8 mbDrawingMap;
  u8 mPerspective;            // picks GXSetProjection's type by it
  u8 mbIn2D;
  u8 mbScaleToTvWidth;                 // cleared on a new view
  u8 mbMirroredAtWater;
  u8 pad_5ED[3];
  f32 mOrtho[6];              // sets the six floats and clears mPerspective
  u8 mClearColour[4];         // the colour the view is cleared to
  f32 mLodBias;               // the LOD bias
  f32 mSaved[6];              // saved copies of the clip, fog and alpha distances
  f32 mSavedRangeScale;
  u8 mSaveHeld;
  u8 pad_62D[3];
};

extern "C" {
void viewMakeCurrent(cViewer*);
void viewClearCurrent(cViewer*);
void viewSetClearColour(cViewer*, const void*);  // a u8 RGBA colour
}

#endif
