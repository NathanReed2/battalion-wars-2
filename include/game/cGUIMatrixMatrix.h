// Reflected class.
#ifndef GAME_CGUIMATRIXMATRIX_H
#define GAME_CGUIMATRIXMATRIX_H

#include "game/cGUIMetaMatrix.h"

// A constant matrix.
class cGUIMatrixMatrix : public cGUIMetaMatrix {
public:
    REFLECT_DECLARE(cGUIMatrixMatrix)
    REFLECT_DECLARE_SUPER(cGUIMatrixMatrix)
    static cTypeList sBaseTypes;

    cGUIMatrixMatrix() {
        mMatrix = gIdentityMatrix;
    }
    virtual cMatrix4x4 getValue(lua_State* L);

    static cReflect* create(const cObjectCreateArgs* args);
    static cReflect* create2(const cObjectCreateArgs* args);

  cMatrix4x4 mMatrix;
};

#endif
