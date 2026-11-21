// A render target of the scene renderer.
#ifndef GAME_CRENDERTARGET_H
#define GAME_CRENDERTARGET_H

#include "game/gtypes.h"

struct sVec2;

class cMatrix4x4;
struct sTexture;

class cFrustum;
struct sVector4;

class cTextureRenderTarget;

class cRenderTarget {
public:
    cRenderTarget(u32 width, u32 height);
    ~cRenderTarget();
    static void* operator new(u32 size);
    static void operator delete(void* p);

  cTextureRenderTarget* mpTarget;              // the texture it renders into
  u32 mWidth;
  u32 mHeight;
};

extern "C" {
int frustumClassifySphere(const cFrustum* frustum, const sVector4* sphere);  // (cRenderTarget.cpp)
int frustumOverlapsBoundingSphere(const cFrustum* frustum, const f32* sphere);  // cRenderTarget
f32 vec4DotXyz(const sVector4* a, const sVector4* b);
sTexture* renderTargetGetTexture(cRenderTarget* target);
sVector4 vec4CrossXyz(const sVector4& a, const sVector4& b);
void frustumUpdateCorners(const cFrustum*);  // empty
void frustumBuildFromCamera(cFrustum* frustum, const cMatrix4x4* camera, const f32* range, const f32* extent, u8 orthographic, f32 orthoShift);
void renderSetSunAntiSunSpecularStrength(f32 value);
void renderTargetCreateTexture(cRenderTarget* target, u32 width, u32 height);
void targetPassBuildDisplayList();
void frustumOffsetPlanes(cFrustum* frustum, f32 amount);
void targetPassBegin(cRenderTarget* target);
void targetPassDraw(cRenderTarget* target);
void targetPassEnd(cRenderTarget*);
void targetPassStop();
void frustumMakeRayFromScreenPoint(const cFrustum* frustum, const sVec2* screen, sVector4* ray);
void targetPassStart();
int frustumClassifyBox(const cFrustum* frustum, const sVector4* box);
}

#endif
