// Network state of a water vehicle; sends the unit's two dive flags.
#ifndef GAME_CWATERVEHICLENETSTATE_H
#define GAME_CWATERVEHICLENETSTATE_H

#include "game/cVehicleNetState.h"

class cWaterVehicleNetState : public cVehicleNetState {
public:
    cWaterVehicleNetState(cUnit* owner) : cVehicleNetState(owner) {}
    virtual ~cWaterVehicleNetState();
    virtual void sendState();
};

#endif
