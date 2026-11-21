// Reflected class.
#ifndef GAME_CGUIBOOLFROMLABEL_H
#define GAME_CGUIBOOLFROMLABEL_H

#include "game/cGUIMetaBool.h"
#include "game/cFxString8.h"

// A bool read from Lua: the value under the label mcString, or the result of calling it if it is a function.
class cGUIBoolFromLabel : public cGUIMetaBool {
public:
    REFLECT_DECLARE(cGUIBoolFromLabel)
    REFLECT_DECLARE_SUPER(cGUIBoolFromLabel)
    static cTypeList sBaseTypes;

    cGUIBoolFromLabel() : mcString("") {}
    virtual ~cGUIBoolFromLabel() {}
    virtual bool getValue(lua_State* L);
    virtual void setValue(lua_State* L, int value);
    virtual int pushArgs(lua_State* L);                             // the call's arguments (cGUIMetaTypesImpl.h)
    bool convert(lua_State* L, bool* value);

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  cFxString8 mcString;
};

#endif
