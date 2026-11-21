// Reflected class.
#ifndef GAME_CGUISCALEFROMFUNCTION_H
#define GAME_CGUISCALEFROMFUNCTION_H

#include "game/cGUIScaleFromLabel.h"
#include "game/cGUIMetaNumber.h"

// A scale from a Lua function called with up to two number arguments.
class cGUIScaleFromFunction : public cGUIScaleFromLabel {
public:
    REFLECT_DECLARE(cGUIScaleFromFunction)
    REFLECT_DECLARE_SUPER(cGUIScaleFromFunction)
    static cTypeList sBaseTypes;

    cGUIScaleFromFunction() {
        mpParameter[0] = 0;
        mpParameter[1] = 0;
    }
    virtual int pushArgs(lua_State* L);

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  cGUIMetaNumber* mpParameter[2];
};

#endif
