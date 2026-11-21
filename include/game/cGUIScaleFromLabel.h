// Reflected class.
#ifndef GAME_CGUISCALEFROMLABEL_H
#define GAME_CGUISCALEFROMLABEL_H

#include "game/cGUIMetaScale.h"
#include "game/cFxString8.h"

// A scale read from Lua: the value under the label mcString, or the result of calling it if it is a function.
class cGUIScaleFromLabel : public cGUIMetaScale {
public:
    REFLECT_DECLARE(cGUIScaleFromLabel)
    REFLECT_DECLARE_SUPER(cGUIScaleFromLabel)
    static cTypeList sBaseTypes;

    cGUIScaleFromLabel() : mcString("") {}
    virtual ~cGUIScaleFromLabel() {}
    virtual sVectorXZ getValue(lua_State* L);
    virtual bool convert(lua_State* L, sVectorXZ* value);
    virtual int pushArgs(lua_State* L);                             // the call's arguments (cGUIMetaTypesImpl.h)

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  cFxString8 mcString;
};

#endif
