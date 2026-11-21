// Reflected class.
#ifndef GAME_CGROUNDVEHICLEPHYSICSBASE_H
#define GAME_CGROUNDVEHICLEPHYSICSBASE_H

#include "game/cSurfaceVehiclePhysicsBase.h"

class cGroundVehiclePhysicsBase : public cSurfaceVehiclePhysicsBase {
public:
    REFLECT_DECLARE(cGroundVehiclePhysicsBase)
    cGroundVehiclePhysicsBase();
    virtual void onLevelLoaded();                                          // calls the base's
    static cReflect* create(const cObjectCreateArgs* args);
    static cTypeList sBaseTypes;
};

#endif
