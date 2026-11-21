// Entry of the net object table's 16 type slots; used by cStrategicInstallation (installationSetArmy).
#ifndef GAME_NET_CNETTYPESLOT_H
#define GAME_NET_CNETTYPESLOT_H

#include "game/gtypes.h"

class cNetTypeSlot {
public:
  u8 pad_00[0x94];                 // the slot is a cStrategicInstallation (its capture point)
};

class cStrategicInstallation;

extern "C" {
void installationSetArmy(cStrategicInstallation* installation, int army, int notify);   // the slot is the installation
}

#endif
