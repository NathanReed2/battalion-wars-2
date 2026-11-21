// Reflected class.
#ifndef GAME_CGUIMETASTRING_H
#define GAME_CGUIMETASTRING_H

#include "game/cGUIMetaDataType.h"

class cGUIMetaString : public cGUIMetaDataType {
public:
    REFLECT_DECLARE(cGUIMetaString)
    REFLECT_DECLARE_SUPER(cGUIMetaString)
    static cTypeList sBaseTypes;

    virtual cFxStringBuf getValue(lua_State* L) = 0;
};

#endif
