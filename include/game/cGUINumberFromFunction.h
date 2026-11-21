// Reflected class.
#ifndef GAME_CGUINUMBERFROMFUNCTION_H
#define GAME_CGUINUMBERFROMFUNCTION_H

#include "game/cGUINumberFromLabel.h"

// A number from a Lua function called with up to two number arguments.
class cGUINumberFromFunction : public cGUINumberFromLabel {
public:
    REFLECT_DECLARE(cGUINumberFromFunction)
    REFLECT_DECLARE_SUPER(cGUINumberFromFunction)
    static cTypeList sBaseTypes;

    cGUINumberFromFunction() {
        mpParameter[0] = 0;
        mpParameter[1] = 0;
    }
    virtual int pushArgs(lua_State* L);

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  cGUIMetaNumber* mpParameter[2];
};

#endif
