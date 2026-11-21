// A control transfer message; the unit it is about is compared with the
// order's owner).
#ifndef GAME_CCONTROLTRANSFERMESSAGE_H
#define GAME_CCONTROLTRANSFERMESSAGE_H

#include "game/gtypes.h"

class cOrderUnit;
class cPlayerController;

class cControlTransferMessage {
public:
    virtual void send(void* queue);

  cOrderUnit* mpReleased;                      // the unit the controller leaves: clears its controller and gives it its default order; the sender stores 0
  cOrderUnit* mpUnit;
  cPlayerController* mpController;                  // the controller bound to the unit
  s32 mMode;                                   // stored in the controller
};

#endif
