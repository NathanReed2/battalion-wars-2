// Event class with vtable: dispatch() hands the event to the listeners, create() builds its handler object.
#ifndef GAME_CLANDORDERMESSAGE_H
#define GAME_CLANDORDERMESSAGE_H

#include "game/net/cOrderMessage.h"
#include "game/sVector4.h"

class cLandOrderMessage : public cOrderMessage {
public:
    cLandOrderMessage();
    virtual void dispatch(void* listeners);
    virtual void* create(cOrderUnit* unit, void* parent) const;

  u8 pad_13[5];
  sVector4 mPos;
  u8 mbUnloadPassengers;
  u8 pad_29[3];
  f32 mRadius;
  u32 mHeading;
};

#endif
