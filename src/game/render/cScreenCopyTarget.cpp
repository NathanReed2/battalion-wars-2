// The scene renderer's second render target (256 x 256): its holder object, and the begin / end pair that draws a view
// into it.
#include "game/cScreenCopyTarget.h"
#include "game/scene_renderer_calls.h"
#include "game/cTextureRenderTarget.h"
#include "game/cViewer.h"
#include "game/gamefile_calls.h"
#include "game/kuju_ps.h"
#include "game/sLight.h"
#include "game/cCompoundFileLoader.h"
#include "game/textureLayer.h"
#include "game/drawState.h"
#include "game/cGameFile.h"
#include "game/cAnimationStretchBlend.h"

extern s32 gCurrentMemoryFrame;                    // heap of the level being set up (1 or 2)
extern cViewer* gSavedView;          // the view that was current (cGameFile)

cTextureRenderTarget* cScreenCopyTarget::sTarget;

cScreenCopyTarget::cScreenCopyTarget() {
    create();
}

cScreenCopyTarget::~cScreenCopyTarget() {
    if (sTarget) {
        delete sTarget;
        sTarget = 0;
    }
}

void* cScreenCopyTarget::operator new(u32 size) {
    return heapAlloc(size, gCurrentMemoryFrame, 4);
}

void cScreenCopyTarget::operator delete(void* p) {
}

void cScreenCopyTarget::create() {
    sTarget = new cTextureRenderTarget();
    sTarget->create(0x100, 0x100, 5, 0);
    textureSetWrapModesIfChanged(getTexture(), 0, 0);
}

sTexture* cScreenCopyTarget::getTexture() {
    if (sTarget) {
        return sTarget->mTexture;
    }
    return 0;
}

extern "C" void screenCopyStartUp() {
}

extern "C" void screenCopyShutDown() {
}

// Starts drawing into the target with the camera of the view that was current; value goes to the view.
extern "C" u32 renderTargetBeginCopyView(f32 value) {
    saveCurrentView();
    cViewer* source = gSavedView;
    cViewer* view = cScreenCopyTarget::sTarget->begin(0, 0);
    view->mFieldOfView = source->mFieldOfView;
    view->mZoom = source->mZoom;
    view->mZoomInverse = source->mZoomInverse;
    view->mFogStart = source->mFogStart;
    view->mFogEnd = source->mFogEnd;
    view->mAlphaDistance = source->mAlphaDistance;
    view->mNearClip = source->mNearClip;
    view->mFarClip = source->mFarClip;
    view->mbMirroredAtWater = 1;
    view->mLodBias = value;
    psCopyVec4(&view->mAttach.mRight, &source->mAttach.mRight);
    psCopyVec4(&view->mAttach.mUp, &source->mAttach.mUp);
    psCopyVec4(&view->mAttach.mForward, &source->mAttach.mForward);
    psCopyVec4(&view->mAttach.mPosition, &source->mAttach.mPosition);
    cScreenCopyTarget::sTarget->clear(0, 1);
    return 1;
}

extern "C" void renderTargetEndRestoreView() {
    cScreenCopyTarget::sTarget->end(1, 1, 1);
    restoreSavedView();
    lightsMarkPositionDirty();
    u32 i;
    sLight* light;
    for (i = 0, light = gSceneLights; i < 2; i++, light++) {
        if (light->mFlags) {
            lightLoadToGX(light, i);
            light->mFlags = 0;
        }
    }
}
