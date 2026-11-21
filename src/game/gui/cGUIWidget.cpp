// The GUI widget base classes cGUIWidget, cGUIAdvancedWidget and cGUICustomWidget: reflection, event forwarding, the
// widget's state evaluation, the advanced widget's slots 17-22, and the static initialiser with the property tables.
#include "game/cGUIWidget.h"
#include "game/cGUIAdvancedWidget.h"
#include "game/cGUICustomWidget.h"
#include "game/cGUIMetaVector.h"
#include "game/cGUIMetaColour.h"
#include "game/cGUIMetaBool.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/kuju_ps.h"
#include "game/GUIStateOps.h"
#include "game/cEnumDescriptor.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cEnumPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/scalar_ops.h"
#include "game/cPlayerAim.h"

// The event handler's entry points: each posts one event kind to the handler.
extern "C" {
void guiEventHandlerFireEvent1(cGUIEventHandler* handler, void* context);     // event 1
void guiEventHandlerFireEvent3(cGUIEventHandler* handler, void* context);     // event 3
void guiEventHandlerFireEvent4(cGUIEventHandler* handler, void* context);     // event 4
void guiEventHandlerFireEvent2(cGUIEventHandler* handler, void* context);     // event 2
int guiEventHandlerPointerEvents(cGUIEventHandler* handler, void* context, cGUIWidget* widget);
}

// cGUIWidget: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIWidget)
REFLECT_REGISTER_PROPERTY(cGUIWidget)
REFLECT_SUPER_PROPERTIES(cGUIWidget)
REFLECT_SAVE(cGUIWidget)

// cGUIWidget: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIWidget, cEntity)
REFLECT_RESOLVE(cGUIWidget, cEntity)
REFLECT_GET_CLASS(cGUIWidget)
REFLECT_PROPERTIES(cGUIWidget, cEntity)

int cGUIWidget::getPool() {
    return 0;
}

void cGUIWidget::endCreate() {
}

void cGUIWidget::onOpen(void* context) {
    mFlag1 = 0;
    if (mpEventHandler) {
        guiEventHandlerFireEvent1(mpEventHandler, context);
    }
}

void cGUIWidget::onUpdate(void* context) {
    if (mpEventHandler) {
        guiEventHandlerFireEvent3(mpEventHandler, context);
    }
}

int cGUIWidget::handlePointer(void* context) {
    if (mpEventHandler) {
        if (!mState.disabled) {
            mFlag0 = guiUpdateBoundsHit(&mBounds);
        }
        return guiEventHandlerPointerEvents(mpEventHandler, context, this);
    }
    return 0;
}

void cGUIWidget::onRender(void* context) {
    mBounds.mEnabled = 0;
    if (mpEventHandler) {
        guiEventHandlerFireEvent4(mpEventHandler, context);
    }
}

void cGUIWidget::onClose(void* context) {
    if (mpEventHandler) {
        guiEventHandlerFireEvent2(mpEventHandler, context);
    }
}

void cGUIWidget::evaluateState(lua_State* L, sGUIState* out) {
    if (mpPos) {
        sVectorXZ position = mpPos->getValue(L);
        out->position.x = position.x;
        out->position.y = position.z;
    }
    if (mpColour) {
        out->colour.rgba = mpColour->getValue(L).rgba;
    }
    if (mpActive) {
        out->visible = mpActive->getValue(L);
    }
    out->zDepth = meZDepth;
}

// cGUIAdvancedWidget: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIAdvancedWidget)
REFLECT_REGISTER_PROPERTY(cGUIAdvancedWidget)
REFLECT_SUPER_PROPERTIES(cGUIAdvancedWidget)
REFLECT_SAVE(cGUIAdvancedWidget)

// cGUIAdvancedWidget: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIAdvancedWidget, cGUIWidget)
REFLECT_RESOLVE(cGUIAdvancedWidget, cGUIWidget)
REFLECT_GET_CLASS(cGUIAdvancedWidget)
REFLECT_PROPERTIES(cGUIAdvancedWidget, cGUIWidget)

static inline f32 minOf(f32 a, f32 b) {
    return a <= b ? a : b;
}

static inline f32 maxOf(f32 a, f32 b) {
    return a >= b ? a : b;
}

