// Event class with vtable: dispatch() hands the event to the listeners, create() builds its handler object.
#ifndef GAME_CFOLLOWOBJECTORDERMESSAGE_H
#define GAME_CFOLLOWOBJECTORDERMESSAGE_H

#include "game/net/cOrderMessage.h"

class cFollowObjectOrderMessage : public cOrderMessage {
public:
    cFollowObjectOrderMessage(cOrderUnit*);
    cFollowObjectOrderMessage();
    virtual void dispatch(void* listeners);
    virtual void* create(cOrderUnit* unit, void* parent) const;

  u8 pad_13;
  f32 mTime;
};

#endif
