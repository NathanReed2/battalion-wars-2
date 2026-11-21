// The text box widget (cGUITextBoxWidget: reflection, constructor, drawing, static initialiser) and the scripted text
// the frontend draws (cFrontendTextBox).
#include "game/cGUITextBoxWidget.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cFrontendTextBox.h"
#include "game/sGUITextState.h"
#include "game/GUIStateOps.h"
#include "game/GUIScript.h"
#include "game/cGUIMetaString.h"
#include "game/cGUIMetaVector.h"
#include "game/cGUIMetaNumber.h"
#include "game/cFontTable.h"
#include "game/net/sFont.h"
#include "game/scene_renderer_calls.h"
#include "game/cEnumPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cEnumDescriptor.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cFont.h"
#include "game/engineConstants.h"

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
extern u8 gWideScreen;                             // wide screen: 4:3 layouts are squeezed to 0.75

// cGUITextBoxWidget: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUITextBoxWidget)
REFLECT_REGISTER_PROPERTY(cGUITextBoxWidget)
REFLECT_SUPER_PROPERTIES(cGUITextBoxWidget)
REFLECT_SAVE(cGUITextBoxWidget)

REFLECT_FACTORY(cGUITextBoxWidget)

// cGUITextBoxWidget: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUITextBoxWidget, cGUIWidget)
REFLECT_RESOLVE(cGUITextBoxWidget, cGUIWidget)
REFLECT_GET_CLASS(cGUITextBoxWidget)
REFLECT_PROPERTIES(cGUITextBoxWidget, cGUIWidget)

cGUITextBoxWidget::cGUITextBoxWidget()
    : mpText(0), mpSize(0), mpFont(0), mpKerning(0), mpLeading(0), meStyle(0) {}

sGUITextState::sGUITextState() : mText("") {
    mSize.y = 0.0f;
    mSize.x = 0.0f;
    mpFont = gFontTable.mpFonts[0];
    mJustify = 0;
}

extern "C" void* guiTextBoxGetFontByNumber(cGUITextBoxWidget* widget, lua_State* L) {
    switch ((u32)widget->mpFont->getValue(L)) {
    case 1:
        return gFontTable.mpFonts[1];
    case 2:
        return gFontTable.mpFonts[2];
    case 4:
        return gFontTable.mpFonts[4];
    case 3:
        return gFontTable.mpFonts[3];
    case 0:
    default:
        return gFontTable.mpFonts[0];
    }
}

// eGUIJustification to the justification textDrawInBox takes
extern "C" int guiTextBoxGetJustificationByNumber(cGUITextBoxWidget* widget, int style) {
    switch (style) {
    case 1:
        return 1;
    case 2:
        return 2;
    case 3:
        return 3;
    case 4:
        return 4;
    case 0:
    default:
        return 0;
    }
}

