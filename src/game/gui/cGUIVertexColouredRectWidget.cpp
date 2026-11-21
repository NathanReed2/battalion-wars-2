// The rectangle widgets of the GUI: cGUIRectWidget (a filled rectangle, drawn with the white texture), cGUIVertexColouredRectWidget
// (a colour at each corner), and RenderRect's script object cFrontendRect (its base cFrontendDrawItem is cFrontendDrawItem.cpp).
#include "game/cGUIRectWidget.h"
#include "game/cGUIVertexColouredRectWidget.h"
#include "game/cFrontendRect.h"
#include "game/cGUIMetaVector.h"
#include "game/cGUIMetaColour.h"
#include "game/sGUIVertexColourState.h"
#include "game/sTexture.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/GUIScript.h"
#include "game/GUIStateOps.h"
#include "game/cTypeLink.h"
#include "game/cTypeList.h"
#include "game/cPropertyGroup.h"
#include "game/cPropertyGroupEnd.h"
#include "game/sprite_calls.h"
#include "game/sprite_unit_calls.h"
#include "game/texture_layer_calls.h"
#include "game/drawState.h"
#include "game/cShoreGrids.h"
#include "game/textureLayer.h"

static inline sU8Color modulatedBLow(const sU8Color& a, const sU8Color& b) {
    sU8Color product;
    product = a;
    psModulateColourBLow(&product, b);
    return product;
}

static inline void layObjectStateBLow(const cFrontendDrawItem& object, sGUIState& state) {
    state.position = state.position + object.mPos;
    state.colour.rgba = modulatedBLow(state.colour.rgba, object.mColour);
}

// the x of a 4:3 layout on a wide screen (squeezed to 0.75 and centred)
static inline f32 squeezeX(f32 x) {
    if (gWideScreen) {
        f32 offset = 80.0f;
        f32 scale = 0.75f;
        x = offset + scale * x;
    }
    return x;
}

// the sort key of a drawing: the widget's depth times the layer step (the same factor in every GUI draw)
static inline u16 drawOrder(int zDepth) {
    return (u16)(zDepth * ((gDrawLayerCount >> 5) & 0x7FF));
}

// cGUIRectWidget: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIRectWidget)
REFLECT_REGISTER_PROPERTY(cGUIRectWidget)
REFLECT_SUPER_PROPERTIES(cGUIRectWidget)
REFLECT_SAVE(cGUIRectWidget)

REFLECT_FACTORY(cGUIRectWidget)

// cGUIRectWidget: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIRectWidget, cGUIWidget)
REFLECT_RESOLVE(cGUIRectWidget, cGUIWidget)
REFLECT_GET_CLASS(cGUIRectWidget)
REFLECT_PROPERTIES(cGUIRectWidget, cGUIWidget)

// cGUIVertexColouredRectWidget: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIVertexColouredRectWidget)
REFLECT_REGISTER_PROPERTY(cGUIVertexColouredRectWidget)
REFLECT_SUPER_PROPERTIES(cGUIVertexColouredRectWidget)
REFLECT_SAVE(cGUIVertexColouredRectWidget)

REFLECT_FACTORY(cGUIVertexColouredRectWidget)

// cGUIVertexColouredRectWidget: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIVertexColouredRectWidget, cGUIRectWidget)
REFLECT_RESOLVE(cGUIVertexColouredRectWidget, cGUIRectWidget)
REFLECT_GET_CLASS(cGUIVertexColouredRectWidget)
REFLECT_PROPERTIES(cGUIVertexColouredRectWidget, cGUIRectWidget)

void cGUIRectWidget::evaluate(lua_State* L, sGUIShapeState* state) {
    evaluateState(L, state);
    if (mpSize) {
        sVectorXZ size = mpSize->getValue(L);
        state->size.x = size.x;
        state->size.y = size.z;
    }
    if (mpShear) {
        sVectorXZ shear = mpShear->getValue(L);
        state->shear.x = shear.x;
        state->shear.y = shear.z;
    }
}

