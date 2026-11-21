// Reflected class.
#ifndef GAME_CGUICOLOURFROMFUNCTION_H
#define GAME_CGUICOLOURFROMFUNCTION_H

#include "game/cGUIColourFromLabel.h"
#include "game/cGUIMetaNumber.h"

// A colour from a Lua function called with up to two number arguments.
class cGUIColourFromFunction : public cGUIColourFromLabel {
public:
    REFLECT_DECLARE(cGUIColourFromFunction)
    REFLECT_DECLARE_SUPER(cGUIColourFromFunction)
    static cTypeList sBaseTypes;

    cGUIColourFromFunction() {
        mpParameter[0] = 0;
        mpParameter[1] = 0;
    }
    virtual int pushArgs(lua_State* L);

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  cGUIMetaNumber* mpParameter[2];
};

#endif
