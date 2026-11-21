// Reflected class.
#ifndef GAME_CGUISTRINGNUMBER_H
#define GAME_CGUISTRINGNUMBER_H

#include "game/cGUIMetaString.h"

// A text by its id (msNumber) in the game's text table.
class cGUIStringNumber : public cGUIMetaString {
public:
    REFLECT_DECLARE(cGUIStringNumber)
    REFLECT_DECLARE_SUPER(cGUIStringNumber)
    static cTypeList sBaseTypes;

    cGUIStringNumber() { msNumber = 0; }
    virtual cFxStringBuf getValue(lua_State* L);

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  u32 msNumber;
};

#endif
