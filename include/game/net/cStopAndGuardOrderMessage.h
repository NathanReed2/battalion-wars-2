// Event class with vtable: dispatch() hands the event to the listeners, create() builds its handler object.
#ifndef GAME_CSTOPANDGUARDORDERMESSAGE_H
#define GAME_CSTOPANDGUARDORDERMESSAGE_H

#include "game/net/cOrderMessage.h"
#include "game/sVector4.h"

class cStopAndGuardOrderMessage : public cOrderMessage {
public:
    cStopAndGuardOrderMessage();
    virtual void dispatch(void* listeners);
    virtual void* create(cOrderUnit* unit, void* parent) const;

  u8 pad_13[5];
  sVector4 mPos;
  f32 mScale;
  u8 pad_2C[4];
};

#endif
