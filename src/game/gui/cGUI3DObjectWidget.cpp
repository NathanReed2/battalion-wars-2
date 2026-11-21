// The 3D model data (cGUI3DModelData) and the widget that renders up to eight of them (cGUI3DObjectWidget): reflection,
// the model's animation, the widget's update and render, and the static initialiser with the property tables.
#include "game/cGUI3DModelData.h"
#include "game/cGUI3DObjectWidget.h"
#include "game/sGUI3DState.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cAnimatedModel.h"
#include "game/cNodeHierarchy.h"
#include "game/cNodeHierarchyResource.h"
#include "game/cGUIMetaNumber.h"
#include "game/cTextureRenderTarget.h"
#include "game/cViewer.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cEnumPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/GUIStateOps.h"
#include "game/frame_time.h"
#include "game/sSprite.h"
#include "game/sprite_unit_calls.h"
#include "game/cPolynode.h"
#include "game/kuju_ps.h"
#include "game/net/sTreeNode.h"
#include "game/net/sRenderSettings.h"
#include "game/engine_core_calls.h"
#include "game/cCompoundFileLoader.h"
#include "game/cGUI3DWidget.h"
#include "game/scriptBindings.h"
#include "game/cModelInstance.h"

extern u16 gSpriteFlagMask;                            // sprite flag mask (sSprite)

extern "C" {
// the model code and the renderer
cAnimatedModel* animatedModelConstruct(void* memory, cNodeHierarchy* resource, void* owner, int flag);
void modelDrawJointsDepthSortedAutoDetail(cAnimatedModel* model, bool (*callback)(sTreeNode*, void*), void* argument, f32 scale);
void polynodeForEachBatch(cPolynode* node, void (*callback)(sSprite*, u32, u32, void*), void* argument);
}

// cGUI3DModelData: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUI3DModelData)
REFLECT_REGISTER_PROPERTY(cGUI3DModelData)
REFLECT_SUPER_PROPERTIES(cGUI3DModelData)
REFLECT_SAVE(cGUI3DModelData)

// create, create2
REFLECT_FACTORY(cGUI3DModelData)

// cGUI3DModelData: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUI3DModelData, cGUI3DEntityData)
REFLECT_RESOLVE(cGUI3DModelData, cGUI3DEntityData)
REFLECT_GET_CLASS(cGUI3DModelData)
REFLECT_PROPERTIES(cGUI3DModelData, cGUI3DEntityData)

// cGUI3DObjectWidget: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUI3DObjectWidget)
REFLECT_REGISTER_PROPERTY(cGUI3DObjectWidget)
REFLECT_SUPER_PROPERTIES(cGUI3DObjectWidget)
REFLECT_SAVE(cGUI3DObjectWidget)

REFLECT_FACTORY(cGUI3DObjectWidget)

// cGUI3DObjectWidget: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUI3DObjectWidget, cGUI3DWidget)
REFLECT_RESOLVE(cGUI3DObjectWidget, cGUI3DWidget)
REFLECT_GET_CLASS(cGUI3DObjectWidget)
REFLECT_PROPERTIES(cGUI3DObjectWidget, cGUI3DWidget)

// the animated model made from the hierarchy
void cGUI3DModelData::onLevelLoaded() {
    if (mpHierarchy) {
        cAnimatedModel* model = (cAnimatedModel*)animatedModelAllocate(0xE0);
        if (model) {
            model = animatedModelConstruct(model, mpHierarchy, this, 0);
        }
        mpModel = model;
    }
}

extern "C" void gui3dModelResetAnimation(cGUI3DModelData* data) {
    data->mLastAnimIndex = -1;
    data->mAnimIndex = -1;
    data->mAnimBlend = 0.0f;
    data->mAnimSpeed = 1.0f;
}

extern "C" void gui3dModelEvaluateSources(cGUI3DModelData* data, lua_State* context) {
    gui3dEntityDataEvaluateTransform(data, context);
    if (data->mpAnimIndex) {
        data->mAnimIndex = (u32)data->mpAnimIndex->getValue(context);
    }
    if (data->mpAnimBlend) {
        data->mAnimBlend = data->mpAnimBlend->getValue(context);
    }
    if (data->mpAnimSpeed) {
        data->mAnimSpeed = data->mpAnimSpeed->getValue(context);
    }
}

