// Reflected class.
#ifndef GAME_CGUICOLOURNUMBER_H
#define GAME_CGUICOLOURNUMBER_H

#include "game/cGUIMetaColour.h"

// The default colour with msNumber as its alpha.
class cGUIColourNumber : public cGUIMetaColour {
public:
    REFLECT_DECLARE(cGUIColourNumber)
    REFLECT_DECLARE_SUPER(cGUIColourNumber)
    static cTypeList sBaseTypes;

    cGUIColourNumber() { msNumber = 0xFF; }
    virtual sGUIColour getValue(lua_State* L);

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  u8 msNumber;
};

#endif
