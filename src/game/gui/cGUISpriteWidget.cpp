// The sprite widget (cGUISpriteWidget: reflection, event slots, drawing, static initialiser) and the scripted sprite
// the frontend opens, draws and closes (cFrontendSprite).
#include "game/cGUISpriteWidget.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cFrontendSprite.h"
#include "game/sGUISpriteState.h"
#include "game/GUIStateOps.h"
#include "game/GUIScript.h"
#include "game/cGUIMetaScale.h"
#include "game/cGUIMetaNumber.h"
#include "game/cSprite.h"
#include "game/sSpriteBounds.h"
#include "game/sU8ColorAligned.h"
#include "game/findObject.h"
#include "game/cGUIButtonSpriteSet.h"
#include "game/cObjectPropertyDef.h"
#include "game/cPropertyGroupEnd.h"
#include "game/msl_math_calls.h"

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

extern s32 gDrawLayerCount;                            // number of draw layers

// cGUISpriteWidget: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUISpriteWidget)
REFLECT_REGISTER_PROPERTY(cGUISpriteWidget)
REFLECT_SUPER_PROPERTIES(cGUISpriteWidget)
REFLECT_SAVE(cGUISpriteWidget)

REFLECT_FACTORY(cGUISpriteWidget)

// cGUISpriteWidget: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUISpriteWidget, cGUIWidget)
REFLECT_RESOLVE(cGUISpriteWidget, cGUIWidget)
REFLECT_GET_CLASS(cGUISpriteWidget)
REFLECT_PROPERTIES(cGUISpriteWidget, cGUIWidget)

// The sprite starts again: frame 0, animation time 0
extern "C" void guiSpriteWidgetRestart(cGUISpriteWidget* widget);

void cGUISpriteWidget::onOpen(void* context) {
    cGUIWidget::onOpen(context);
    guiSpriteWidgetRestart(this);
}

extern "C" void guiSpriteWidgetEvaluateState(cGUISpriteWidget* widget, lua_State* L, sGUISpriteState* state) {
    widget->evaluateState(L, state);
    if (widget->mpScale) {
        sVectorXZ scale = widget->mpScale->getValue(L);
        state->mScale.x = scale.x;
        state->mScale.y = scale.z;
    }
    if (widget->mpAngle) {
        state->mAngle = widget->mpAngle->getValue(L);
    }
}

// cSprite's rotation setter and angle setter (also inline in scriptBindings)
static inline void setSpriteRotation(cSprite* sprite, const sVec2& rotation) {
    sprite->mRotation = rotation;
    if (sprite->mRotation.x == kSpriteNoRotation.x && sprite->mRotation.y == kSpriteNoRotation.y) {
        sprite->mFlags &= ~SPRPROP_ROTATED;
    } else {
        sprite->mFlags |= SPRPROP_ROTATED;
    }
}

static inline void setSpriteAngle(cSprite* sprite, f32 angle) {
    sVec2 rotation;
    rotation.x = (f32)sin(angle);
    rotation.y = (f32)cos(angle);
    setSpriteRotation(sprite, rotation);
}

// cSprite members: rotation (0, 1) and scale (1, 1) without the comparison the setters make
static inline void resetRotation(cSprite* sprite) {
    sprite->mRotation = kSpriteNoRotation;
    sprite->mFlags &= ~SPRPROP_ROTATED;
}

static inline void resetScale(cSprite* sprite) {
    sprite->mScale = kSpriteNoScale;
    sprite->mFlags &= ~SPRPROP_SCALED;
}

// the colour is handed on as a word (sU8ColorAligned: the aligned sU8Color)
static inline void setSpriteColour(cSprite* sprite, sU8ColorAligned colour) {
    sprite->mColour = colour;
}

// The state's sprite gets its rotation, scale and colour from the state, and its draw order from the widget plane
// (both draw slots)
static inline void layState(sGUISpriteState* state) {
    if (state->mAngle == 0.0f) {
        resetRotation(state->mpSprite);
    } else {
        setSpriteAngle(state->mpSprite, 0.017453292f * state->mAngle);
    }
    if (state->mScale.x == 1.0f && state->mScale.y == 1.0f) {
        resetScale(state->mpSprite);
    } else {
        state->mpSprite->setScale(state->mScale);
    }
    setSpriteColour(state->mpSprite, *(sU8ColorAligned*)&state->colour.rgba);
    state->mpSprite->mOrder = state->zDepth * ((u16)gDrawLayerCount >> 5);
}

void cGUISpriteWidget::drawSprite(sGUISpriteState* state) {
    state->mpSprite->setPos(state->position + mVec68);
    layState(state);
    state->mpSprite->draw(1, 1, (sSpriteBounds*)&mBounds);
}

void cGUISpriteWidget::onRender(void* context) {
    sGUISpriteState state;
    cGUIWidget::onRender(context);
    state.mpSprite = mpSprite;
    if (state.mpSprite) {
        guiSpriteWidgetEvaluateState(this, (lua_State*)context, &state);
        layOwnState(this, state);
        if (state.visible) {
            drawSprite(&state);
        }
    }
}

extern "C" void guiSpriteWidgetRestart(cGUISpriteWidget* widget) {
    cSprite* sprite = widget->mpSprite;
    if (sprite) {
        sprite->mFrame = 0;
        sprite->mTimer = 0.0f;
    }
}

cFrontendSprite::cFrontendSprite() : mAngle(0.0f) {}

cFrontendSprite::~cFrontendSprite() {}