extern "C" void gui3dModelUpdateAnimation(cGUI3DModelData* data) {
    cAnimatedModel* model = data->mpModel;
    if (model && data->mAnimIndex < data->mpHierarchy->mAnimationCount) {
        if (data->mLastAnimIndex != data->mAnimIndex) {
            if (data->mAnimBlend > 0.0f) {
                model->queueAnimation(data->mAnimIndex, data->mAnimBlend);
            } else {
                model->playAnimation(data->mAnimIndex, 0.0f);
            }
            data->mLastAnimIndex = data->mAnimIndex;
        }
        f32 frame = gFrameTime;
        data->mpModel->advanceAnimation(data->mAnimSpeed * frame);
    }
}

extern "C" void gui3dModelNoop(cGUI3DModelData* data) {
}

extern "C" void gui3dModelDraw(cGUI3DModelData* data) {
    cAnimatedModel* model = data->mpModel;
    if (model) {
        model->mVisibleFlags |= 0x20;
        modelDrawJointsDepthSortedAutoDetail(data->mpModel, isPlayerOwned, 0, 0.0f);
    }
}

extern "C" void gui3dModelPlace(cGUI3DModelData* data) {
    if (data->mpModel) {
        modelPlaceAtMatrix(data->mpModel, reinterpret_cast<const sMatrix*>(&data->mTransform));
        data->mpModel->placeJoints();
    }
}

// the callback of polynodeForEachBatch, once per sprite
extern "C" void guiModelApplyAlphaSlowFlag(sSprite* sprite, u32 batch, u32 block, void* argument) {
    cGUI3DModelData* data = (cGUI3DModelData*)argument;
    if (data->mbTextureAlphaSlow) {
        sprite->mFlags &= gSpriteFlagMask;
        sprite->mFlags |= 0x80;
    } else {
        sprite->mFlags &= gSpriteFlagMask;
        sprite->mFlags &= ~0x80;
    }
}

extern "C" void guiModelApplyAlphaSlowFlagToTree(cGUI3DModelData* data) {
    if (data->mpHierarchy && data->mpHierarchy->mpTree) {
        polynodeForEachBatch(data->mpHierarchy->mpTree, guiModelApplyAlphaSlowFlag, data);
    }
}

cGUI3DObjectWidget::cGUI3DObjectWidget() {
    for (int i = 0; i < 8; i++) {
        mpModelArray[i] = 0;
    }
}

cGUI3DObjectWidget::~cGUI3DObjectWidget() {
    for (int i = 0; i < 8; i++) {
        if (mpModelArray[i]) {
            gui3dModelNoop(mpModelArray[i]);
        }
    }
}

void cGUI3DObjectWidget::onOpen(void* context) {
    cGUIWidget::onOpen(context);
    for (int i = 0; i < 8; i++) {
        if (mpModelArray[i]) {
            gui3dModelResetAnimation(mpModelArray[i]);
        }
    }
    mbClosed = 0;
}

void cGUI3DObjectWidget::onClose(void* context) {
    cGUIWidget::onClose(context);
    if (mpRenderTarget) {
        mpRenderTarget->release();
    }
    for (int i = 0; i < 8; i++) {
        if (mpModelArray[i]) {
            gui3dModelNoop(mpModelArray[i]);
        }
    }
    mbClosed = 1;
}

