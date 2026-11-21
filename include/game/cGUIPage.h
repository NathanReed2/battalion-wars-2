// Reflected class. A front-end screen: up to 30 widgets sorted by
// drawing plane, eight slots for widgets started by the script and one that runs on its own.
#ifndef GAME_CGUIPAGE_H
#define GAME_CGUIPAGE_H

#include "game/cGUIWidget.h"
#include "game/net/cGUIWidgetSlot.h"
#include "game/cGUIPageCursor.h"
#include "game/cGUIPageFade.h"

class cGUIWidget;
struct lua_State;

class cInitialisationScriptEntity;
class cTypeList;
struct cObjectCreateArgs;

class cGUIPage : public cGUIWidget {
public:
    REFLECT_DECLARE(cGUIPage)
    REFLECT_DECLARE_SUPER(cGUIPage)
    cGUIPage();
    virtual ~cGUIPage();
    virtual void onLevelLoaded();                          // a page with a script goes on the page stack
    virtual void onOpen(void*);
    virtual void onUpdate(void*);                     // sorts the widgets by plane and runs them
    virtual void onRender(void*);
    virtual void onClose(void*);
    virtual void renderOffscreen(void*);

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);      // same code, not referenced
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

  cInitialisationScriptEntity* mpScript;    // property "mpScript"
  cGUIWidget* mWidgetArray[30];        // property mWidgetArray
  cGUIWidgetSlot mSlots[8];              // guiPageHoldWidgetInFreeSlot puts a widget into the first free one
  cGUIWidgetSlot mHeld;                 // guiPageHoldWidgetInHeldSlot: the ninth slot
  u8 pad_144[0x78];                   // not touched by the constructor or the slots
  cGUIPageCursor mA;
  cGUIPageFade mB;
};

extern "C" {
void guiPageHoldWidgetInFreeSlot(cGUIPage* page, lua_State* L, cGUIWidget* widget);  // puts the widget in the first free of the page's eight slots
void guiPageHoldWidgetInHeldSlot(cGUIPage* page, lua_State* L, cGUIWidget* widget);  // puts it in the page's ninth slot, which runs on its own
void guiPageReleaseWidget(cGUIPage* page, lua_State* L, cGUIWidget* widget);  // takes the widget out of its slot (the ninth first)
}

#endif