void cGUIAdvancedWidget::onOpen(void* context) {
    cGUIWidget::onOpen(context);
    for (u32 i = 0; i < mChildCount; i++) {
        if (mpChildren[i]) {
            mpChildren[i]->onOpen(context);
        }
    }
}

void cGUIAdvancedWidget::onUpdate(void* context) {
    cGUIWidget::onUpdate(context);
    sGUIState state;
    evaluateState((lua_State*)context, &state);         // the page's lua_State is the context
    layOwnState(this, state);
    if (state.visible) {
        for (int i = mChildCount; --i >= 0;) {
            if (mpChildren[i]) {
                mpChildren[i]->mState = state;
                mpChildren[i]->onUpdate(context);
            }
        }
    }
}

int cGUIAdvancedWidget::handlePointer(void* context) {
    int result = 0;
    for (int i = mChildCount; --i >= 0;) {
        if (mpChildren[i]) {
            if (mpChildren[i]->handlePointer(context)) {
                result = 1;
            }
        }
    }
    if (cGUIWidget::handlePointer(context)) {
        result = 1;
    }
    return result;
}

// a float select on a test value (fsel): a where the test is not negative, else b
static inline f32 selectByTest(f32 test, f32 a, f32 b) {
    return test >= 0.0f ? a : b;
}

// grows bounds to hold other's
static inline void growBounds(sGUIBounds& bounds, const sGUIBounds& other) {
    bounds.min.x = selectByTest(other.min.x - bounds.min.x, bounds.min.x, other.min.x);
    bounds.min.y = selectByTest(other.min.y - bounds.min.y, bounds.min.y, other.min.y);
    bounds.max.x = selectByTest(bounds.max.x - other.max.x, bounds.max.x, other.max.x);
    bounds.max.y = selectByTest(bounds.max.y - other.max.y, bounds.max.y, other.max.y);
}

// the bounds of the widget grow to hold its children's
void cGUIAdvancedWidget::onRender(void* context) {
    cGUIWidget::onRender(context);
    sGUIState state;
    evaluateState((lua_State*)context, &state);
    layOwnState(this, state);
    if (state.visible) {
        bool first = true;
        for (u32 i = 0; i < mChildCount; i++) {
            if (mpChildren[i]) {
                mpChildren[i]->mState = state;
                mpChildren[i]->onRender(context);
                if (first) {
                    first = false;
                    mBounds = mpChildren[i]->mBounds;
                } else {
                    growBounds(mBounds, mpChildren[i]->mBounds);
                }
            }
        }
    }
}

void cGUIAdvancedWidget::renderOffscreen(void* context) {
    sGUIState state;
    evaluateState((lua_State*)context, &state);
    layOwnState(this, state);
    if (state.visible) {
        for (u32 i = 0; i < mChildCount; i++) {
            if (mpChildren[i]) {
                mpChildren[i]->mState = state;
                mpChildren[i]->renderOffscreen(context);
            }
        }
    }
}

void cGUIAdvancedWidget::onClose(void* context) {
    cGUIWidget::onClose(context);
    for (u32 i = 0; i < mChildCount; i++) {
        if (mpChildren[i]) {
            mpChildren[i]->onClose(context);
        }
    }
}

void cGUIAdvancedWidget::onPropertyChanged(const cFxString& name, int index) {
    if (cReflectionManager::get().mFlag) {
        setChildrenParent();
    }
}

void cGUIAdvancedWidget::onLevelLoaded() {
    setChildrenParent();
}

void cGUIAdvancedWidget::setChildrenParent() {
    int i = mChildCount;
    while (--i >= 0) {
        cGUIWidget* child = mpChildren[i];
        if (child) {
            child->mpParent = this;
        }
    }
}

// cGUICustomWidget: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUICustomWidget)
REFLECT_REGISTER_PROPERTY(cGUICustomWidget)
REFLECT_SUPER_PROPERTIES(cGUICustomWidget)
REFLECT_SAVE(cGUICustomWidget)

REFLECT_FACTORY(cGUICustomWidget)

// cGUICustomWidget: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUICustomWidget, cGUIAdvancedWidget)
REFLECT_RESOLVE(cGUICustomWidget, cGUIAdvancedWidget)
REFLECT_GET_CLASS(cGUICustomWidget)
REFLECT_PROPERTIES(cGUICustomWidget, cGUIAdvancedWidget)

