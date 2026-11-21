// The GameCube pads as the start-up code uses them: the same shape as cControllerTable's four
// controllers and idle timer, driven in step with it; its controller is the gcncHardwarePad that gcncHardwarePad polls.
#ifndef GAME_CCONTROLLERSTATE_H
#define GAME_CCONTROLLERSTATE_H

#include "game/gtypes.h"
#include "game/gcncHardwarePad.h"

class cControllerState {
public:
    cControllerState();
    ~cControllerState();
    void create();                              // starts the pad library, takes four pads from the pool
    void destroy();
    void recalibrate();
    void resetPads();                           // stops the motors, asks every pad to rumble-reset
    void resetIdleTime();
    void setIdleTimeout(f32);

  gcncHardwarePad* mpController[4];
  f32 mIdleTime;
  int mbIdleTimedOut;
  f32 mIdleTimeout;                // -1 = none
};

extern cControllerState gControllerState;

extern "C" {
int consoleGetKind();  // 0 on a retail console, 2, 3 or 4
}

#endif
