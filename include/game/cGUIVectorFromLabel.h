// Reflected class.
#ifndef GAME_CGUIVECTORFROMLABEL_H
#define GAME_CGUIVECTORFROMLABEL_H

#include "game/cGUIMetaVector.h"
#include "game/cFxString8.h"

// A vector read from Lua: the value under the label mcString, or the result of calling it if it is a function.
class cGUIVectorFromLabel : public cGUIMetaVector {
public:
    REFLECT_DECLARE(cGUIVectorFromLabel)
    REFLECT_DECLARE_SUPER(cGUIVectorFromLabel)
    static cTypeList sBaseTypes;

    cGUIVectorFromLabel() : mcString("") {}
    virtual ~cGUIVectorFromLabel() {}
    virtual sVectorXZ getValue(lua_State* L);
    virtual bool convert(lua_State* L, sVectorXZ* value);
    virtual int pushArgs(lua_State* L);                             // the call's arguments (cGUIMetaTypesImpl.h)

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  cFxString8 mcString;
};

#endif
