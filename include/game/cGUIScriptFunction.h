// Reflected class.
#ifndef GAME_CGUISCRIPTFUNCTION_H
#define GAME_CGUISCRIPTFUNCTION_H

#include "game/cGUIMetaDataType.h"
#include "game/cGUIMetaNumber.h"
#include "game/cFxString8.h"

// A Lua function a GUI page calls by its label, with up to two number arguments.
class cGUIScriptFunction : public cGUIMetaDataType {
public:
    REFLECT_DECLARE(cGUIScriptFunction)
    REFLECT_DECLARE_SUPER(cGUIScriptFunction)
    static cTypeList sBaseTypes;

    cGUIScriptFunction();
    virtual void run(lua_State* L);
    bool findFunction(lua_State* L) const;
    void callFunction(lua_State* L);

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  cFxString8 mcString;
  cGUIMetaNumber* mpParameter[2];
};

#endif
