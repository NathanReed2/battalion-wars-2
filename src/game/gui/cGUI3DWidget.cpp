// The 3D entity data (cGUI3DEntityData: a transform from meta numbers) and the 3D widget (cGUI3DWidget, drawing a scene into a
// render target texture): reflection, the transform and state evaluation, the widget's draw, the enums and property tables.
#include "game/cGUI3DEntityData.h"
#include "game/cGUI3DWidget.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cEnumPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cEnumDescriptor.h"
#include "game/cFlagsDescriptor.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cGUIMetaMatrix.h"
#include "game/cGUIMetaNumber.h"
#include "game/cGUIMetaBool.h"
#include "game/cGUIMetaColour.h"
#include "game/sGUI3DState.h"
#include "game/sGUIState.h"
#include "game/cTextureRenderTarget.h"
#include "game/sprite_calls.h"
#include "game/sprite_unit_calls.h"
#include "game/GUIStateOps.h"
#include <math.h>
#include "game/drawState.h"

// cGUI3DEntityData: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUI3DEntityData)
REFLECT_REGISTER_PROPERTY(cGUI3DEntityData)
REFLECT_SUPER_PROPERTIES(cGUI3DEntityData)
REFLECT_SAVE(cGUI3DEntityData)

// cGUI3DEntityData: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUI3DEntityData, cEntity)
REFLECT_RESOLVE(cGUI3DEntityData, cEntity)
REFLECT_GET_CLASS(cGUI3DEntityData)
REFLECT_PROPERTIES(cGUI3DEntityData, cEntity)

// cGUI3DWidget: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUI3DWidget)
REFLECT_REGISTER_PROPERTY(cGUI3DWidget)
REFLECT_SUPER_PROPERTIES(cGUI3DWidget)
REFLECT_SAVE(cGUI3DWidget)

// cGUI3DWidget: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUI3DWidget, cGUITextureWidget)
REFLECT_RESOLVE(cGUI3DWidget, cGUITextureWidget)
REFLECT_GET_CLASS(cGUI3DWidget)
REFLECT_PROPERTIES(cGUI3DWidget, cGUITextureWidget)

// the pool of the derived classes' factories
int cGUI3DEntityData::getPool() {
    return 0;
}

void cGUI3DEntityData::endCreate() {
}

// The transform from the properties: mpMatrix (or the identity), the position added to the translation row (z 10
// without mpPositionZ), then the turns about x, y and z in degrees
extern "C" void gui3dEntityDataEvaluateTransform(cGUI3DEntityData* data, lua_State* context) {
    psCopyMtx44(&data->mTransform, &gIdentityMatrix);
    if (data->mpMatrix) {
        psCopyMtx44(&data->mTransform, &data->mpMatrix->getValue(context));
    }
    if (data->mpPositionX) {
        data->mTransform.m[3][0] += data->mpPositionX->getValue(context);
    }
    if (data->mpPositionY) {
        data->mTransform.m[3][1] += data->mpPositionY->getValue(context);
    }
    if (data->mpPositionZ) {
        data->mTransform.m[3][2] += data->mpPositionZ->getValue(context);
    } else {
        data->mTransform.m[3][2] = 10.0f;
    }
    if (data->mpRotateX) {
        psMatrixRotateX(data->mTransform.m, data->mpRotateX->getValue(context) * 0.017453292f);
    }
    if (data->mpRotateY) {
        psMatrixRotateYCosProductFirst(data->mTransform.m, data->mpRotateY->getValue(context) * 0.017453292f);
    }
    if (data->mpRotateZ) {
        psMatrixRotateZ(data->mTransform.m, data->mpRotateZ->getValue(context) * 0.017453292f);
    }
}

// a drawing's start state, the scene drawn single pass into an RGB5A3 texture (format 5) cleared to black
sGUI3DState::sGUI3DState() {
    mBlendMode = 1;
    mFilterCopy = 0;
    mClearColour[0] = 0;
    mClearColour[1] = 0;
    mClearColour[2] = 0;
    mClearColour[3] = 0;
    mTextureFormat = 5;
    mDownSamples = 0;
    mDstAlpha = 1;
}

// the render target is made with the widget
cGUI3DWidget::cGUI3DWidget()
    : meBlendMode(1), meTextureFormat(5), meModXMode(0), miRenderFlags(1), mpRenderTarget(0), mpFilterCopy(0),
      mpClearColour(0), mpDownSamples(0) {
    mpRenderTarget = new cTextureRenderTarget;
}

cGUI3DWidget::~cGUI3DWidget() {
    if (mpRenderTarget) {
        delete mpRenderTarget;
        mpRenderTarget = 0;
    }
}

