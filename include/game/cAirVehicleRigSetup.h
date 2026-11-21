// The air vehicle rig's global set-up object. Complete here so that other files can address it directly.
#ifndef GAME_CAIRVEHICLERIGSETUP_H
#define GAME_CAIRVEHICLERIGSETUP_H

#include "game/gtypes.h"

class cAirVehicleRigSetup {
public:
    cAirVehicleRigSetup() {}
    ~cAirVehicleRigSetup() {}

  u8 mSettings[8];
};

extern cAirVehicleRigSetup gAirVehicleRigSetup;

#endif
