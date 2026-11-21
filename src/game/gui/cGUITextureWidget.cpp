// The texture widgets of the GUI: cGUITextureWidget (a texture in a rectangle), cGUIAnimTexWidget (one of 50 textures) and
// the script command that draws a texture (OpenTexture, RenderTexture, CloseTexture), with the static initialiser.
#include "game/cGUITextureWidget.h"
#include "game/cGUIAnimTexWidget.h"
#include "game/cGUIMetaVector.h"
#include "game/cGUIMetaNumber.h"
#include "game/cFrontendTexture.h"
#include "game/sGUIRectState.h"
#include "game/cTexture.h"
#include "game/cTextureResource.h"
#include "game/cObjectPropertyDef.h"
#include "game/cPropertyGroupEnd.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/GUIScript.h"
#include "game/sprite_calls.h"
#include "game/sprite_unit_calls.h"
#include "game/kuju_ps.h"
#include "game/GUIStateOps.h"
#include "game/net/libc.h"
#include "game/cShoreGrids.h"
#include "game/drawState.h"

extern f32 gFrameRate;                            // the frame rate of the game (60.0)

// the x of a 4:3 layout on a wide screen (squeezed to 0.75 and centred)
static inline f32 squeezeX(f32 x) {
    if (gWideScreen) {
        f32 offset = 80.0f;
        x = offset + 0.75f * x;
    }
    return x;
}