extern "C" void gui3dWidgetDrawModels(cGUI3DObjectWidget* widget) {
    modelBeginDrawState(0);
    for (int i = 0; i < 8; i++) {
        if (widget->mpModelArray[i]) {
            gui3dModelDraw(widget->mpModelArray[i]);
        }
    }
    modelEndDrawState();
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

extern "C" void gui3dWidgetRenderModels(cGUI3DObjectWidget* widget, sGUI3DState* state) {
    cViewer* view = widget->mpRenderTarget->begin((u32)state->uvPos.x, (u32)state->uvPos.y, 640, 480,
                                                       state->mDownSamples > 0, state->mDownSamples);
    if (view) {
        view->mSlot = 0;
        psCopyVec4(&view->mAttach.mRight, gIdentityMatrix.m[0]);
        psCopyVec4(&view->mAttach.mUp, gIdentityMatrix.m[1]);
        psCopyVec4(&view->mAttach.mForward, gIdentityMatrix.m[2]);
        psCopyVec4(&view->mAttach.mPosition, gIdentityMatrix.m[3]);
        setGlobeView(view);
        for (int i = 0; i < 8; i++) {
            if (widget->mpModelArray[i]) {
                gui3dModelPlace(widget->mpModelArray[i]);
                guiModelApplyAlphaSlowFlagToTree(widget->mpModelArray[i]);
            }
        }
        widget->mpRenderTarget->clear(state->mClearColour, 1);
        int saved = lightingModeOf(gRenderParams);
        int mode = gui3dWidgetModXModeToGX(widget, widget->meModXMode);
        setLightingMode(gRenderParams, mode);
        if (state->mDstAlpha) {
            if (gGraphicsState.mDstAlphaEnable != 1 || gGraphicsState.mDstAlpha != 0xFF) {
                gGraphicsState.mDstAlphaEnable = 1;
                gGraphicsState.mDstAlpha = 0xFF;
                GXSetDstAlpha(1, 0xFF);
            }
        } else if (gGraphicsState.mDstAlphaEnable != 0 || gGraphicsState.mDstAlpha != 0) {
            gGraphicsState.mDstAlphaEnable = 0;
            gGraphicsState.mDstAlpha = 0;
            GXSetDstAlpha(0, 0);
        }
        gui3dWidgetDrawModels(widget);
        setLightingMode(gRenderParams, saved);
        widget->mpRenderTarget->mbFilterCopy = state->mFilterCopy;
        widget->mpRenderTarget->end(1, 0, 0);
    }
}

void cGUI3DObjectWidget::renderOffscreen(void* context) {
    sGUI3DState state;
    if (!mbClosed && mpRenderTarget) {
        gui3dWidgetEvaluateState(this, (lua_State*)context, &state);
        layOwnState(this, state);
        for (int i = 0; i < 8; i++) {
            if (mpModelArray[i]) {
                gui3dModelEvaluateSources(mpModelArray[i], (lua_State*)context);
                gui3dModelUpdateAnimation(mpModelArray[i]);
            }
        }
        if (state.visible) {
            u32 width = (u32)state.uvSize.x;
            u32 height = (u32)state.uvSize.y;
            if (width && height) {
                if (mpRenderTarget->create(width, height, state.mTextureFormat, 0)) {
                    gui3dWidgetRenderModels(this, &state);
                    mpTexture = (cTexture*)mpRenderTarget->mTexture;
                    mpSprite = mpRenderTarget->mSprite;
                    spriteSetLayerWrap(mpSprite, 0, 5);
                    spriteSetKind(mpSprite, 0, state.mBlendMode);
                }
            }
        }
    }
}

// ---- reflection statics and the property tables ----
// The hierarchy member's definition
inline cNodeHierarchyResource::cNodeHierarchyResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

REFLECT_STATICS(cGUI3DModelData, cGUI3DEntityData, cGUI3DModelData::create, cTypeLink("cNodeHierarchy"))

REFLECT_REGISTRAR(cGUI3DModelDataRegistrar, sModelDataRegistrar)

inline cGUI3DModelDataRegistrar::cGUI3DModelDataRegistrar() {
    static cPropertyGroup sGroup(cFxString("GUI_Widget"), cFxStringBuf("GUIWidget properties"),
                                 &cGUI3DModelData::sClass);
    REFLECT_PROPERTY(cNodeHierarchyResource, cGUI3DModelData, "cNodeHierarchy", mpHierarchy, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cGUI3DModelData, "eBoolean", mbTextureAlphaSlow, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUI3DModelData, "cGUIMetaNumber", mpAnimIndex, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUI3DModelData, "cGUIMetaNumber", mpAnimBlend, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUI3DModelData, "cGUIMetaNumber", mpAnimSpeed, 1, 4);
    static cPropertyGroupEnd sEnd;
}

REFLECT_STATICS(cGUI3DObjectWidget, cGUI3DWidget, cGUI3DObjectWidget::create, cTypeLink("cGUI3DModelData"))

REFLECT_REGISTRAR(cGUI3DObjectWidgetRegistrar, sObjectWidgetRegistrar)

inline cGUI3DObjectWidgetRegistrar::cGUI3DObjectWidgetRegistrar() {
    static cPropertyGroup sGroup(cFxString("GUI_Widget"), cFxStringBuf("GUIObjectWidget properties"),
                                 &cGUI3DObjectWidget::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUI3DObjectWidget, "cGUI3DModelData", mpModelArray, 8, 4);
    static cPropertyGroupEnd sEnd;
}