extern "C" {

// the blend mode's GX value (0 and the unknown ones blend)
int gui3dWidgetBlendModeToGX(cGUI3DWidget* widget, u32 mode) {
    switch (mode) {
    case 1:
        return 1;
    case 2:
        return 2;
    case 3:
        return 3;
    case 4:
        return 4;
    case 5:
        return 5;
    case 6:
        return 6;
    case 7:
        return 7;
    default:
        return 1;
    }
}

// the texture format's GX value (the colour formats, CMPR, the copy and z formats; RGB5A3 otherwise)
int gui3dWidgetTextureFormatToGX(cGUI3DWidget* widget, u32 format) {
    switch (format) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 2;
    case 3:
        return 3;
    case 4:
        return 4;
    case 5:
        return 5;
    case 6:
        return 6;
    case 14:
        return 14;
    case 39:
        return 39;
    case 17:
        return 17;
    case 19:
        return 19;
    case 22:
        return 22;
    default:
        return 5;
    }
}

// the mod-x mode's value (off, x2, x4; off otherwise)
int gui3dWidgetModXModeToGX(cGUI3DWidget* widget, int mode) {
    switch (mode) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 2;
    default:
        return 0;
    }
}

// the texture window kept on the 640 x 480 screen: the size in 16 pixel steps, the position even and inside
void gui3dWidgetClampWindow(cGUI3DWidget* widget, sGUIRectState* state) {
    int width = (int)state->uvSize.x;
    if (width < 0) {
        width = 0;
    }
    if (width > 640) {
        width = 640;
    }
    width &= ~15;
    state->uvSize.x = width;
    int height = (int)state->uvSize.y;
    if (height < 0) {
        height = 0;
    }
    if (height > 480) {
        height = 480;
    }
    height &= ~15;
    state->uvSize.y = height;
    int x = (int)state->uvPos.x;
    if (x + width > 640) {
        x = 640 - width;
    }
    if (x < 0) {
        x = 0;
    }
    state->uvPos.x = x & ~1;
    int y = (int)state->uvPos.y;
    if (y + height > 480) {
        y = 480 - height;
    }
    if (y < 0) {
        y = 0;
    }
    state->uvPos.y = y & ~1;
}

// The texture widget's state, the window kept on screen, then the 3D properties
void gui3dWidgetEvaluateState(cGUI3DWidget* widget, lua_State* context, sGUI3DState* state) {
    widget->evaluate(context, state);
    gui3dWidgetClampWindow(widget, state);
    state->mBlendMode = gui3dWidgetBlendModeToGX(widget, widget->meBlendMode);
    state->mTextureFormat = gui3dWidgetTextureFormatToGX(widget, widget->meTextureFormat);
    if (widget->mpFilterCopy) {
        state->mFilterCopy = widget->mpFilterCopy->getValue(context);
    }
    if (widget->mpClearColour) {
        sU8Color colour = widget->mpClearColour->getValue(context).rgba;
        state->mClearColour[0] = colour.r;
        state->mClearColour[1] = colour.g;
        state->mClearColour[2] = colour.b;
        state->mClearColour[3] = colour.a;
    }
    if (widget->mpDownSamples) {
        state->mDownSamples = (int)widget->mpDownSamples->getValue(context);
    }
    if (widget->miRenderFlags & 1) {
        state->mDstAlpha = 1;
    } else {
        state->mDstAlpha = 0;
    }
}

}

// the sort key of a drawing: the widget's depth times the layer step (the same factor in every GUI draw)
static inline u16 drawOrder(int zDepth) {
    return (u16)(zDepth * ((gDrawLayerCount >> 5) & 0x7FF));
}

// the rendered texture drawn over the state's rectangle from its corner (the window size in texels); the texture
// and sprite belong to the render target, so the widget forgets them
void cGUI3DWidget::drawTexturedRect(sGUIRectState* state) {
    spriteBindWithTevColour3(state->mpSprite);
    spriteResetDrawState();
    sVec2 topLeft;
    topLeft.x = state->position.x;
    topLeft.y = state->position.y;
    sVec2 topRight;
    topRight.x = state->position.x + state->size.x;
    topRight.y = state->position.y;
    sVec2 bottomLeft;
    bottomLeft.x = state->position.x;
    bottomLeft.y = state->position.y + state->size.y;
    sVec2 bottomRight;
    bottomRight.x = state->position.x + state->size.x;
    bottomRight.y = state->position.y + state->size.y;
    sVec2 uvTopLeft = {0.0f, 0.0f};
    sVec2 uvTopRight = {0.0f, 0.0f};
    uvTopRight.x = state->uvSize.x;
    sVec2 uvBottomLeft = {0.0f, 0.0f};
    uvBottomLeft.y = state->uvSize.y;
    sVec2 uvBottomRight;
    uvBottomRight.x = state->uvSize.x;
    uvBottomRight.y = state->uvSize.y;
    draw2dTexturedQuad(&topLeft, &topRight, &bottomRight, &bottomLeft, &uvTopLeft, &uvTopRight, &uvBottomRight,
                       &uvBottomLeft, drawOrder(state->zDepth), &state->colour.rgba);
    mBounds.min.x = topLeft.x;
    mBounds.min.y = topLeft.y;
    mBounds.max.x = bottomRight.x;
    mBounds.max.y = bottomRight.y;
    mBounds.mEnabled = 1;
    if (mpTexture) {
        mpTexture = 0;
        mpSprite = 0;
    }
}

