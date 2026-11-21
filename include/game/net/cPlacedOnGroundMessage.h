// Message class, no fields: sent to a unit that was placed on the ground;
// cOrder and cGuardOrder handle it.
#ifndef GAME_CPLACEDONGROUNDMESSAGE_H
#define GAME_CPLACEDONGROUNDMESSAGE_H

#include "game/gtypes.h"

class cPlacedOnGroundMessage {
public:
    virtual void send(void* queue);
};

#endif
