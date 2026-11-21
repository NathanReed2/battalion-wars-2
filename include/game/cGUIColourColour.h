// Reflected class.
#ifndef GAME_CGUICOLOURCOLOUR_H
#define GAME_CGUICOLOURCOLOUR_H

#include "game/cGUIMetaColour.h"

// A constant colour.
class cGUIColourColour : public cGUIMetaColour {
public:
    REFLECT_DECLARE(cGUIColourColour)
    REFLECT_DECLARE_SUPER(cGUIColourColour)
    static cTypeList sBaseTypes;

    cGUIColourColour() {
        msColour.rgba.r = gProbeColour[0];
        msColour.rgba.g = gProbeColour[1];
        msColour.rgba.b = gProbeColour[2];
        msColour.rgba.a = gProbeColour[3];
    }
    virtual sGUIColour getValue(lua_State* L);

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  sGUIColour msColour;                  // read as one word by getValue
};

#endif
