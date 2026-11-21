// A message to a carrier: a unit took a seat in it (putInSeat
// posts it).
#ifndef GAME_CPASSENGERENTEREDMESSAGE_H
#define GAME_CPASSENGERENTEREDMESSAGE_H

#include "game/net/cOrderUnit.h"
#include "game/net/cMsgQueue.h"

class cPassengerEnteredMessage {
public:
    cPassengerEnteredMessage(cOrderUnit* unit, cOrderUnit* object) : mpUnit(unit), mpObject(object) {}
    virtual void send(cMsgQueue* queue);

  cOrderUnit* mpUnit;
  cOrderUnit* mpObject;
};

#endif
