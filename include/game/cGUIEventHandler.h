// Reflected class. mpEventArray from the property registered in the
// unit's static initialiser.
#ifndef GAME_CGUIEVENTHANDLER_H
#define GAME_CGUIEVENTHANDLER_H

#include "game/cEntity.h"
#include "game/cObjectCreateArgs.h"

class cGUIEvent;
class cGUIWidget;
struct lua_State;

// The events of a widget: an event kind fires every event of that kind.
class cGUIEventHandler : public cEntity {
public:
    REFLECT_DECLARE(cGUIEventHandler)
    REFLECT_DECLARE_SUPER(cGUIEventHandler)
    static cTypeList sBaseTypes;

    cGUIEventHandler();
    virtual ~cGUIEventHandler();
    int fire(lua_State* L, int event);                  // whether one fired
    void fireParent(lua_State* L, cGUIWidget* widget, int event);
    int keyEvent(int key);                              // the event kind of a pad key, 0 for none

    static int getPool();
    static void endCreate();
    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  cGUIEvent* mpEventArray[8];              // property mpEventArray
};

extern "C" {
int guiEventHandlerPointerEvents(cGUIEventHandler* handler, lua_State* L, cGUIWidget* widget);
}

#endif