// ---- reflection statics and the property tables ----

#define ENUM_VALUE(name, value) cEnumValue(name, value)

// meBlendMode: the GX blend of the texture (gui3dWidgetBlendModeToGX)
static cEnumDescriptor sBlendMode("eGUI3DBlendMode",
    ENUM_VALUE("eGUI3DBlendMode_BLEND", 1) | ENUM_VALUE("eGUI3DBlendMode_ADDITIVE", 2)
    | ENUM_VALUE("eGUI3DBlendMode_SUBTRACTIVE", 3) | ENUM_VALUE("eGUI3DBlendMode_COPY", 4)
    | ENUM_VALUE("eGUI3DBlendMode_INVBLEND", 5) | ENUM_VALUE("eGUI3DBlendMode_DESTBLENDADDSOURCE", 6)
    | ENUM_VALUE("eGUI3DBlendMode_COPYDEST", 7));

// meTextureFormat: the GX texture formats (gui3dWidgetTextureFormatToGX)
static cEnumDescriptor sTextureFormat("eGUI3DTextureFormat",
    ENUM_VALUE("eGUI3DTextureFormat_I4", 0) | ENUM_VALUE("eGUI3DTextureFormat_I8", 1)
    | ENUM_VALUE("eGUI3DTextureFormat_IA4", 2) | ENUM_VALUE("eGUI3DTextureFormat_IA8", 3)
    | ENUM_VALUE("eGUI3DTextureFormat_RGB565", 4) | ENUM_VALUE("eGUI3DTextureFormat_RGB5A3", 5)
    | ENUM_VALUE("eGUI3DTextureFormat_RGBA8", 6) | ENUM_VALUE("eGUI3DTextureFormat_CMPR", 14));

// meModXMode (gui3dWidgetModXModeToGX)
static cEnumDescriptor sModXMode("eGUIModXMode",
    ENUM_VALUE("eGUIModXOff", 0) | ENUM_VALUE("eGUIModX2", 1) | ENUM_VALUE("eGUIModX4", 2));

// miRenderFlags: bit 0 asks for the destination alpha (sGUI3DState::mDstAlpha)
static cFlagsDescriptor sRenderFlags("eGUIRendFlags", cFlagValue("eGUIRendFlagSolidAlpha", 1));

// Abstract classes: no factory. The registrars come before the statics of their constructors, which are
// defined after them.
REFLECT_STATICS(cGUI3DEntityData, cEntity, 0, cTypeLink(0))

REFLECT_REGISTRAR(cGUI3DEntityDataRegistrar, sEntityDataRegistrar)

inline cGUI3DEntityDataRegistrar::cGUI3DEntityDataRegistrar() {
    static cPropertyGroup sGroup(cFxString("GUI_Model_Data"), cFxStringBuf("GUI 3D Entity Data"),
                                 &cGUI3DEntityData::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUI3DEntityData, "cGUIMetaNumber", mpPositionX, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUI3DEntityData, "cGUIMetaNumber", mpPositionY, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUI3DEntityData, "cGUIMetaNumber", mpPositionZ, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUI3DEntityData, "cGUIMetaNumber", mpRotateX, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUI3DEntityData, "cGUIMetaNumber", mpRotateY, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUI3DEntityData, "cGUIMetaNumber", mpRotateZ, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUI3DEntityData, "cGUIMetaMatrix", mpMatrix, 1, 4);
    static cPropertyGroupEnd sEnd;
}

REFLECT_STATICS(cGUI3DWidget, cGUITextureWidget, 0, cTypeLink(0))

REFLECT_REGISTRAR(cGUI3DWidgetRegistrar, sWidgetRegistrar)

inline cGUI3DWidgetRegistrar::cGUI3DWidgetRegistrar() {
    static cPropertyGroup sGroup(cFxString("GUI_Widget"), cFxStringBuf("GUIWidget properties"),
                                 &cGUI3DWidget::sClass);
    REFLECT_PROPERTY(cEnumPropertyDef, cGUI3DWidget, "eGUI3DBlendMode", meBlendMode, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cGUI3DWidget, "eGUI3DTextureFormat", meTextureFormat, 1, 4);
    static cEnumPropertyDef s_meModXMode("eGUIModXMode", "meModXMode", cGUI3DWidget::registerProperty,
                                         offsetof(cGUI3DWidget, meModXMode), 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUI3DWidget, "cGUIMetaBool", mpFilterCopy, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUI3DWidget, "cGUIMetaColour", mpClearColour, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUI3DWidget, "cGUIMetaNumber", mpDownSamples, 1, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, cGUI3DWidget, "sUInt32", miRenderFlags, 1, 4);
    static cPropertyGroupEnd sEnd;
}
