// Reflected class. Members from the properties registered in the
// unit's static initialiser: meEvent, mpSoundBase, mcString, mpParameter, mpWidget, meBlip.
#ifndef GAME_CGUIEVENT_H
#define GAME_CGUIEVENT_H

#include "game/cGUIMetaDataType.h"
#include "game/cFxString8.h"

class cSoundBase;
class cGUIMetaNumber;
class cGUIWidget;

// One event of a GUI event handler: on its kind it plays its sound, calls its Lua function (mcString, looked up like a
// label) with its parameters and passes the kind on to its widget's handler.
class cGUIEvent : public cGUIMetaDataType {
public:
    REFLECT_DECLARE(cGUIEvent)
    REFLECT_DECLARE_SUPER(cGUIEvent)
    static cTypeList sBaseTypes;

    cGUIEvent();
    virtual ~cGUIEvent();
    virtual void run(lua_State* L) const;                   // calls the Lua function when it exists
    void fire(lua_State* L) const;
    bool findFunction(lua_State* L) const;              // leaves the function on the stack
    void callFunction(lua_State* L) const;

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  int meEvent;                             // property meEvent (eGUIEvent): the kind the handler fires it for
  cSoundBase* mpSoundBase;                 // property mpSoundBase
  cFxString8 mcString;                     // property mcString: the Lua function's name
  cGUIMetaNumber* mpParameter[2];          // property mpParameter
  cGUIWidget* mpWidget;                    // property mpWidget: its handler gets the event too
  int meBlip;                              // property meBlip (eBoolean); 1 after the constructor
};

#endif
