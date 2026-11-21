// Reflected class.
#ifndef GAME_CGUIVECTORFROMFUNCTION_H
#define GAME_CGUIVECTORFROMFUNCTION_H

#include "game/cGUIVectorFromLabel.h"
#include "game/cGUIMetaNumber.h"

// A vector from a Lua function called with up to two number arguments.
class cGUIVectorFromFunction : public cGUIVectorFromLabel {
public:
    REFLECT_DECLARE(cGUIVectorFromFunction)
    REFLECT_DECLARE_SUPER(cGUIVectorFromFunction)
    static cTypeList sBaseTypes;

    cGUIVectorFromFunction() {
        mpParameter[0] = 0;
        mpParameter[1] = 0;
    }
    virtual int pushArgs(lua_State* L);

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  cGUIMetaNumber* mpParameter[2];
};

#endif