void cGUIRectWidget::draw(sGUIShapeState* state) {
    sVec2 topLeft = state->position;
    sVec2 bottomRight = state->position + state->size;
    topLeft.x = squeezeX(topLeft.x);
    bottomRight.x = squeezeX(bottomRight.x);
    sVec2 topRight;
    topRight.x = bottomRight.x;
    topRight.y = topLeft.y;
    sVec2 bottomLeft;
    bottomLeft.x = topLeft.x;
    bottomLeft.y = bottomRight.y;
    if (mpShear) {
        f32 width;
        f32 height = topLeft.y - bottomRight.y;
        width = bottomRight.x - topLeft.x;
        f32 skewX = 0.5 * (height * state->shear.x);
        f32 skewY = 0.5 * (width * state->shear.y);
        topLeft.x = topLeft.x - skewX;
        topRight.x = topRight.x - skewX;
        bottomLeft.x = bottomLeft.x + skewX;
        bottomRight.x = bottomRight.x + skewX;
        topLeft.y = topLeft.y - skewY;
        topRight.y = topRight.y + skewY;
        bottomLeft.y = bottomLeft.y - skewY;
        bottomRight.y = bottomRight.y + skewY;
    }
    sSprite sprite;
    spriteConstructFromTexture(&sprite, gEmptyTexture);
    spriteResetDrawState();
    spriteBindWithTevColour3(&sprite);
    textureLoadDummyInSlot(0);
    // the UV window is the white texture's whole size
    sTexture* texture = (sTexture*)sprite.mLayers[0].mpTexture;
    sVec2 uvTopLeft = {0.0f, 0.0f};
    sVec2 uvTopRight = {0.0f, 0.0f};
    uvTopRight.x = (f32)texture->getWidth();
    sVec2 uvBottomRight;
    uvBottomRight.x = (f32)texture->getWidth();
    uvBottomRight.y = (f32)texture->getHeight();
    sVec2 uvBottomLeft = {0.0f, 0.0f};
    uvBottomLeft.y = (f32)texture->getHeight();
    draw2dTexturedQuad(&topLeft, &topRight, &bottomRight, &bottomLeft, &uvTopLeft, &uvTopRight, &uvBottomRight,
                &uvBottomLeft, drawOrder(state->zDepth), &state->colour.rgba);
    mBounds.min.x = topLeft.x;
    mBounds.min.y = topLeft.y;
    mBounds.max.x = bottomRight.x;
    mBounds.max.y = bottomRight.y;
    mBounds.mEnabled = 1;
    spriteDestruct(&sprite, -1);
}

void cGUIRectWidget::onRender(void* context) {
    sGUIShapeState state;
    cGUIWidget::onRender(context);
    evaluate((lua_State*)context, &state);
    layOwnState(this, state);
    if (state.visible) {
        draw(&state);
    }
}

void cGUIVertexColouredRectWidget::evaluate(lua_State* L, sGUIVertexColourState* state) {
    cGUIRectWidget::evaluate(L, state);
    if (mpTLColour) {
        state->topLeft = mpTLColour->getValue(L).rgba;
    }
    if (mpTRColour) {
        state->topRight = mpTRColour->getValue(L).rgba;
    }
    if (mpBRColour) {
        state->bottomRight = mpBRColour->getValue(L).rgba;
    }
    if (mpBLColour) {
        state->bottomLeft = mpBLColour->getValue(L).rgba;
    }
}

// modulated (GUIStateOps.h) for the vertex-coloured rect: b's second pair through a pointer of its own
static inline sU8Color modulatedBHiPtr(const sU8Color& a, const sU8Color& b) {
    sU8Color product;
    product = a;
    psModulateColourBHiPtr(&product, &b);
    return product;
}

