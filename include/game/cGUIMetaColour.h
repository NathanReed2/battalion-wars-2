// Reflected class.
#ifndef GAME_CGUIMETACOLOUR_H
#define GAME_CGUIMETACOLOUR_H

#include "game/cGUIMetaDataType.h"
#include "game/sGUIState.h"

class cGUIMetaColour : public cGUIMetaDataType {
public:
    REFLECT_DECLARE(cGUIMetaColour)
    REFLECT_DECLARE_SUPER(cGUIMetaColour)
    static cTypeList sBaseTypes;

    virtual sGUIColour getValue(lua_State* L) = 0;
};

#endif
