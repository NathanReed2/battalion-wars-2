// Reflected class.
#ifndef GAME_CGUIMETASCALE_H
#define GAME_CGUIMETASCALE_H

#include "game/cGUIMetaDataType.h"
#include "game/sVectorXZ.h"

class cGUIMetaScale : public cGUIMetaDataType {
public:
    REFLECT_DECLARE(cGUIMetaScale)
    REFLECT_DECLARE_SUPER(cGUIMetaScale)
    static cTypeList sBaseTypes;

    virtual sVectorXZ getValue(lua_State* L) = 0;
};

#endif
