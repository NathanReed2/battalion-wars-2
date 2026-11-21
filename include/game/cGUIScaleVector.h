// Reflected class.
#ifndef GAME_CGUISCALEVECTOR_H
#define GAME_CGUISCALEVECTOR_H

#include "game/cGUIMetaScale.h"

// A constant scale.
class cGUIScaleVector : public cGUIMetaScale {
public:
    REFLECT_DECLARE(cGUIScaleVector)
    REFLECT_DECLARE_SUPER(cGUIScaleVector)
    static cTypeList sBaseTypes;

    cGUIScaleVector() {
        msVector.x = 1.0f;
        msVector.z = 1.0f;
    }
    virtual sVectorXZ getValue(lua_State* L);

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  sVectorXZ msVector;
};

#endif
