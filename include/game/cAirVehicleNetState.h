// A network state object of a unit, made by the
// unit's constructor in a network game. It tells the other machines the unit's transform, its target and state.
#ifndef GAME_CAIRVEHICLENETSTATE_H
#define GAME_CAIRVEHICLENETSTATE_H

#include "game/cUnitNetSender.h"

class cAirVehicleNetState : public cUnitNetSender {
public:
    cAirVehicleNetState(cUnit* owner) : cUnitNetSender(owner) {}   // inline in cAirVehicle's constructor
    virtual ~cAirVehicleNetState();                    // (deleting destructor, empty)
    virtual void sendMotion();
    virtual void sendState();
};

#endif
