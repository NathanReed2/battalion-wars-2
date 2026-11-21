// The GUI events and their handler: reflection of cGUIEvent and cGUIEventHandler, an event's Lua call and the
// handler's dispatch of the widget events (pointer, pad keys).
#include "game/cGUIEvent.h"
#include "game/cGUIEventHandler.h"
#include "game/cGUIMetaNumber.h"
#include "game/cGUIWidget.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/lua_api.h"
#include "game/cWaterVehicleSounds.h"
#include "game/cEnumDescriptor.h"
#include "game/cEnumValue.h"
#include "game/cEnumPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cFxString8PropertyDef.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cFxStringBuf.h"
#include "game/cGUISoundWidget.h"

extern int sLabelTables[2];                             // (cGUIMetaTypes): the label's table, then the globals

#include "game/cFrontendPageStack.h"
#include "game/cGUIControllerBlip.h"

// cGUIWidget's flag word as the handler reads it: the hit test, the pointer over the widget and a two-frame count
// after the pointer came over it
struct sWidgetEventFlags {
    u32 mHit : 1;
    u32 mOver : 1;
    u32 mCount : 2;
    u32 mRest : 28;
};

static inline sWidgetEventFlags& eventFlags(cGUIWidget* widget) {
    return *reinterpret_cast<sWidgetEventFlags*>(reinterpret_cast<u8*>(widget) + 0x58);
}

// cGUIEvent: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIEvent)
REFLECT_REGISTER_PROPERTY(cGUIEvent)
REFLECT_SUPER_PROPERTIES(cGUIEvent)
REFLECT_SAVE(cGUIEvent)

REFLECT_FACTORY(cGUIEvent)

// cGUIEvent: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIEvent, cGUIMetaDataType)
REFLECT_RESOLVE(cGUIEvent, cGUIMetaDataType)
REFLECT_GET_CLASS(cGUIEvent)
REFLECT_PROPERTIES(cGUIEvent, cGUIMetaDataType)

// cGUIEventHandler: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIEventHandler)
REFLECT_REGISTER_PROPERTY(cGUIEventHandler)
REFLECT_SUPER_PROPERTIES(cGUIEventHandler)
REFLECT_SAVE(cGUIEventHandler)

REFLECT_FACTORY(cGUIEventHandler)

// cGUIEventHandler: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIEventHandler, cEntity)
REFLECT_RESOLVE(cGUIEventHandler, cEntity)
REFLECT_GET_CLASS(cGUIEventHandler)
REFLECT_PROPERTIES(cGUIEventHandler, cEntity)

cGUIEvent::cGUIEvent() : meEvent(0), mpSoundBase(0), mcString("") {
    mpWidget = 0;
    meBlip = 1;
    mpParameter[0] = 0;
    mpParameter[1] = 0;
}

// non-zero when the string differs from the characters (stringCompareThreeWay's less and greater are 1)
static inline int differs(const cFxString8& a, const char* b) {
    return stringCompareThreeWay(a.chars(), b, 1, 1, 0, a.length(), -1);
}

// the sound, the Lua function, then the widget's handler (a click, event 3, first runs the pointer
// state of the widget's handler)
void cGUIEvent::fire(lua_State* L) const {
    cSoundBase* sound = mpSoundBase;
    if (sound) {
        sVector4 position(0.0f, 0.0f, 0.0f, 0.0f);
        soundPlay(sound, 'GUI0', 0, &position, 0, 0, 0, 0);
    }
    if (differs(mcString, "")) {
        run(L);
    }
    if (mpWidget) {
        if (meEvent == 3) {
            guiEventHandlerPointerEvents(mpWidget->mpEventHandler, L, 0);
        }
        mpWidget->mpEventHandler->fire(L, meEvent);
    }
}

void cGUIEvent::run(lua_State* L) const {
    if (findFunction(L)) {
        callFunction(L);
        lua_pop(L, 1);
    }
}

// the function under mcString in the label's table or the globals
bool cGUIEvent::findFunction(lua_State* L) const {
    const char* name = mcString.chars();
    if (name && *name) {
        for (int i = 0; i < 2; i++) {
            lua_pushstring(L, name);
            lua_gettable(L, sLabelTables[i]);
            if (lua_type(L, -1) == LUA_TFUNCTION) {
                return true;
            }
            lua_pop(L, 1);
        }
    }
    return false;
}

void cGUIEvent::callFunction(lua_State* L) const {
    lua_pushvalue(L, -1);
    int count = 0;
    for (int i = 0; i < 2; i++) {
        if (mpParameter[i]) {
            lua_pushnumber(L, mpParameter[i]->getValue(L));
            count++;
        }
    }
    lua_call(L, count, 0);
}

