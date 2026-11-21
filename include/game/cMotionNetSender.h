// The motion-sending network state: the base of
// cWaterVehicleNetState, cAmphibVehicleNetState and cCharacterNetState.
#ifndef GAME_CMOTIONNETSENDER_H
#define GAME_CMOTIONNETSENDER_H

#include "game/cUnitNetSender.h"
#include "game/net/cNetMotionMessage.h"

class cMotionNetSender : public cUnitNetSender {
public:
    cMotionNetSender(cUnit* owner) : cUnitNetSender(owner), mUnchangedFrames(-1) {}
    virtual void fillMotionMessage();                       // fills mMessage
    virtual f32 getMotionSendInterval();                        // the time until the next send
    virtual void sendMotion();                       // sends the motion

  cNetMotionMessage mMessage;           // the message fillMotionMessage fills and sendMotion sends
  s32 mUnchangedFrames;                      // -1: the frames the motion has not changed
};

#endif