// squeezeX with the 0.75 in a local of its own
static inline f32 squeezeXScaled(f32 x) {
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

// cGUITextureWidget: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUITextureWidget)
REFLECT_REGISTER_PROPERTY(cGUITextureWidget)
REFLECT_SUPER_PROPERTIES(cGUITextureWidget)
REFLECT_SAVE(cGUITextureWidget)

REFLECT_FACTORY(cGUITextureWidget)

// cGUITextureWidget: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUITextureWidget, cGUIRectWidget)
REFLECT_RESOLVE(cGUITextureWidget, cGUIRectWidget)
REFLECT_GET_CLASS(cGUITextureWidget)
REFLECT_PROPERTIES(cGUITextureWidget, cGUIRectWidget)

void cGUITextureWidget::onLevelLoaded() {
    if (mpSprite) {
        spriteDestruct(mpSprite, 1);
        mpSprite = 0;
    }
}

void cGUITextureWidget::onOpen(void* context) {
    cGUIWidget::onOpen(context);
    if (!mpSprite) {
        createSprite();
    }
}

void cGUITextureWidget::evaluate(lua_State* L, sGUIRectState* state) {
    if (mpTexture) {
        state->size.x = mpTexture->getWidth();
        state->size.y = mpTexture->getHeight();
    }
    cGUIRectWidget::evaluate(L, state);
    if (mpUVPos) {
        sVectorXZ pos = mpUVPos->getValue(L);
        state->uvPos.x = pos.x;
        state->uvPos.y = pos.z;
    }
    if (mpUVSize) {
        sVectorXZ size = mpUVSize->getValue(L);
        state->uvSize.x = size.x;
        state->uvSize.y = size.z;
    } else if (mpTexture) {
        state->uvSize.x = mpTexture->getWidth();
        state->uvSize.y = mpTexture->getHeight();
    }
}

// the second corner through squeezeXScaled, the shear's width and height in locals
void cGUITextureWidget::drawTexturedRect(sGUIRectState* state) {
    spriteBindWithTevColour3(state->mpSprite);
    spriteResetDrawState();
    sVec2 topLeft = state->position;
    sVec2 bottomRight = state->position + state->size;
    topLeft.x = squeezeX(topLeft.x);
    bottomRight.x = squeezeXScaled(bottomRight.x);
    sVec2 topRight;
    topRight.x = bottomRight.x;
    topRight.y = topLeft.y;
    sVec2 bottomLeft;
    bottomLeft.x = topLeft.x;
    bottomLeft.y = bottomRight.y;
    sVec2 uvTopLeft = state->uvPos;
    sVec2 uvBottomRight = state->uvPos + state->uvSize;
    sVec2 uvTopRight;
    uvTopRight.x = uvBottomRight.x;
    uvTopRight.y = uvTopLeft.y;
    sVec2 uvBottomLeft;
    uvBottomLeft.x = uvTopLeft.x;
    uvBottomLeft.y = uvBottomRight.y;
    if (mpShear) {
        f32 width = bottomRight.x - topLeft.x;
        f32 height = topLeft.y - bottomRight.y;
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
    draw2dTexturedQuad(&topLeft, &topRight, &bottomRight, &bottomLeft, &uvTopLeft, &uvTopRight, &uvBottomRight,
                &uvBottomLeft, drawOrder(state->zDepth), &state->colour.rgba);
    mBounds.min.x = topLeft.x;
    mBounds.min.y = topLeft.y;
    mBounds.max.x = bottomRight.x;
    mBounds.max.y = bottomRight.y;
    mBounds.mEnabled = 1;
}

void cGUITextureWidget::onRender(void* context) {
    sGUIRectState state;
    cGUIWidget::onRender(context);
    state.mpSprite = mpSprite;
    if (state.mpSprite) {
        evaluate((lua_State*)context, &state);
        layOwnState(this, state);
        if (state.visible) {
            drawTexturedRect(&state);
        }
    }
}

void cGUITextureWidget::onClose(void* context) {
    cGUIWidget::onClose(context);
    if (mpSprite) {
        spriteDestruct(mpSprite, 1);
        mpSprite = 0;
    }
}

void cGUITextureWidget::createSprite() {
    if (mpTexture) {
        void* memory = spriteFreelistTake(0x4C);
        if (memory) {
            memory = spriteConstructFromTexture(memory, mpTexture);
        }
        mpSprite = (sSprite*)memory;
        spriteSetLayerWrap(mpSprite, 0, 5);
    } else if (mpSprite) {
        spriteDestruct(mpSprite, 1);
        mpSprite = 0;
    }
}

// cGUIAnimTexWidget: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIAnimTexWidget)
REFLECT_REGISTER_PROPERTY(cGUIAnimTexWidget)
REFLECT_SUPER_PROPERTIES(cGUIAnimTexWidget)
REFLECT_SAVE(cGUIAnimTexWidget)

// create, create2
REFLECT_FACTORY(cGUIAnimTexWidget)

// cGUIAnimTexWidget: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIAnimTexWidget, cGUITextureWidget)
REFLECT_RESOLVE(cGUIAnimTexWidget, cGUITextureWidget)
REFLECT_GET_CLASS(cGUIAnimTexWidget)
REFLECT_PROPERTIES(cGUIAnimTexWidget, cGUITextureWidget)

void cGUIAnimTexWidget::onOpen(void* context) {
    for (int i = 0; i < 50; i++) {
        if (!mSprites[i]) {
            mpTexture = mpTextureArray[i];
            mpSprite = 0;
            createSprite();
            mSprites[i] = mpSprite;
        }
    }
}

void cGUIAnimTexWidget::onUpdate(void* context) {
    if (mpFrame) {
        mFrame = (int)mpFrame->getValue((lua_State*)context);
        selectFrame();
    } else {
        f32 frameRate;
        f32 rate;
        rate = 30.0f;
        frameRate = gFrameRate;
        while (mFrame >= 50) {
            mFrame -= 50;
        }
        while (mFrame < 0) {
            mFrame += 50;
        }
        selectFrame();
        if (mpRate) {
            rate = mpRate->getValue((lua_State*)context);
        }
        rate /= frameRate;
        mFraction = mFraction + rate;
        while (mFraction >= 1.0f) {
            mFraction -= 1.0f;
            mFrame++;
        }
        while (mFraction <= -1.0f) {
            mFraction += 1.0f;
            mFrame--;
        }
    }
}

void cGUIAnimTexWidget::onClose(void* context) {
    mpSprite = 0;
    mpTexture = 0;
    for (int i = 0; i < 50; i++) {
        if (mSprites[i]) {
            spriteDestruct(mSprites[i], 1);
            mSprites[i] = 0;
        }
    }
}

void cGUIAnimTexWidget::selectFrame() {
    mpSprite = mSprites[mFrame];
    if (!mpSprite) {
        mpTexture = mpTextureArray[mFrame];
        createSprite();
        mSprites[mFrame] = mpSprite;
    }
    if (!mpSprite) {
        mFrame = 0;
        mpSprite = mSprites[mFrame];
    }
}

cFrontendTexture::cFrontendTexture() {
}

cFrontendTexture::~cFrontendTexture() {
}

// the object of the texture called name, unless the state already has one
void cFrontendTexture::setSprite(lua_State* L, const char* name) {
    if (!name || !*name) {
        return;
    }
    if (!guiGetStateObject(L, GUISTATE_OBJECT_PTR)) {
        sSpriteTextureRequest request;
        request.mFlagsA = 0x1460;
        request.mFlagsB = 0x1460;
        strncpy(request.mName, name, 32);                   // the name and the empty second name
        request.mName2[0] = 0;
        void* object = spriteFreelistTake(0x4C);
        if (object) {
            object = spriteInitFromTextureRequest(object, &request, 0);
        }
        guiSetStateObject(L, GUISTATE_OBJECT_PTR, object);
    }
}

// the table's first element names the texture
void cFrontendTexture::open(lua_State* L) {
    char name[0x40];
    name[0] = 0;
    lua_rawgeti(L, -1, 1);
    switch (lua_type(L, -1)) {
    case LUA_TNUMBER:
        break;
    case LUA_TSTRING:
        guiReadString(L, name, 0x40);
        break;
    case LUA_TTABLE:
        break;
    }
    lua_pop(L, 1);
    setSprite(L, name);
}

// the four corners of the rectangle (no shear), the UV window, the colour
void cFrontendTexture::draw(sGUIRectState* state) {
    spriteBindWithTevColour3(state->mpSprite);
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
    sVec2 uvTopLeft;
    uvTopLeft.x = state->uvPos.x;
    uvTopLeft.y = state->uvPos.y;
    sVec2 uvTopRight;
    uvTopRight.x = state->uvPos.x + state->uvSize.x;
    uvTopRight.y = state->uvPos.y;
    sVec2 uvBottomLeft;
    uvBottomLeft.x = state->uvPos.x;
    uvBottomLeft.y = state->uvPos.y + state->uvSize.y;
    sVec2 uvBottomRight;
    uvBottomRight.x = state->uvPos.x + state->uvSize.x;
    uvBottomRight.y = state->uvPos.y + state->uvSize.y;
    topLeft.x = squeezeXScaled(topLeft.x);
    topRight.x = squeezeXScaled(topRight.x);
    bottomRight.x = squeezeXScaled(bottomRight.x);
    bottomLeft.x = squeezeXScaled(bottomLeft.x);
    draw2dTexturedQuad(&topLeft, &topRight, &bottomRight, &bottomLeft, &uvTopLeft, &uvTopRight, &uvBottomRight,
                &uvBottomLeft, drawOrder(state->zDepth), &state->colour.rgba);
}

// the table's elements 2 to 6 are the position, size, UV position, UV size and colour (or alpha)
void cFrontendTexture::readState(lua_State* L, sGUIRectState* state) {
    bool done = false;
    int i = 2;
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
            case 6:
                state->colour.rgba.a = (u8)lua_tonumber(L, -1);
                break;
            }
            break;
        case LUA_TSTRING:
            switch (i) {
            case 2:
                guiReadNamedVector2(L, &state->position.x);
                break;
            case 3:
                guiReadNamedVector2(L, &state->size.x);
                break;
            case 4:
                guiReadNamedVector2(L, &state->uvPos.x);
                break;
            case 5:
                guiReadNamedVector2(L, &state->uvSize.x);
                break;
            case 6:
                guiReadNamedColour(L, &state->colour.rgba.r);
                break;
            }
            break;
        case LUA_TTABLE:
            switch (i) {
            case 2:
                guiReadVector2Table(L, &state->position.x, -1);
                break;
            case 3:
                guiReadVector2Table(L, &state->size.x, -1);
                break;
            case 4:
                guiReadVector2Table(L, &state->uvPos.x, -1);
                break;
            case 5:
                guiReadVector2Table(L, &state->uvSize.x, -1);
                break;
            case 6:
                guiReadColourTable(L, &state->colour.rgba.r, -1);
                break;
            }
            break;
        case LUA_TFUNCTION:
            lua_pushnumber(L, 0.0);
            switch (i) {
            case 2:
                guiCallVector2Strict(L, &state->position.x);
                break;
            case 3:
                guiCallVector2Strict(L, &state->size.x);
                break;
            case 4:
                guiCallVector2Strict(L, &state->uvPos.x);
                break;
            case 5:
                guiCallVector2Strict(L, &state->uvSize.x);
                break;
            case 6:
                guiCallColour(L, &state->colour.rgba.r);
                break;
            }
            break;
        }
        lua_pop(L, 1);
        i++;
    }
}

