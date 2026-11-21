// Reflected class.
#ifndef GAME_CGUISTRINGFROMFUNCTION_H
#define GAME_CGUISTRINGFROMFUNCTION_H

#include "game/cGUIStringFromLabel.h"
#include "game/cGUIMetaNumber.h"

// A string from a Lua function called with up to two number arguments.
class cGUIStringFromFunction : public cGUIStringFromLabel {
public:
    REFLECT_DECLARE(cGUIStringFromFunction)
    REFLECT_DECLARE_SUPER(cGUIStringFromFunction)
    static cTypeList sBaseTypes;

    cGUIStringFromFunction() {
        mpParameter[0] = 0;
        mpParameter[1] = 0;
    }
    virtual int pushArgs(lua_State* L);

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  cGUIMetaNumber* mpParameter[2];
};

#endif
