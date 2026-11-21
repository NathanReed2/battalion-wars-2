// Reflected class.
#ifndef GAME_CGUICOLOURFROMLABEL_H
#define GAME_CGUICOLOURFROMLABEL_H

#include "game/cGUIMetaColour.h"
#include "game/cFxString8.h"

// A colour read from Lua: the value under the label mcString, or the result of calling it if it is a function.
class cGUIColourFromLabel : public cGUIMetaColour {
public:
    REFLECT_DECLARE(cGUIColourFromLabel)
    REFLECT_DECLARE_SUPER(cGUIColourFromLabel)
    static cTypeList sBaseTypes;

    cGUIColourFromLabel() : mcString("") {}
    virtual ~cGUIColourFromLabel() {}
    virtual sGUIColour getValue(lua_State* L);
    virtual bool convert(lua_State* L, sU8Color* value);
    virtual int pushArgs(lua_State* L);                             // the call's arguments (cGUIMetaTypesImpl.h)

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  cFxString8 mcString;
};

#endif
