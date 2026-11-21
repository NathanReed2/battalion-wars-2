// Event class with vtable: dispatch() hands the event to the listeners, create() builds its handler object.
#ifndef GAME_CFOLLOWLEADERORDERMESSAGE_H
#define GAME_CFOLLOWLEADERORDERMESSAGE_H

#include "game/net/cOrderMessage.h"

class cFollowLeaderOrderMessage : public cOrderMessage {
public:
    virtual void dispatch(void* listeners);
    virtual void* create(cOrderUnit* unit, void* parent) const;

  class cFollowLink* mpLeader;                               // the order link it was sent for
};

#endif
