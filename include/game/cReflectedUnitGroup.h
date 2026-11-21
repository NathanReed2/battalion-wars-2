// A unit group placed in a level: up to five units, found in a sphere around it.
#ifndef GAME_CREFLECTEDUNITGROUP_H
#define GAME_CREFLECTEDUNITGROUP_H

#include "game/cScriptable.h"
#include "game/sUnitGroup.h"

struct sVector4;

struct cObjectCreateArgs;
class cUnit;

class cReflectedUnitGroup : public cScriptable {
public:
    cReflectedUnitGroup();
    REFLECT_DECLARE(cReflectedUnitGroup)
    virtual ~cReflectedUnitGroup();
    virtual void onLevelLoaded();

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

  f32 mRadius;
  u32 mCollideType;                    // the sphere query's mask
  cUnit* mUnits[5];
    sUnitGroup mGroup;
};

extern "C" {
bool groupQueryAddOwnerUnitCallback(sVector4* sphere, void* user);
}

#endif
