// The two engine parameter sets.
#ifndef GAME_CPHYSICSGLOBALPARAMSET_H
#define GAME_CPHYSICSGLOBALPARAMSET_H

#include "game/cEntity.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"

class cPhysicsGlobalParams;

class cPhysicsGlobalParamSet : public cEntity {
public:
    REFLECT_DECLARE(cPhysicsGlobalParamSet)
    static cTypeList sBaseTypes;

    cPhysicsGlobalParamSet();
    virtual ~cPhysicsGlobalParamSet();
    virtual void onPropertyChanged(const cFxString& name, int index);
    virtual void onLevelLoaded();
    static void destroyInstance();

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool() { return 0; }
    static void endCreate() {}

  cPhysicsGlobalParams* mpEngineParams[2];
  u8 mbPropertyChanged;
};

extern cPhysicsGlobalParamSet* gPhysicsGlobalParamSet;

#endif
