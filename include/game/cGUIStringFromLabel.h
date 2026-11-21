// Reflected class.
#ifndef GAME_CGUISTRINGFROMLABEL_H
#define GAME_CGUISTRINGFROMLABEL_H

#include "game/cGUIMetaString.h"
#include "game/cFxString8.h"

// A string read from Lua: the value under the label mcString, or the result of calling it if it is a function.
class cGUIStringFromLabel : public cGUIMetaString {
public:
    REFLECT_DECLARE(cGUIStringFromLabel)
    REFLECT_DECLARE_SUPER(cGUIStringFromLabel)
    static cTypeList sBaseTypes;

    cGUIStringFromLabel() : mcString("") {}
    virtual ~cGUIStringFromLabel() {}
    virtual cFxStringBuf getValue(lua_State* L);
    virtual bool convert(lua_State* L, cFxStringBuf* value);
    virtual int pushArgs(lua_State* L);                             // the call's arguments (cGUIMetaTypesImpl.h)

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  cFxString8 mcString;
};

#endif