void cGUIVertexColouredRectWidget::draw(sGUIVertexColourState* state) {
    sVec2 topLeft = state->position;
    sVec2 bottomRight = state->position + state->size;
    topLeft.x = squeezeX(topLeft.x);
    bottomRight.x = squeezeX(bottomRight.x);
    sVec2 topRight;
    topRight.x = bottomRight.x;
    topRight.y = topLeft.y;
    sVec2 bottomLeft;
    bottomLeft.x = topLeft.x;
    bottomLeft.y = bottomRight.y;
    if (mpShear) {
        f32 width;
        f32 height = topLeft.y - bottomRight.y;
        width = bottomRight.x - topLeft.x;
        f32 skewX = 0.5 * (height * state->shear.x);
        f32 skewY = 0.5 * (width * state->shear.y);
        topLeft.x = topLeft.x - skewX;
        topRight.x = topRight.x - skewX;
        bottomLeft.x = bottomLeft.x + skewX;
        bottomRight.x = bottomRight.x + skewX;
        topLeft.y = topLeft.y - skewY;
        topRight.y = topRight.y + skewY;
        bottomLeft.y = bottomLeft.y - skewY;
        bottomRight.y = bottomRight.y + skewY;
    }
    // each corner colour times the widget's colour
    const sU8Color& colour = state->colour.rgba;
    state->topLeft = modulatedBHiPtr(state->topLeft, colour);
    state->topRight = modulatedBHiPtr(state->topRight, colour);
    state->bottomRight = modulatedBHiPtr(state->bottomRight, colour);
    state->bottomLeft = modulatedBHiPtr(state->bottomLeft, colour);
    sSprite sprite;
    spriteConstructFromTexture(&sprite, gEmptyTexture);
    spriteBindWithTevColour3(&sprite);
    spriteResetDrawState();
    textureLoadDummyInSlot(0);
    sTexture* texture = (sTexture*)sprite.mLayers[0].mpTexture;
    sVec2 uvTopLeft = {0.0f, 0.0f};
    sVec2 uvTopRight = {0.0f, 0.0f};
    uvTopRight.x = (f32)texture->getWidth();
    sVec2 uvBottomRight;
    uvBottomRight.x = (f32)texture->getWidth();
    uvBottomRight.y = (f32)texture->getHeight();
    sVec2 uvBottomLeft = {0.0f, 0.0f};
    uvBottomLeft.y = (f32)texture->getHeight();
    draw2dTexturedQuadFourColours(&topLeft, &topRight, &bottomRight, &bottomLeft, &uvTopLeft, &uvTopRight, &uvBottomRight,
                &uvBottomLeft, drawOrder(state->zDepth), &state->topLeft, &state->topRight, &state->bottomRight,
                &state->bottomLeft);
    mBounds.min.x = topLeft.x;
    mBounds.min.y = topLeft.y;
    mBounds.max.x = bottomRight.x;
    mBounds.max.y = bottomRight.y;
    mBounds.mEnabled = 1;
    spriteDestruct(&sprite, -1);
}

void cGUIVertexColouredRectWidget::onRender(void* context) {
    sGUIVertexColourState state;
    cGUIWidget::onRender(context);
    evaluate((lua_State*)context, &state);
    layOwnState(this, state);
    if (state.visible) {
        draw(&state);
    }
}

cFrontendRect::cFrontendRect() {
}

cFrontendRect::~cFrontendRect() {
}

