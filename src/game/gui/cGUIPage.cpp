// cGUIPage: a front-end screen that sorts its widgets by drawing plane and forwards the frame's events to them.
#include "game/cGUIPage.h"
#include "game/eGUIZPlane.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cObjectPropertyDef.h"
#include "game/cFrontendPageStack.h"
#include "game/net/netheap.h"
#include "game/script_lua_api.h"
#include "game/net/libc.h"
#include "game/texture_layer_calls.h"
#include "game/cGUISoundWidget.h"
#include "game/cTextureCopy.h"

// The page's sub-objects and the event handler (cGUISoundWidget, cGUIEventHandler).
extern "C" {
void guiEventHandlerFireEvent1(cGUIEventHandler* handler, void* context);
void guiEventHandlerFireEvent3(cGUIEventHandler* handler, void* context);
int guiEventHandlerPointerEvents(cGUIEventHandler* handler, void* context, cGUIWidget* widget);
void guiEventHandlerFireEvent4(cGUIEventHandler* handler, void* context);
void guiEventHandlerFireEvent2(cGUIEventHandler* handler, void* context);
}

int gGUIWidgetCounter[2] = {2, 0};                       // set to 2 by slot 17

// The widgets and slots in drawing order (slot 18 fills it, slots 19 and 21 walk it): 30 widgets and 8 slots at most
static cGUIWidget* sSorted[38];
static int sSortedCount;

// cGUIPage: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIPage)
REFLECT_REGISTER_PROPERTY(cGUIPage)
REFLECT_SUPER_PROPERTIES(cGUIPage)
REFLECT_SAVE(cGUIPage)

REFLECT_FACTORY(cGUIPage)

// cGUIPage: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIPage, cGUIWidget)
REFLECT_RESOLVE(cGUIPage, cGUIWidget)
REFLECT_GET_CLASS(cGUIPage)
REFLECT_PROPERTIES(cGUIPage, cGUIWidget)

int cGUIPage::getPool() {
    return 0;
}

void cGUIPage::endCreate() {
}

void cGUIPage::onLevelLoaded() {
    if (mpScript) {
        gFrontendPageStack.addPage(this);
    }
}

cGUIPage::cGUIPage() : mpScript(0) {
    for (int i = 0; i < 30; i++) {
        mWidgetArray[i] = 0;
    }
}

void cGUIPage::onOpen(void* context) {
    if (context) {
        guiOpenCursorSprites(&mA, (lua_State*)context);
        gGUIWidgetCounter[0] = 2;
        mFlag0 = 1;
        sVec2 min = {0.0f, 0.0f};
        sVec2 max = {640.0f, 480.0f};
        mBounds.min = min;
        mBounds.max = max;
        mBounds.mEnabled = 1;
        if (mpEventHandler) {
            guiEventHandlerFireEvent1(mpEventHandler, context);
        }
        for (int i = 0; i < 30; i++) {
            if (mWidgetArray[i]) {
                mWidgetArray[i]->onOpen(context);
            }
        }
    }
}

static inline int planeOf(cGUIWidget* widget) {
    return widget ? widget->meZDepth : 0;
}

// sorts the widgets and slots by plane (plane 31 last, the widget under the pointer on top), then runs them.
void cGUIPage::onUpdate(void* context) {
    if (context) {
        sGUIState state;
        evaluateState((lua_State*)context, &state);
        bool disabled = !mHeld.holds(0);
        state.disabled = disabled;
        int count[32];
        memset(count, 0, sizeof(count));
        sSortedCount = 0;
        memset(sSorted, 0, sizeof(sSorted));
        for (int i = 0; i < 30; i++) {
            cGUIWidget* widget = mWidgetArray[i];
            if (widget) {
                count[widget->meZDepth]++;
                widget->mState = state;
                widget->onUpdate(context);
            }
        }
        for (int i = 0; i < 8; i++) {
            mSlots[i].apply(state);
            cGUIWidget* widget = mSlots[i].mpWidget;
            if (widget) {
                count[planeOf(widget)]++;
            }
        }
        for (int plane = 0; plane < 32; plane++) {
            if (count[plane] > 0) {
                for (int i = 0; i < 30; i++) {
                    cGUIWidget* widget = mWidgetArray[i];
                    if (widget) {
                        eGUIZPlane depth = (eGUIZPlane)widget->meZDepth;
                        if (depth == plane) {
                            sSorted[sSortedCount++] = widget;
                        }
                    }
                }
                for (int i = 0; i < 8; i++) {
                    cGUIWidget* widget = mSlots[i].getWidget();
                    if (widget) {
                        eGUIZPlane depth = (eGUIZPlane)widget->meZDepth;
                        if (depth == plane) {
                            sSorted[sSortedCount++] = widget;
                        }
                    }
                }
            }
        }
        int top = sSortedCount - 1;
        for (int i = sSortedCount - 1; i >= 0; i--) {
            if (sSorted[i]->handlePointer(context) && sSorted[i]->meZDepth == eGUIZPlane_31) {
                top = i;
            }
        }
        if (top != sSortedCount - 1) {
            cGUIWidget* widget = sSorted[top];
            sSorted[top] = *(sSorted + sSortedCount - 1);
            *(sSorted + sSortedCount - 1) = widget;
        }
        if (mpEventHandler) {
            guiEventHandlerFireEvent3(mpEventHandler, context);
            if (!state.disabled) {
                guiEventHandlerPointerEvents(mpEventHandler, context, this);
            }
        }
        state.disabled = 0;
        mHeld.apply(state);
        mHeld.evaluate();
        guiUpdateCursorPointer(&mA, (lua_State*)context);
    }
}

