// Event class with vtable: dispatch() hands the event to the listeners, create() builds its handler object.
#ifndef GAME_CENTERVEHICLEORDERMESSAGE_H
#define GAME_CENTERVEHICLEORDERMESSAGE_H

#include "game/net/cOrderMessage.h"

class cEnterVehicleOrderMessage : public cOrderMessage {
public:
    cEnterVehicleOrderMessage(cOrderUnit*);
    cEnterVehicleOrderMessage();
    virtual void dispatch(void* listeners);
    virtual void* create(cOrderUnit* unit, void* parent) const;

  u8 mbSummoned;                   // cleared by EnterVehicle
  f32 mTime;
};

#endif
