// Reflected class.
#ifndef GAME_CGUIMETABOOL_H
#define GAME_CGUIMETABOOL_H

#include "game/cGUIMetaDataType.h"

class cGUIMetaBool : public cGUIMetaDataType {
public:
    REFLECT_DECLARE(cGUIMetaBool)
    REFLECT_DECLARE_SUPER(cGUIMetaBool)
    static cTypeList sBaseTypes;

    virtual bool getValue(lua_State* L) = 0;
    virtual void setValue(lua_State* L, int value) = 0;
};

#endif
