// Reflected class.
#ifndef GAME_CGUINUMBERFROMLABEL_H
#define GAME_CGUINUMBERFROMLABEL_H

#include "game/cGUIMetaNumber.h"
#include "game/cFxString8.h"

// A number read from Lua: the value under the label mcString, or the result of calling it if it is a function.
class cGUINumberFromLabel : public cGUIMetaNumber {
public:
    REFLECT_DECLARE(cGUINumberFromLabel)
    REFLECT_DECLARE_SUPER(cGUINumberFromLabel)
    static cTypeList sBaseTypes;

    cGUINumberFromLabel() : mcString("") {}
    virtual ~cGUINumberFromLabel() {}
    virtual f32 getValue(lua_State* L);
    virtual bool convert(lua_State* L, f32* value);
    virtual int pushArgs(lua_State* L);                             // the call's arguments (cGUIMetaTypesImpl.h)

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  cFxString8 mcString;
};

#endif
