// Reflected class.
#ifndef GAME_CGUIVECTORVECTOR_H
#define GAME_CGUIVECTORVECTOR_H

#include "game/cGUIMetaVector.h"

// A constant vector.
class cGUIVectorVector : public cGUIMetaVector {
public:
    REFLECT_DECLARE(cGUIVectorVector)
    REFLECT_DECLARE_SUPER(cGUIVectorVector)
    static cTypeList sBaseTypes;

    cGUIVectorVector() {
        msVector.x = 0.0f;
        msVector.z = 0.0f;
    }
    virtual sVectorXZ getValue(lua_State* L);

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  sVectorXZ msVector;
};

#endif
