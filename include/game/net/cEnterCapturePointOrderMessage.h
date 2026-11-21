// Event class with vtable: dispatch() hands the event to the listeners, create() builds its handler object.
#ifndef GAME_CENTERCAPTUREPOINTORDERMESSAGE_H
#define GAME_CENTERCAPTUREPOINTORDERMESSAGE_H

#include "game/net/cOrderMessage.h"

class cEnterCapturePointOrderMessage : public cOrderMessage {
public:
    cEnterCapturePointOrderMessage(cOrderUnit*);
    cEnterCapturePointOrderMessage();                                              // the order cEnterCapturePointOrder::sendOrderTo builds back: no time
    virtual void dispatch(void* listeners);
    virtual void* create(cOrderUnit* unit, void* parent) const;

  u8 pad_13;
  f32 mTime;
};

#endif
