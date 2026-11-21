// The network state object that cGroundVehicle creates
// in a network game: cVehicleNetState with its own destructor and send function, which sends
// the message that unitStateFillMessage fills in.
#ifndef GAME_CGROUNDVEHICLENETSTATE_H
#define GAME_CGROUNDVEHICLENETSTATE_H

#include "game/cVehicleNetState.h"

class cGroundVehicleNetState : public cVehicleNetState {
public:
    cGroundVehicleNetState(cUnit* owner) : cVehicleNetState(owner) {}
    virtual ~cGroundVehicleNetState();
    virtual void sendState();                               // sends the message
};

#endif