// the table's elements 1 to 3 are the position, size and colour (or alpha)
void cFrontendRect::readState(lua_State* L, sGUIShapeState* state) {
    bool done = false;
    int i = 1;
    while (!done) {
        lua_rawgeti(L, -1, i);
        switch (lua_type(L, -1)) {
        case LUA_TNIL:
            done = true;
            break;
        case LUA_TBOOLEAN:
        case LUA_TLIGHTUSERDATA:
        case LUA_TUSERDATA:
        case LUA_TTHREAD:
            break;
        case LUA_TNUMBER:
            switch (i) {
            case 3:
                state->colour.rgba.a = (u8)lua_tonumber(L, -1);
                break;
            }
            break;
        case LUA_TSTRING:
            switch (i) {
            case 1:
                guiReadNamedVector2(L, &state->position.x);
                break;
            case 2:
                guiReadNamedVector2(L, &state->size.x);
                break;
            case 3:
                guiReadNamedColour(L, &state->colour.rgba.r);
                break;
            }
            break;
        case LUA_TTABLE:
            switch (i) {
            case 1:
                guiReadVector2Table(L, &state->position.x, -1);
                break;
            case 2:
                guiReadVector2Table(L, &state->size.x, -1);
                break;
            case 3:
                guiReadColourTable(L, &state->colour.rgba.r, -1);
                break;
            }
            break;
        case LUA_TFUNCTION:
            lua_pushnumber(L, 0.0);
            switch (i) {
            case 1:
                guiCallVector2Strict(L, &state->position.x);
                break;
            case 2:
                guiCallVector2Strict(L, &state->size.x);
                break;
            case 3:
                guiCallColour(L, &state->colour.rgba.r);
                break;
            }
            break;
        }
        lua_pop(L, 1);
        i++;
    }
}

// the rectangle in the colour (this is not read)
void cFrontendRect::draw(sGUIShapeState* state) {
    sVec2 topLeft = state->position;
    sVec2 bottomRight = state->position + state->size;
    topLeft.x = squeezeX(topLeft.x);
    bottomRight.x = squeezeX(bottomRight.x);
    draw2dFillRectFloats(&topLeft, &bottomRight, drawOrder(state->zDepth), &state->colour.rgba.r);
}

void cFrontendRect::render(lua_State* L) {
    sGUIShapeState state;
    if (guiHasStateField(L, GUISTATE_IS_ACTIVE) && !guiGetStateBool(L, GUISTATE_IS_ACTIVE)) {
        return;
    }
    readState(L, &state);
    layObjectStateBLow(*this, state);
    draw(&state);
}

void cFrontendRect::close(lua_State*) {}

void cFrontendRect::update() {}

void cFrontendRect::open(lua_State*) {}

cGUIVertexColouredRectWidget::~cGUIVertexColouredRectWidget() {}

// ---- reflection statics and the property tables ----
REFLECT_STATICS(cGUIRectWidget, cGUIWidget, cGUIRectWidget::create,
                cTypeLink("cGUIMetaVector") | cTypeLink("cGUIMetaColour"))

// The registrars come before the guards of their constructors' statics.
REFLECT_REGISTRAR(cGUIRectWidgetRegistrar, sRectWidgetRegistrar)

inline cGUIRectWidgetRegistrar::cGUIRectWidgetRegistrar() {
    static cPropertyGroup sGroup(cFxString("GUI_Widget"), cFxStringBuf("GUIWidget properties"),
                                 &cGUIRectWidget::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIRectWidget, "cGUIMetaVector", mpSize, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIRectWidget, "cGUIMetaVector", mpShear, 1, 4);
    static cPropertyGroupEnd sEnd;
}

REFLECT_STATICS(cGUIVertexColouredRectWidget, cGUIRectWidget, cGUIVertexColouredRectWidget::create,
                cTypeLink("cGUIRectWidget"))

REFLECT_REGISTRAR(cGUIVertexColouredRectWidgetRegistrar, sVertexColouredRectWidgetRegistrar)

inline cGUIVertexColouredRectWidgetRegistrar::cGUIVertexColouredRectWidgetRegistrar() {
    static cPropertyGroup sGroup(cFxString("GUI_Widget"), cFxStringBuf("GUIWidget properties"),
                                 &cGUIVertexColouredRectWidget::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIVertexColouredRectWidget, "cGUIMetaColour", mpTLColour, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIVertexColouredRectWidget, "cGUIMetaColour", mpTRColour, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIVertexColouredRectWidget, "cGUIMetaColour", mpBRColour, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIVertexColouredRectWidget, "cGUIMetaColour", mpBLColour, 1, 4);
    static cPropertyGroupEnd sEnd;
}
