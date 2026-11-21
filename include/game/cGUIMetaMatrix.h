// Reflected class.
#ifndef GAME_CGUIMETAMATRIX_H
#define GAME_CGUIMETAMATRIX_H

#include "game/cGUIMetaDataType.h"
#include "game/cMatrix4x4.h"

class cGUIMetaMatrix : public cGUIMetaDataType {
public:
    REFLECT_DECLARE(cGUIMetaMatrix)
    REFLECT_DECLARE_SUPER(cGUIMetaMatrix)
    static cTypeList sBaseTypes;

    virtual cMatrix4x4 getValue(lua_State* L) = 0;
};

#endif
