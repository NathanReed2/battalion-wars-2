// Surface properties of one physics material.
#ifndef GAME_CPHYSICSMATERIAL_H
#define GAME_CPHYSICSMATERIAL_H

#include "game/cEntity.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"

class cPhysicsMaterial : public cEntity {
public:
    REFLECT_DECLARE(cPhysicsMaterial)
    static cTypeList sBaseTypes;

    cPhysicsMaterial();
    virtual ~cPhysicsMaterial();

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool() { return 0; }
    static void endCreate() {}

  f32 mRestitution;
  f32 mMuStatic;
  f32 mMuDynamic;
};

#endif
