// An event class: dispatch() hands the event to the listeners, create() builds nothing.
// Also the question to a carrier.
#ifndef GAME_CBOARDREQUESTMESSAGE_H
#define GAME_CBOARDREQUESTMESSAGE_H

#include "game/net/cOrderMessage.h"

class cBoardRequestMessage : public cOrderMessage {
public:
    cBoardRequestMessage();                                 // inline in cPlayerAim
    virtual void dispatch(void* listeners);
    virtual void* create(cOrderUnit* unit, void* parent) const;

  int mpPlayerController;                          // the argument of carrierAskDriverToBoard
  int* mpResult;                       // where the answer goes
};

#endif