// layObjectState (GUIStateOps.h) with the colour product through psModulateColourBLow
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

void cFrontendTexture::render(lua_State* L) {
    sGUIRectState state;
    if (!guiHasStateField(L, GUISTATE_IS_ACTIVE) || guiGetStateBool(L, GUISTATE_IS_ACTIVE)) {
        state.mpSprite = (sSprite*)guiGetStateObject(L, GUISTATE_OBJECT_PTR);
        if (state.mpSprite) {
            readState(L, &state);
            layObjectStateBLow(*this, state);
            draw(&state);
        }
    }
}

void cFrontendTexture::close(lua_State* L) {
    sSprite* sprite = (sSprite*)guiGetStateObject(L, GUISTATE_OBJECT_PTR);
    if (sprite) {
        spriteDestruct(sprite, 1);
        guiSetStateObject(L, GUISTATE_OBJECT_PTR, 0);
    }
}

// ---- reflection statics and the property tables ----
// The texture member's definition
inline cTextureResource::cTextureResource(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                                          int offset, int count, int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

REFLECT_STATICS(cGUITextureWidget, cGUIRectWidget, cGUITextureWidget::create, cTypeLink("cGUIMetaVector"))

REFLECT_REGISTRAR(cGUITextureWidgetRegistrar, sTextureWidgetRegistrar)

inline cGUITextureWidgetRegistrar::cGUITextureWidgetRegistrar() {
    static cPropertyGroup sGroup(cFxString("GUI_Widget"), cFxStringBuf("GUIWidget properties"),
                                 &cGUITextureWidget::sClass);
    REFLECT_PROPERTY(cTextureResource, cGUITextureWidget, "cTexture", mpTexture, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUITextureWidget, "cGUIMetaVector", mpUVPos, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUITextureWidget, "cGUIMetaVector", mpUVSize, 1, 4);
    static cPropertyGroupEnd sEnd;
}

REFLECT_STATICS(cGUIAnimTexWidget, cGUITextureWidget, cGUIAnimTexWidget::create, cTypeLink("cGUIMetaVector"))

REFLECT_REGISTRAR(cGUIAnimTexWidgetRegistrar, sAnimTexWidgetRegistrar)

inline cGUIAnimTexWidgetRegistrar::cGUIAnimTexWidgetRegistrar() {
    static cPropertyGroup sGroup(cFxString("GUI_Widget"), cFxStringBuf("GUIWidget properties"),
                                 &cGUIAnimTexWidget::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIAnimTexWidget, "cGUIMetaNumber", mpRate, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIAnimTexWidget, "cGUIMetaNumber", mpFrame, 1, 4);
    static cPropertyGroupEnd sEnd;
    static cPropertyGroup sArrayGroup(cFxString("GUI_Texture_Array"), cFxStringBuf("GUIWidget Animated Texture Array"),
                                      &cGUIAnimTexWidget::sClass);
    REFLECT_PROPERTY(cTextureResource, cGUIAnimTexWidget, "cTexture", mpTextureArray, 50, 4);
    static cPropertyGroupEnd sArrayEnd;
}
