// Reflected class.
#ifndef GAME_CGUIMETAVECTOR_H
#define GAME_CGUIMETAVECTOR_H

#include "game/cGUIMetaDataType.h"
#include "game/sVectorXZ.h"

class cGUIMetaVector : public cGUIMetaDataType {
public:
    REFLECT_DECLARE(cGUIMetaVector)
    REFLECT_DECLARE_SUPER(cGUIMetaVector)
    static cTypeList sBaseTypes;

    virtual sVectorXZ getValue(lua_State* L) = 0;
};

#endif