extern "C" void guiSpriteObjectSetStateSprite(cFrontendSprite* object, lua_State* L, u32 id) {
    cObjectId objectId;
    objectId.mValue = id;
    if (id) {
        if (!guiGetStateObject(L, GUISTATE_OBJECT_PTR)) {
            cGUIButtonSpriteSet* set = static_cast<cGUIButtonSpriteSet*>(findObject(objectId));     // holds a cSprite
            if (set) {
                cSprite* sprite = set->mpNormal;
                if (sprite) {
                    sprite->mFrame = 0;
                    sprite->mTimer = 0.0f;
                    guiSetStateObject(L, GUISTATE_OBJECT_PTR, sprite);
                }
            }
        }
    }
}

// element 1 of the script's table is the object's id (a number, a global's name or a function)
void cFrontendSprite::open(lua_State* L) {
    u32 id = 0;
    lua_rawgeti(L, -1, 1);
    switch (lua_type(L, -1)) {
    case LUA_TNUMBER:
        id = (u32)lua_tonumber(L, -1);
        break;
    case LUA_TSTRING:
        id = (u32)guiReadNamedNumber(L);
        break;
    case LUA_TFUNCTION:
        lua_pushnumber(L, 0.0);
        id = (u32)guiCallNumber(L);
        break;
    case LUA_TTABLE:
    case LUA_TUSERDATA:
    case LUA_TTHREAD:
        break;
    }
    lua_settop(L, -2);
    guiSpriteObjectSetStateSprite(this, L, id);
}

extern "C" void guiSpriteObjectReadStateElements(cFrontendSprite* object, lua_State* L, sGUISpriteState* state) {
    bool done = false;
    int i = 2;
    while (!done) {
        lua_rawgeti(L, -1, i);
        switch (lua_type(L, -1)) {
        case LUA_TNIL:
            done = true;
            break;
        case LUA_TNUMBER:
            switch (i) {
            case 3:
                state->mScale.x = state->mScale.y = (f32)lua_tonumber(L, -1);
                break;
            case 4:
                state->mAngle = (f32)lua_tonumber(L, -1);
                break;
            case 5:
                state->colour.rgba.a = (u8)lua_tonumber(L, -1);
                break;
            case 6:
                state->zDepth = (int)lua_tonumber(L, -1);
                break;
            }
            break;
        case LUA_TSTRING:
            switch (i) {
            case 2:
                guiReadNamedVector2(L, &state->position.x);
                break;
            case 3:
                guiReadNamedVector2(L, &state->mScale.x);
                break;
            case 4:
                state->mAngle = (f32)guiReadNamedNumber(L);
                break;
            case 5:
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
                guiReadVector2Table(L, &state->mScale.x, -1);
                break;
            case 5:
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
                guiCallVector2Strict(L, &state->mScale.x);
                break;
            case 4:
                state->mAngle = (f32)guiCallNumber(L);
                break;
            case 5:
                guiCallColour(L, &state->colour.rgba.r);
                break;
            }
            break;
        case LUA_TBOOLEAN:
        case LUA_TLIGHTUSERDATA:
        case LUA_TUSERDATA:
        case LUA_TTHREAD:
            break;
        }
        lua_settop(L, -2);
        i++;
    }
}

// the state laid on the sprite as the widget does (slot 26), without the widget's offset and bounds
void cFrontendSprite::draw(sGUISpriteState* state) {
    state->mpSprite->setPos(state->position);
    layState(state);
    state->mpSprite->draw(1, 1, 0);
}

static inline void turn(sVec2& v, f32 degrees) {
    f32 y;
    f32 x = v.x;
    y = v.y;
    f32 radians = 0.017453292f * degrees;
    f32 s = (f32)sin(radians);
    f32 c = (f32)cos(radians);
    v.x = x * c + y * s;
    v.y = y * c - x * s;
}

void cFrontendSprite::render(lua_State* L) {
    sGUISpriteState state;
    state.zDepth = 31;
    if (guiHasStateField(L, GUISTATE_IS_ACTIVE) && !guiGetStateBool(L, GUISTATE_IS_ACTIVE)) {
        return;
    }
    state.mpSprite = (cSprite*)guiGetStateObject(L, GUISTATE_OBJECT_PTR);
    if (state.mpSprite) {
        if (mAngle != 0.0f) {
            state.mAngle = mAngle;
            mAngle = 0.0f;
        }
        guiSpriteObjectReadStateElements(this, L, &state);
        if (state.mAngle != 0.0f) {
            turn(state.position, state.mAngle);
        }
        layObjectStateBLow(*this, state);
        state.mAngle += mAngle;
        draw(&state);
    }
}

// the state's object is released
void cFrontendSprite::close(lua_State* L) {
    if (guiGetStateObject(L, GUISTATE_OBJECT_PTR)) {
        guiSetStateObject(L, GUISTATE_OBJECT_PTR, 0);
    }
}

void cFrontendSprite::update() {}

// ---- reflection statics and the property table ----
REFLECT_STATICS(cGUISpriteWidget, cGUIWidget, cGUISpriteWidget::create,
                cTypeLink("cGUIMetaVector") | cTypeLink("cGUIMetaNumber") | cTypeLink("cGUIMetaColour"))

// The registrar comes before the statics of its constructor.
REFLECT_REGISTRAR(cGUISpriteWidgetRegistrar, sGUISpriteWidgetProperties)

inline cGUISpriteWidgetRegistrar::cGUISpriteWidgetRegistrar() {
    static cPropertyGroup sItems(cFxString("GUI_Widget"), cFxStringBuf("GUIWidget properties"),
                                 &cGUISpriteWidget::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUISpriteWidget, "cSprite", mpSprite, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUISpriteWidget, "cGUIMetaScale", mpScale, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUISpriteWidget, "cGUIMetaNumber", mpAngle, 1, 4);
    static cPropertyGroupEnd sItemsEnd;
}
