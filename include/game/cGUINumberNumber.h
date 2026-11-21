// Reflected class.
#ifndef GAME_CGUINUMBERNUMBER_H
#define GAME_CGUINUMBERNUMBER_H

#include "game/cGUIMetaNumber.h"

// A constant number.
class cGUINumberNumber : public cGUIMetaNumber {
public:
    REFLECT_DECLARE(cGUINumberNumber)
    REFLECT_DECLARE_SUPER(cGUINumberNumber)
    static cTypeList sBaseTypes;

    cGUINumberNumber() { msNumber = 0.0f; }
    virtual f32 getValue(lua_State* L);

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  f32 msNumber;
};

#endif