int cGUIEventHandler::getPool() {
    return 0;
}

void cGUIEventHandler::endCreate() {
}

cGUIEventHandler::cGUIEventHandler() {
    for (int i = 0; i < 8; i++) {
        mpEventArray[i] = 0;
    }
}

extern "C" {

// event 1
void guiEventHandlerFireEvent1(cGUIEventHandler* handler, lua_State* L) {
    handler->fire(L, 1);
}

// event 3
void guiEventHandlerFireEvent3(cGUIEventHandler* handler, lua_State* L) {
    handler->fire(L, 3);
}

}

// the widget's parent hears of the event and its handler gets event 0x1D
void cGUIEventHandler::fireParent(lua_State* L, cGUIWidget* widget, int event) {
    if (widget && widget->mpParent) {
        widget->mpParent->onChildEvent(L, widget, event);
        if (widget->mpParent->mpEventHandler) {
            widget->mpParent->mpEventHandler->fire(L, 0x1D);
        }
    }
}

int cGUIEventHandler::keyEvent(int key) {
    switch (key) {
    case 1:
        return 7;
    case 0x10000001:
        return 8;
    case 0x20000001:
        return 9;
    case 2:
        return 0xA;
    case 0x13:
        return 0xB;
    case 3:
        return 0xC;
    case 0x10000003:
        return 0xD;
    case 0x20000003:
        return 0xE;
    case 5:
        return 0x10;
    case 0x10000005:
        return 0x11;
    case 0x20000005:
        return 0x12;
    case 4:
        return 0xF;
    case 6:
        return 0x13;
    case 7:
        return 0x14;
    case 8:
        return 0x15;
    case 9:
        return 0x16;
    case 0xA:
        return 0x17;
    case 0x1000000A:
        return 0x18;
    case 0x2000000A:
        return 0x19;
    case 0xB:
        return 0x1A;
    case 0x1000000B:
        return 0x1B;
    case 0x2000000B:
        return 0x1C;
    }
    return 0;
}

// the pointer's events of a widget: over (7, with the page's blip when the event asks for it) and, two
// frames later, event 5; off it event 6; while over, the event of this frame's pad key. Returns whether the pointer
// came over the widget now.
extern "C" int guiEventHandlerPointerEvents(cGUIEventHandler* handler, lua_State* L, cGUIWidget* widget) {
    int keyFired = 0;
    int entered = 0;
    if (widget->mState.disabled) {
        return 0;
    }
    if (!eventFlags(widget).mHit) {
        if (eventFlags(widget).mOver) {
            eventFlags(widget).mOver = 0;
            handler->fire(L, 6);
            handler->fireParent(L, widget, 6);
            guiSetCursorState(1);
        }
    } else {
        if (!eventFlags(widget).mOver) {
            for (int i = 0; i < 8; i++) {
                cGUIEvent* e = handler->mpEventArray[i];
                if (e && e->meEvent == 7) {
                    if (e->meBlip == 1 && gFrontendPageStack.mpBlip) {
                        gFrontendPageStack.mpBlip->mPending = 1;
                    }
                    break;
                }
            }
            entered = 1;
            eventFlags(widget).mOver = 1;
            eventFlags(widget).mCount = 2;
        }
        sWidgetEventFlags& flags = eventFlags(widget);
        if (flags.mCount != 0) {
            flags.mCount--;
            if (flags.mCount == 0) {
                handler->fire(L, 5);
                handler->fireParent(L, widget, 5);
                guiSetCursorState(2);
            }
        }
    }
    if (eventFlags(widget).mOver) {
        int event = handler->keyEvent(gFrontendPageStack.mAction);
        if (event) {
            keyFired = handler->fire(L, event);
            handler->fireParent(L, widget, event);
        }
    }
    if (keyFired) {
        gFrontendPageStack.mAction = 0;
    }
    return entered;
}

extern "C" {

// event 4
void guiEventHandlerFireEvent4(cGUIEventHandler* handler, lua_State* L) {
    handler->fire(L, 4);
}

// event 2
void guiEventHandlerFireEvent2(cGUIEventHandler* handler, lua_State* L) {
    handler->fire(L, 2);
}

}

int cGUIEventHandler::fire(lua_State* L, int event) {
    int fired = 0;
    for (int i = 0; i < 8; i++) {
        cGUIEvent* e = mpEventArray[i];
        if (e && e->meEvent == event) {
            e->fire(L);
            fired = 1;
        }
    }
    return fired;
}

cGUIEvent::~cGUIEvent() {
}

