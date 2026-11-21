// The vehicles' network state (cWaterVehicleNetState, cGroundVehicleNetState, cAmphibVehicleNetState): the motion
// state and a float.
#ifndef GAME_CVEHICLENETSTATE_H
#define GAME_CVEHICLENETSTATE_H

#include "game/cMotionNetSender.h"

class cVehicleNetState : public cMotionNetSender {
public:
    cVehicleNetState(cUnit* owner) : cMotionNetSender(owner), mAimYaw(0.0f) {}

  f32 mAimYaw;                      // 0.0f; the aim yaw sent with the state
};

#endif
