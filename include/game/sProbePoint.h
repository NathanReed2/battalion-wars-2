// Where one of the eight probes around a unit points, on the ground (steerProbePoint, unitSteering).
#ifndef GAME_SPROBEPOINT_H
#define GAME_SPROBEPOINT_H

#include "game/sFlat.h"

struct sProbePoint : sFlat {
    sProbePoint(f32 px, f32 pz) {
        x = px;
        z = pz;
    }
    sProbePoint() {}
    sProbePoint(const sProbePoint& o) {
        x = o.x;
        z = o.z;
    }
};

#endif
