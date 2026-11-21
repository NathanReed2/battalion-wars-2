// GUI tequila effects: cGUITequilaData (one effect with its handle) and cGUITequilaWidget (a 3D widget that draws up to
// four of them into a render target), with the static initialiser at the end.
#include "game/cGUITequilaData.h"
#include "game/cGUITequilaWidget.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/GUIStateOps.h"
#include "game/sGUI3DState.h"
#include "game/sGUIRectState.h"
#include "game/cEffectManager.h"
#include "game/cTextureRenderTarget.h"
#include "game/cViewer.h"
#include "game/cTequilaEffectResource.h"
#include "game/cObjectPropertyDef.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cMatrix4x4.h"
#include "game/cEffectPlatform.h"
#include "game/kuju_ps.h"
#include "game/sprite_unit_calls.h"
#include "game/scene_renderer_calls.h"
#include "game/engine_core_calls.h"
#include "game/net/sRenderSettings.h"
#include "game/cGUI3DWidget.h"

extern int gGUIWidgetCounter;                            // the next widget number (cGUIPage's unit declares it)
extern u8 gWideScreen;                             // wide screen

inline cGUITequilaData::cGUITequilaData() : mpTequilaEffect(0) {
}

// cGUITequilaData: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUITequilaData)
REFLECT_REGISTER_PROPERTY(cGUITequilaData)
REFLECT_SUPER_PROPERTIES(cGUITequilaData)
REFLECT_SAVE(cGUITequilaData)

REFLECT_FACTORY(cGUITequilaData)

// cGUITequilaData: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUITequilaData, cGUI3DEntityData)
REFLECT_RESOLVE(cGUITequilaData, cGUI3DEntityData)
REFLECT_GET_CLASS(cGUITequilaData)
REFLECT_PROPERTIES(cGUITequilaData, cGUI3DEntityData)

// cGUITequilaWidget: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUITequilaWidget)
REFLECT_REGISTER_PROPERTY(cGUITequilaWidget)
REFLECT_SUPER_PROPERTIES(cGUITequilaWidget)
REFLECT_SAVE(cGUITequilaWidget)

REFLECT_FACTORY(cGUITequilaWidget)

// cGUITequilaWidget: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUITequilaWidget, cGUI3DWidget)
REFLECT_RESOLVE(cGUITequilaWidget, cGUI3DWidget)
REFLECT_GET_CLASS(cGUITequilaWidget)
REFLECT_PROPERTIES(cGUITequilaWidget, cGUI3DWidget)

void tequilaDataRestartEffect(cGUITequilaData* self, void*, int) {
    if (self->mpTequilaEffect) {
        gEffectManager->stopEffect(self->mpTequilaEffect);
        gEffectManager->start(self->mpTequilaEffect, &self->mHandle, 0, 0, 0);
    }
}

void tequilaDataStopEffect(cGUITequilaData* self, void*) {
    if (self->mpTequilaEffect) {
        self->mHandle.stop(0);
    }
}

void tequilaDataAttachTransform(cGUITequilaData* self) {
    self->mHandle.setAttachPoint(reinterpret_cast<const cAttachPoint*>(&self->mTransform));
}

cGUITequilaWidget::cGUITequilaWidget() {
    mpTequilaEffects[0] = 0;
    mpTequilaEffects[1] = 0;
    mpTequilaEffects[2] = 0;
    mpTequilaEffects[3] = 0;
}

// on a wide screen the rectangle is squeezed to 0.75 and centred like the texture widget's (squeezeX)
void cGUITequilaWidget::drawTexturedRect(sGUIRectState* state) {
    if (gWideScreen) {
        f32 x = 0.75f * state->position.x + 80.0f;
        state->position.x = x - 0.5f * (state->size.x - 0.75f * state->size.x);
    }
    cGUI3DWidget::drawTexturedRect(state);
}

void cGUITequilaWidget::onOpen(void* context) {
    cGUIWidget::onOpen(context);
    mNumber = gGUIWidgetCounter++;
    for (int i = 0; i < 4; i++) {
        if (mpTequilaEffects[i]) {
            tequilaDataRestartEffect(mpTequilaEffects[i], context, mNumber);
        }
    }
    mbClosed = 0;
}

void cGUITequilaWidget::onClose(void* context) {
    cGUIWidget::onClose(context);
    if (mpRenderTarget) {
        mpRenderTarget->release();
    }
    for (int i = 0; i < 4; i++) {
        if (mpTequilaEffects[i]) {
            tequilaDataStopEffect(mpTequilaEffects[i], context);
        }
    }
    mbClosed = 1;
}

void tequilaWidgetUpdateEffects(cGUITequilaWidget* self) {
    gEffectManager->update(0, 0, self->mNumber, 0);
    gEffectManager->update(1, 0, self->mNumber, 0);
    gEffectManager->update(2, 0, self->mNumber, 0);
}

// The render parameters' global lighting mode is read through a getter and set (the colour scale exchanged)
// only when it changes.
static inline int lightingModeOf(const sRenderSettings* params) {
    return params->meGlobalLightingMode;
}

