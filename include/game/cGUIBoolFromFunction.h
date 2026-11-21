// Reflected class.
#ifndef GAME_CGUIBOOLFROMFUNCTION_H
#define GAME_CGUIBOOLFROMFUNCTION_H

#include "game/cGUIBoolFromLabel.h"
#include "game/cGUIMetaNumber.h"

// A bool from a Lua function called with up to two number arguments.
class cGUIBoolFromFunction : public cGUIBoolFromLabel {
public:
    REFLECT_DECLARE(cGUIBoolFromFunction)
    REFLECT_DECLARE_SUPER(cGUIBoolFromFunction)
    static cTypeList sBaseTypes;

    cGUIBoolFromFunction() {
        mpParameter[0] = 0;
        mpParameter[1] = 0;
    }
    virtual int pushArgs(lua_State* L);

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  cGUIMetaNumber* mpParameter[2];
};

#endif
