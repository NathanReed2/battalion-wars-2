// Event class with vtable: dispatch() hands the event to the listeners, create() builds its handler object.
#ifndef GAME_CUNLOADPASSENGERSORDERMESSAGE_H
#define GAME_CUNLOADPASSENGERSORDERMESSAGE_H

#include "game/net/cOrderMessage.h"

class cUnloadPassengersOrderMessage : public cOrderMessage {
public:
    cUnloadPassengersOrderMessage(cOrderUnit*);
    virtual void dispatch(void* listeners);
    virtual void* create(cOrderUnit* unit, void* parent) const;

  u8 mbAll;
  u8 mbForce;
};

#endif
