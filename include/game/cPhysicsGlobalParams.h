// Gravity, mass scale and the material table.
#ifndef GAME_CPHYSICSGLOBALPARAMS_H
#define GAME_CPHYSICSGLOBALPARAMS_H

#include "game/cEntity.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"

class cPhysicsMaterial;

class cPhysicsGlobalParams : public cEntity {
public:
    REFLECT_DECLARE(cPhysicsGlobalParams)
    static cTypeList sBaseTypes;

    cPhysicsGlobalParams();
    virtual ~cPhysicsGlobalParams();

    static cReflect* create(const cObjectCreateArgs* args);
    void fillSceneTable(f32* out);
    static int getPool() { return 0; }
    static void endCreate() {}

  f32 mGravity;
  f32 mMassScale;
  u8 pad_1C[4];
  cPhysicsMaterial* mpMaterials[8];
};

#endif
