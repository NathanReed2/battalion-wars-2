// The functions of cVehiclePhysHandle.cpp that other files call.
#ifndef GAME_CVEHICLEPHYSHANDLE_H
#define GAME_CVEHICLEPHYSHANDLE_H

#include "game/gtypes.h"

class cPhysHandle;
class cVehiclePhysHandle;
struct sTrackCommand;

extern "C" {
void physVehicleApplyCommand(cVehiclePhysHandle* self, const sTrackCommand* command, u8 inWater);
void physVehicleAverageSideSums(cPhysHandle* handle, f32* out);
}

#endif