static inline void setLightingMode(sRenderSettings* params, int mode) {
    if (params->meGlobalLightingMode != mode) {
        params->meGlobalLightingMode = mode;
        tevExchangeColourScale(mode);
    }
}

void tequilaWidgetDrawEffects(cGUITequilaWidget* self, sGUI3DState* state) {
    cViewer* view = self->mpRenderTarget->begin((u32)state->uvPos.x, (u32)state->uvPos.y, 640, 480,
                                                      state->mDownSamples > 0, state->mDownSamples);
    if (view) {
        view->mSlot = 0;
        *gEffectCameraSlot = view;
        psCopyVec4(&view->mAttach.mRight, &gIdentityMatrix.m[0]);
        psCopyVec4(&view->mAttach.mUp, &gIdentityMatrix.m[1]);
        psCopyVec4(&view->mAttach.mForward, &gIdentityMatrix.m[2]);
        psCopyVec4(&view->mAttach.mPosition, &gIdentityMatrix.m[3]);
        for (int i = 0; i < 4; i++) {
            if (self->mpTequilaEffects[i]) {
                tequilaDataAttachTransform(self->mpTequilaEffects[i]);
            }
        }
        self->mpRenderTarget->clear(state->mClearColour, 1);
        int saved = lightingModeOf(gRenderParams);
        int mode = gui3dWidgetModXModeToGX(self, self->meModXMode);
        setLightingMode(gRenderParams, mode);
        if (state->mDstAlpha) {
            if (gGraphicsState.mDstAlphaEnable != 1 || gGraphicsState.mDstAlpha != 0xFF) {
                gGraphicsState.mDstAlphaEnable = 1;
                gGraphicsState.mDstAlpha = 0xFF;
                GXSetDstAlpha(1, 0xFF);
            }
        } else {
            if (gGraphicsState.mDstAlphaEnable != 0 || gGraphicsState.mDstAlpha != 0) {
                gGraphicsState.mDstAlphaEnable = 0;
                gGraphicsState.mDstAlpha = 0;
                GXSetDstAlpha(0, 0);
            }
        }
        tequilaWidgetUpdateEffects(self);
        setLightingMode(gRenderParams, saved);
        self->mpRenderTarget->mbFilterCopy = state->mFilterCopy;
        self->mpRenderTarget->end(1, 0, 0);
        *gEffectCameraSlot = 0;
    }
}

void cGUITequilaWidget::renderOffscreen(void* context) {
    sGUI3DState state;
    if (!mbClosed && mpRenderTarget) {
        gui3dWidgetEvaluateState(this, static_cast<lua_State*>(context), &state);
        layOwnState(this, state);
        for (int i = 0; i < 4; i++) {
            if (mpTequilaEffects[i]) {
                gui3dEntityDataEvaluateTransform(mpTequilaEffects[i], static_cast<lua_State*>(context));
            }
        }
        if (state.visible) {
            int width = (int)state.uvSize.x;
            int height = (int)state.uvSize.y;
            if (width != 0 && height != 0) {
                if (mpRenderTarget->create(width, height, state.mTextureFormat, 0)) {
                    tequilaWidgetDrawEffects(this, &state);
                    mpTexture = reinterpret_cast<cTexture*>(mpRenderTarget->mTexture);
                    mpSprite = mpRenderTarget->mSprite;
                    spriteSetLayerWrap(mpSprite, 0, 5);
                    spriteSetKind(mpSprite, 0, state.mBlendMode);
                }
            }
        }
    }
}

cGUITequilaData::~cGUITequilaData() {
}

cGUITequilaWidget::~cGUITequilaWidget() {
}

// ---- static initialiser: cGUITequilaData, then cGUITequilaWidget ----
REFLECT_STATICS(cGUITequilaData, cGUI3DEntityData, cGUITequilaData::create, cTypeLink("cTequilaEffect"))

inline cTequilaEffectResource::cTequilaEffectResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

REFLECT_REGISTRAR(cGUITequilaDataRegistrar, sGUITequilaDataRegistrar)

inline cGUITequilaDataRegistrar::cGUITequilaDataRegistrar() {
    static cPropertyGroup sGroup(cFxString("GUI_Widget"), cFxStringBuf("GUIWidget properties"),
                                 &cGUITequilaData::sClass);
    REFLECT_PROPERTY(cTequilaEffectResource, cGUITequilaData, "cTequilaEffect", mpTequilaEffect, 1, 4);
    static cPropertyGroupEnd sEnd;
}

REFLECT_STATICS(cGUITequilaWidget, cGUI3DWidget, cGUITequilaWidget::create, cTypeLink("cGUITequilaData"))

REFLECT_REGISTRAR(cGUITequilaWidgetRegistrar, sGUITequilaWidgetRegistrar)

inline cGUITequilaWidgetRegistrar::cGUITequilaWidgetRegistrar() {
    static cPropertyGroup sGroup(cFxString("GUI_Widget"), cFxStringBuf("GUIWidget properties"),
                                 &cGUITequilaWidget::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUITequilaWidget, "cGUITequilaData", mpTequilaEffects, 4, 4);
    static cPropertyGroupEnd sEnd;
}