cGUIEventHandler::~cGUIEventHandler() {
}

// the static initialiser: the event kinds, then each class's name, type list, descriptor, groups and property definitions.
#define DESCRIPTION(text) cFxStringBuf(text)

// the event kinds (Start and Select are listed twice)
static cEnumDescriptor sGUIEventType("eGUIEvent",
    cEnumValue("eGUIEvent_None", 0) | cEnumValue("eGUIEvent_OnOpen", 1) | cEnumValue("eGUIEvent_OnClose", 2)
    | cEnumValue("eGUIEvent_OnUpdate", 3) | cEnumValue("eGUIEvent_OnRender", 4)
    | cEnumValue("eGUIEvent_OnSelect", 5) | cEnumValue("eGUIEvent_OnDeselect", 6)
    | cEnumValue("eGUIEvent_OnActivated", 7) | cEnumValue("eGUIEvent_OnActivateHeld", 8)
    | cEnumValue("eGUIEvent_OnActivateReleased", 9) | cEnumValue("eGUIEvent_OnCancel", 0xA)
    | cEnumValue("eGUIEvent_OnAB", 0xB) | cEnumValue("eGUIEvent_Start", 0xC)
    | cEnumValue("eGUIEvent_StartHeld", 0xD) | cEnumValue("eGUIEvent_StartReleased", 0xE)
    | cEnumValue("eGUIEvent_Start", 0xC) | cEnumValue("eGUIEvent_StartHeld", 0xD)
    | cEnumValue("eGUIEvent_StartReleased", 0xE) | cEnumValue("eGUIEvent_Home", 0xF)
    | cEnumValue("eGUIEvent_Select", 0x10) | cEnumValue("eGUIEvent_SelectHeld", 0x11)
    | cEnumValue("eGUIEvent_SelectReleased", 0x12) | cEnumValue("eGUIEvent_Select", 0x10)
    | cEnumValue("eGUIEvent_SelectHeld", 0x11) | cEnumValue("eGUIEvent_SelectReleased", 0x12)
    | cEnumValue("eGUIEvent_1", 0x13) | cEnumValue("eGUIEvent_2", 0x14) | cEnumValue("eGUIEvent_Left", 0x15)
    | cEnumValue("eGUIEvent_Right", 0x16) | cEnumValue("eGUIEvent_Up", 0x17)
    | cEnumValue("eGUIEvent_UpHeld", 0x18) | cEnumValue("eGUIEvent_UpReleased", 0x19)
    | cEnumValue("eGUIEvent_Down", 0x1A) | cEnumValue("eGUIEvent_DownHeld", 0x1B)
    | cEnumValue("eGUIEvent_DownReleased", 0x1C) | cEnumValue("eGUIEvent_OnChanged", 0x1D));

REFLECT_STATICS(cGUIEvent, cGUIMetaDataType, cGUIEvent::create, cTypeLink("cEntity"))

REFLECT_REGISTRAR(cGUIEventRegistrar, sGUIEventRegistrar)

inline cGUIEventRegistrar::cGUIEventRegistrar() {
    REFLECT_PROPERTY(cEnumPropertyDef, cGUIEvent, "eGUIEvent", meEvent, 1, sizeof(int));
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIEvent, "cSoundBase", mpSoundBase, 1, sizeof(cSoundBase*));
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIEvent, "cGUIMetaNumber", mpParameter, 2, sizeof(cGUIMetaNumber*));
    REFLECT_PROPERTY(cFxString8PropertyDef, cGUIEvent, "cFxString8", mcString, 1, sizeof(cFxString8));
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIEvent, "cGUIWidget", mpWidget, 1, sizeof(cGUIWidget*));
    REFLECT_PROPERTY(cEnumPropertyDef, cGUIEvent, "eBoolean", meBlip, 1, sizeof(int));
}

REFLECT_STATICS(cGUIEventHandler, cEntity, cGUIEventHandler::create,
                cTypeLink("cGUIScriptFunction") | cTypeLink("cGUIButtonFunction") | cTypeLink("cGUIMetaScale"))

REFLECT_REGISTRAR(cGUIEventHandlerRegistrar, sGUIEventHandlerRegistrar)

inline cGUIEventHandlerRegistrar::cGUIEventHandlerRegistrar() {
    static cPropertyGroup sEvents(cFxString("GUI_Event_Array"), DESCRIPTION("GUIEvent Array"), &cGUIEventHandler::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIEventHandler, "cGUIEvent", mpEventArray, 8, sizeof(cGUIEvent*));
    static cPropertyGroupEnd sEventsEnd;
}
