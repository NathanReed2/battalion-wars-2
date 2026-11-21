// Reflected class.
// Root of the GUI meta types: values (numbers, bools, vectors, scales, colours, strings, matrices) a GUI page reads,
// either constant or looked up in Lua by label.
#ifndef GAME_CGUIMETADATATYPE_H
#define GAME_CGUIMETADATATYPE_H

#include "game/cEntity.h"
#include "game/cGUIBase.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"

struct lua_State;

class cGUIMetaDataType : public cEntity, public cGUIBase {
public:
    REFLECT_DECLARE(cGUIMetaDataType)
    REFLECT_DECLARE_SUPER(cGUIMetaDataType)
    static cTypeList sBaseTypes;

    static int getPool();
    static void endCreate();
};

#endif
