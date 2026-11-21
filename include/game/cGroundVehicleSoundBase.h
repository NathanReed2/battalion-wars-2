// Reflected class.
#ifndef GAME_CGROUNDVEHICLESOUNDBASE_H
#define GAME_CGROUNDVEHICLESOUNDBASE_H

#include "game/cSurfaceVehicleSoundBase.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"

class cGroundVehicleSoundBase : public cSurfaceVehicleSoundBase {
public:
    REFLECT_DECLARE(cGroundVehicleSoundBase)

    cGroundVehicleSoundBase();
    virtual ~cGroundVehicleSoundBase();
    virtual void onLevelLoaded();

    static cReflect* create(const cObjectCreateArgs* args);

    static cTypeList sBaseTypes;
};

#endif
