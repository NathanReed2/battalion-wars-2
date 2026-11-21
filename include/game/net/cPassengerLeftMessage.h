// Message class: the unit it is about. cOccupySeatOrder's handler
// builds one on the stack and delivers it to the target's queue.
#ifndef GAME_CPASSENGERLEFTMESSAGE_H
#define GAME_CPASSENGERLEFTMESSAGE_H

#include "game/gtypes.h"

class cOrderUnit;

class cPassengerLeftMessage {
public:
    cPassengerLeftMessage(cOrderUnit* unit) : mpUnit(unit) {}
    virtual void send(void* queue);                 // defined with the senders

  cOrderUnit* mpUnit;
};

#endif