extern "C" void guiTextBoxWidgetEvaluateState(cGUITextBoxWidget* widget, lua_State* L, sGUITextState* state) {
    widget->evaluateState(L, state);
    if (widget->mpText) {
        state->mText = widget->mpText->getValue(L);
    }
    if (widget->mpFont) {
        state->mpFont = guiTextBoxGetFontByNumber(widget, L);
    }
    if (widget->mpSize) {
        sVectorXZ size = widget->mpSize->getValue(L);
        state->mSize.x = size.x;
        state->mSize.y = size.z;
    }
    state->mJustify = guiTextBoxGetJustificationByNumber(widget, widget->meStyle);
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

extern "C" void guiTextBoxDrawText(cGUITextBoxWidget* widget, sGUITextState* state) {
    sVec2 from = state->position;
    sVec2 to = state->position + state->mSize;
    cFxStringBuf text = (int)widget->mText.length() > 0 ? widget->mText : state->mText;
    u16 layer = state->zDepth * ((u16)gDrawLayerCount >> 5);
    textDrawInBox(state->mpFont, (const wchar_t*)(text.mpRep ? text.mpRep->chars() : fxEmptyString16()), &from, &to, &kVec2Zero, &state->colour.rgba.r, layer,
                state->mJustify);
    from.x = squeezeX(from.x);
    to.x = squeezeX(to.x);
    widget->mBounds.min = from;
    widget->mBounds.max = to;
    widget->mBounds.mEnabled = 1;
}

void cGUITextBoxWidget::onRender(void* context) {
    sGUITextState state;
    cGUIWidget::onRender(context);
    guiTextBoxWidgetEvaluateState(this, (lua_State*)context, &state);
    const u16* text = state.mText.chars();
    if (text && text[0]) {
        layOwnState(this, state);
        if (state.visible) {
            f32 kerning;
            f32 leading;
            if (mpKerning) {
                kerning = ((sFont*)state.mpFont)->mKernFactor;
                ((sFont*)state.mpFont)->mKernFactor = mpKerning->getValue((lua_State*)context);
            }
            if (mpLeading) {
                leading = ((sFont*)state.mpFont)->mScale;
                ((sFont*)state.mpFont)->mScale = mpLeading->getValue((lua_State*)context);
            }
            guiTextBoxDrawText(this, &state);
            if (mpKerning) {
                ((sFont*)state.mpFont)->mKernFactor = kerning;
            }
            if (mpLeading) {
                ((sFont*)state.mpFont)->mScale = leading;
            }
        }
    }
}

cFrontendTextBox::cFrontendTextBox() {}

cFrontendTextBox::~cFrontendTextBox() {}

// The font a number selects in a state (a missing font is the first)
static inline void selectFont(sGUITextState* state, u16 index) {
    state->mpFont = gFontTable.mpFonts[index];
    if (!state->mpFont) {
        state->mpFont = gFontTable.mpFonts[0];
    }
}

extern "C" void guiTextObjectReadStateElements(cFrontendTextBox* object, lua_State* L, sGUITextState* state) {
    bool done = false;
    int i = 1;
    while (!done) {
        lua_rawgeti(L, -1, i);
        switch (lua_type(L, -1)) {
        case LUA_TNIL:
            done = true;
            break;
        case LUA_TNUMBER:
            switch (i) {
            case 1:
                state->mText = guiGetText((u32)lua_tonumber(L, -1));
                break;
            case 4:
                state->colour.rgba.a = (u8)lua_tonumber(L, -1);
                break;
            case 5:
                selectFont(state, (u16)(int)lua_tonumber(L, -1));
                break;
            case 6:
                state->mJustify = (int)lua_tonumber(L, -1);
                break;
            }
            break;
        case LUA_TSTRING:
            switch (i) {
            case 1:
                state->mText = cFxStringBuf(lua_tostring(L, -1));
                break;
            case 2:
                guiReadNamedVector2(L, &state->position.x);
                break;
            case 3:
                guiReadNamedVector2(L, &state->mSize.x);
                break;
            case 4:
                guiReadNamedColour(L, &state->colour.rgba.r);
                break;
            case 5:
                selectFont(state, (u16)(int)guiReadNamedNumber(L));
                break;
            case 6:
                state->mJustify = (int)guiReadNamedNumber(L);
                break;
            }
            break;
        case LUA_TTABLE:
            switch (i) {
            case 1:
                guiReadTextList(L, &state->mText, -1);
                break;
            case 2:
                guiReadVector2Table(L, &state->position.x, -1);
                break;
            case 3:
                guiReadVector2Table(L, &state->mSize.x, -1);
                break;
            case 4:
                guiReadColourTable(L, &state->colour.rgba.r, -1);
                break;
            }
            break;
        case LUA_TFUNCTION:
            lua_pushnumber(L, 0.0);
            switch (i) {
            case 1:
                guiCallText(L, &state->mText);
                break;
            case 2:
                guiCallVector2Strict(L, &state->position.x);
                break;
            case 3:
                guiCallVector2Strict(L, &state->mSize.x);
                break;
            case 4:
                guiCallColour(L, &state->colour.rgba.r);
                break;
            case 5:
                selectFont(state, (u16)(int)guiCallNumber(L));
                break;
            case 6:
                state->mJustify = (int)guiCallNumber(L);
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

extern "C" void guiTextObjectDrawState(cFrontendTextBox* object, sGUITextState* state) {
    sVec2 from = state->position;
    sVec2 to = state->position + state->mSize;
    u16 layer = state->zDepth * ((u16)gDrawLayerCount >> 5);
    textDrawInBox(state->mpFont, (const wchar_t*)state->mText.chars(), &from, &to, &kVec2Zero,
                &state->colour.rgba.r, layer, state->mJustify);
}

void cFrontendTextBox::render(lua_State* L) {
    sGUITextState state;
    if (guiHasStateField(L, GUISTATE_IS_ACTIVE) && !guiGetStateBool(L, GUISTATE_IS_ACTIVE)) {
        return;
    }
    guiTextObjectReadStateElements(this, L, &state);
    if (state.mText.chars()) {
        layObjectStateBLow(*this, state);
        guiTextObjectDrawState(this, &state);
    }
}

void cFrontendTextBox::close(lua_State*) {}
void cFrontendTextBox::update() {}
void cFrontendTextBox::open(lua_State*) {}

void cGUITextBoxWidget::setText(const cFxStringBuf* text) {
    mText = *text;
}

cGUITextBoxWidget::~cGUITextBoxWidget() {}

// ---- reflection statics and the property table ----
#define JUSTIFICATION(name, value) cEnumValue(name, value)

// The text's justification, the meStyle property
static cEnumDescriptor sJustification("eGUIJustification",
    JUSTIFICATION("eGUIJustification_Left", 0) | JUSTIFICATION("eGUIJustification_Centre", 1)
    | JUSTIFICATION("eGUIJustification_Right", 2) | JUSTIFICATION("eGUIJustification_Full1", 3)
    | JUSTIFICATION("eGUIJustification_Full2", 4));

REFLECT_STATICS(cGUITextBoxWidget, cGUIWidget, cGUITextBoxWidget::create,
                cTypeLink("cGUIMetaVector") | cTypeLink("cGUIMetaColour") | cTypeLink("cGUIMetaNumber")
                | cTypeLink("cGUIMetaString"))

// The registrar comes before the statics of its constructor.
REFLECT_REGISTRAR(cGUITextBoxWidgetRegistrar, sGUITextBoxWidgetProperties)

inline cGUITextBoxWidgetRegistrar::cGUITextBoxWidgetRegistrar() {
    static cPropertyGroup sItems(cFxString("GUI_Widget"), cFxStringBuf("GUIWidget properties"),
                                 &cGUITextBoxWidget::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUITextBoxWidget, "cGUIMetaString", mpText, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUITextBoxWidget, "cGUIMetaVector", mpSize, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUITextBoxWidget, "cGUIMetaNumber", mpFont, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUITextBoxWidget, "cGUIMetaNumber", mpKerning, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUITextBoxWidget, "cGUIMetaNumber", mpLeading, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cGUITextBoxWidget, "eGUIJustification", meStyle, 1, 4);
    static cPropertyGroupEnd sItemsEnd;
}
