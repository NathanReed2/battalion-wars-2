// Reflected class: no members of its own,
// the registered properties are cUnitBase's.
#ifndef GAME_CAMPHIBVEHICLEBASE_H
#define GAME_CAMPHIBVEHICLEBASE_H

#include "game/cSurfaceVehicleBase.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"

class cAmphibVehicleBase : public cSurfaceVehicleBase {
public:
    REFLECT_DECLARE(cAmphibVehicleBase)
    cAmphibVehicleBase();
    virtual ~cAmphibVehicleBase();                                  // (cAmphibVehicle)
    virtual void onLevelLoaded();                                          // calls cSurfaceVehicleBase::onLevelLoaded
    virtual cSurfaceVehiclePhysicsBase* getPhysicsBase(int engine); // (cAmphibVehicle), null
    virtual cSurfaceVehicleSoundBase* getSoundBase();               // (cAmphibVehicle), null

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;
};

#endif
