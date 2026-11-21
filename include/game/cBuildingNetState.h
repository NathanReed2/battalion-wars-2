// The state object that cBuilding and cMorphingBuilding create in a network
// game: the base cUnitNetSender, a float, and a cNetBuildingStateMessage message.
#ifndef GAME_CBUILDINGNETSTATE_H
#define GAME_CBUILDINGNETSTATE_H

#include "game/cUnitNetSender.h"
#include "game/net/cNetBuildingStateMessage.h"

class cBuildingNetState : public cUnitNetSender {
public:
    cBuildingNetState(cUnit* owner) : cUnitNetSender(owner), mYaw(0.0f), mUnchangedSendCount(0) {}
    virtual ~cBuildingNetState();
    virtual f32 getStateSendInterval(int arg);                 // (the arg is not read)
    virtual void sendMotion();
    virtual void sendState();

  f32 mYaw;
  cNetBuildingStateMessage mMessage;
  u32 mUnchangedSendCount;
};

#endif
