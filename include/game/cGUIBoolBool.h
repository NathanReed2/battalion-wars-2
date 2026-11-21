// Reflected class.
#ifndef GAME_CGUIBOOLBOOL_H
#define GAME_CGUIBOOLBOOL_H

#include "game/cGUIMetaBool.h"

// A constant bool.
class cGUIBoolBool : public cGUIMetaBool {
public:
    REFLECT_DECLARE(cGUIBoolBool)
    REFLECT_DECLARE_SUPER(cGUIBoolBool)
    static cTypeList sBaseTypes;

    cGUIBoolBool() { meBool = 1; }
    virtual bool getValue(lua_State* L);
    virtual void setValue(lua_State* L, int value);

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  u32 meBool;                                          // eBoolean
};

#endif
