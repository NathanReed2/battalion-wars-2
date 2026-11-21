// Reflected class.
#ifndef GAME_CGUISTRINGSTRING_H
#define GAME_CGUISTRINGSTRING_H

#include "game/cGUIMetaString.h"

// A constant string.
class cGUIStringString : public cGUIMetaString {
public:
    REFLECT_DECLARE(cGUIStringString)
    REFLECT_DECLARE_SUPER(cGUIStringString)
    static cTypeList sBaseTypes;

    cGUIStringString() : mcString("") {}                            // inlined,
    virtual cFxStringBuf getValue(lua_State* L);

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  cFxStringBuf mcString;                              // registered "cFxString16"
};

#endif
