// Reflected class.
#ifndef GAME_CGUIMETANUMBER_H
#define GAME_CGUIMETANUMBER_H

#include "game/cGUIMetaDataType.h"

class cGUIMetaNumber : public cGUIMetaDataType {
public:
    REFLECT_DECLARE(cGUIMetaNumber)
    REFLECT_DECLARE_SUPER(cGUIMetaNumber)
    static cTypeList sBaseTypes;

    virtual f32 getValue(lua_State* L) = 0;
};

#endif
