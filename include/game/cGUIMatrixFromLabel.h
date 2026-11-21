// Reflected class.
#ifndef GAME_CGUIMATRIXFROMLABEL_H
#define GAME_CGUIMATRIXFROMLABEL_H

#include "game/cGUIMetaMatrix.h"
#include "game/cFxString8.h"

// A matrix read from Lua: the value under the label mcString, or the result of calling it if it is a function.
class cGUIMatrixFromLabel : public cGUIMetaMatrix {
public:
    REFLECT_DECLARE(cGUIMatrixFromLabel)
    REFLECT_DECLARE_SUPER(cGUIMatrixFromLabel)
    static cTypeList sBaseTypes;

    cGUIMatrixFromLabel() : mcString("") {}
    virtual ~cGUIMatrixFromLabel() {}
    virtual cMatrix4x4 getValue(lua_State* L);
    virtual bool convert(lua_State* L, cMatrix4x4* value);
    virtual int pushArgs(lua_State* L);                             // the call's arguments (cGUIMetaTypesImpl.h)

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  cFxString8 mcString;
};

#endif