// cGUICustomWidget's constructor, with the widget's and the advanced widget's inlined
cGUICustomWidget::cGUICustomWidget() {
    mChildCount = 8;
    for (u32 i = 0; i < mChildCount; i++) {
        mWidgetArray[i] = 0;
    }
    mpChildren = mWidgetArray;
}

// ---- reflection statics and property tables ----

#define Z_PLANE(name, value) cEnumValue(name, value)
#define DESCRIPTION(text) cFxStringBuf(text)

// The widget's meZDepth: the 32 drawing planes of the GUI
static cEnumDescriptor sZPlane("eGUIZPlane",
    Z_PLANE("eGUIZPlane_00", 0) | Z_PLANE("eGUIZPlane_01", 1) | Z_PLANE("eGUIZPlane_02", 2)
    | Z_PLANE("eGUIZPlane_03", 3) | Z_PLANE("eGUIZPlane_04", 4) | Z_PLANE("eGUIZPlane_05", 5)
    | Z_PLANE("eGUIZPlane_06", 6) | Z_PLANE("eGUIZPlane_07", 7) | Z_PLANE("eGUIZPlane_08", 8)
    | Z_PLANE("eGUIZPlane_09", 9) | Z_PLANE("eGUIZPlane_10", 10) | Z_PLANE("eGUIZPlane_11", 11)
    | Z_PLANE("eGUIZPlane_12", 12) | Z_PLANE("eGUIZPlane_13", 13) | Z_PLANE("eGUIZPlane_14", 14)
    | Z_PLANE("eGUIZPlane_15", 15) | Z_PLANE("eGUIZPlane_16", 16) | Z_PLANE("eGUIZPlane_17", 17)
    | Z_PLANE("eGUIZPlane_18", 18) | Z_PLANE("eGUIZPlane_19", 19) | Z_PLANE("eGUIZPlane_20", 20)
    | Z_PLANE("eGUIZPlane_21", 21) | Z_PLANE("eGUIZPlane_22", 22) | Z_PLANE("eGUIZPlane_23", 23)
    | Z_PLANE("eGUIZPlane_24", 24) | Z_PLANE("eGUIZPlane_25", 25) | Z_PLANE("eGUIZPlane_26", 26)
    | Z_PLANE("eGUIZPlane_27", 27) | Z_PLANE("eGUIZPlane_28", 28) | Z_PLANE("eGUIZPlane_29", 29)
    | Z_PLANE("eGUIZPlane_30", 30) | Z_PLANE("eGUIZPlane_31", 31));

// Abstract classes: no factory
REFLECT_STATICS(cGUIWidget, cEntity, 0, cTypeLink(0))

// The registrars come before the statics of their constructors, so the constructors are defined after them.
// Nothing reads the objects.
REFLECT_REGISTRAR(cGUIWidgetRegistrar, sGUIWidgetProperties)

inline cGUIWidgetRegistrar::cGUIWidgetRegistrar() {
    static cPropertyGroup sDefaults(cFxString("GUI_WidgetDefaults"), DESCRIPTION("GUIWidget properties"),
                                    &cGUIWidget::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIWidget, "cGUIMetaVector", mpPos, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIWidget, "cGUIMetaColour", mpColour, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cGUIWidget, "eGUIZPlane", meZDepth, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIWidget, "cGUIMetaBool", mpActive, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIWidget, "cGUIEventHandler", mpEventHandler, 1, 4);
    static cPropertyGroupEnd sDefaultsEnd;
}

REFLECT_STATICS(cGUIAdvancedWidget, cGUIWidget, 0, cTypeLink(0))

REFLECT_STATICS(cGUICustomWidget, cGUIAdvancedWidget, cGUICustomWidget::create, cTypeLink("cGUIWidget"))

REFLECT_REGISTRAR(cGUICustomWidgetRegistrar, sGUICustomWidgetProperties)

inline cGUICustomWidgetRegistrar::cGUICustomWidgetRegistrar() {
    static cPropertyGroup sList(cFxString("GUI_Widget_List"), DESCRIPTION("GUICustomWidget array"),
                                &cGUICustomWidget::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUICustomWidget, "cGUIWidget", mWidgetArray, 8, 4);
    static cPropertyGroupEnd sListEnd;
}
