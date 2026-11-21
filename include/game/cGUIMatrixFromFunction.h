// Reflected class.
#ifndef GAME_CGUIMATRIXFROMFUNCTION_H
#define GAME_CGUIMATRIXFROMFUNCTION_H

#include "game/cGUIMatrixFromLabel.h"
#include "game/cGUIMetaNumber.h"

// A matrix from a Lua function called with up to two number arguments.
class cGUIMatrixFromFunction : public cGUIMatrixFromLabel {
public:
    REFLECT_DECLARE(cGUIMatrixFromFunction)
    REFLECT_DECLARE_SUPER(cGUIMatrixFromFunction)
    static cTypeList sBaseTypes;

    cGUIMatrixFromFunction() {
        mpParameter[0] = 0;
        mpParameter[1] = 0;
    }
    virtual int pushArgs(lua_State* L);

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  cGUIMetaNumber* mpParameter[2];
};

#endif
