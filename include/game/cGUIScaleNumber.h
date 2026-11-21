// Reflected class.
#ifndef GAME_CGUISCALENUMBER_H
#define GAME_CGUISCALENUMBER_H

#include "game/cGUIMetaScale.h"

// A uniform scale: msNumber on both axes.
class cGUIScaleNumber : public cGUIMetaScale {
public:
    REFLECT_DECLARE(cGUIScaleNumber)
    REFLECT_DECLARE_SUPER(cGUIScaleNumber)
    static cTypeList sBaseTypes;

    cGUIScaleNumber() { msNumber = 1.0f; }
    virtual sVectorXZ getValue(lua_State* L);

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  f32 msNumber;
};

#endif