void cGUIPage::renderOffscreen(void* context) {
    if (context) {
        sGUIState state;
        evaluateState((lua_State*)context, &state);
        if (state.visible) {
            for (int i = 0; i < sSortedCount; i++) {
                sSorted[i]->renderOffscreen(context);
            }
            mHeld.notify();
            gxSyncAndInvalidateTextures(1, 1);
        }
    }
}

void cGUIPage::onRender(void* context) {
    if (context) {
        sGUIState state;
        evaluateState((lua_State*)context, &state);
        if (state.visible) {
            bool disabled = !mHeld.holds(0);
            state.disabled = disabled;
            for (int i = 0; i < sSortedCount; i++) {
                sSorted[i]->mState = state;
                sSorted[i]->onRender(context);
            }
            state.disabled = 0;
            mHeld.update(state);
            if (mpEventHandler) {
                guiEventHandlerFireEvent4(mpEventHandler, context);
            }
            guiDrawCursorSprite(&mA, (lua_State*)context);
            guiDrawFadeColour(&mB, (lua_State*)context);
        }
    }
}

void cGUIPage::onClose(void* context) {
    if (context) {
        guiCloseCursorSprites(&mA, (lua_State*)context);
        for (int i = 0; i < 30; i++) {
            if (mWidgetArray[i]) {
                mWidgetArray[i]->onClose(context);
            }
        }
        for (int i = 0; i < 8; i++) {
            mSlots[i].release();
        }
        mHeld.release();
        if (mpEventHandler) {
            guiEventHandlerFireEvent2(mpEventHandler, context);
        }
        netLock();
        lua_setgcthreshold((lua_State*)context, 0);
        netUnlock();
    }
}

extern "C" void guiPageHoldWidgetInFreeSlot(cGUIPage* page, lua_State* L, cGUIWidget* widget) {
    if (widget) {
        for (int i = 0; i < 8; i++) {
            if (page->mSlots[i].holds(0)) {
                page->mSlots[i].assign(L, widget);
                break;
            }
        }
    }
}

extern "C" void guiPageHoldWidgetInHeldSlot(cGUIPage* page, lua_State* L, cGUIWidget* widget) {
    if (widget) {
        page->mHeld.assign(L, widget);
    }
}

extern "C" void guiPageReleaseWidget(cGUIPage* page, lua_State* L, cGUIWidget* widget) {
    if (page->mHeld.holds(widget)) {
        page->mHeld.release();
    } else {
        for (int i = 0; i < 8; i++) {
            if (page->mSlots[i].holds(widget)) {
                page->mSlots[i].release();
                break;
            }
        }
    }
}

cGUIPage::~cGUIPage() {
}

// ---- reflection statics and property tables ----
REFLECT_STATICS(cGUIPage, cGUIWidget, cGUIPage::create, cTypeLink("cGUIWidget") | cTypeLink("cInitialisationScriptEntity"))

REFLECT_REGISTRAR(cGUIPageRegistrar, sGUIPageProperties)

inline cGUIPageRegistrar::cGUIPageRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIPage, "cInitialisationScriptEntity", mpScript, 1, 4);
    static cPropertyGroup sList(cFxString("GUI_Widget_List"), cFxStringBuf("GUIWidget properties"), &cGUIPage::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIPage, "cGUIWidget", mWidgetArray, 30, 4);
    static cPropertyGroupEnd sListEnd;
}
