// The state object that cAmphibVehicle creates in a network game:
// cVehicleNetState, as cWaterVehicleNetState.
#ifndef GAME_CAMPHIBVEHICLENETSTATE_H
#define GAME_CAMPHIBVEHICLENETSTATE_H

#include "game/cVehicleNetState.h"

class cAmphibVehicleNetState : public cVehicleNetState {
public:
    cAmphibVehicleNetState(cUnit* owner) : cVehicleNetState(owner) {}
    virtual ~cAmphibVehicleNetState();
    virtual void sendState();
};

#endif
