// Message class, no fields: sent to a unit standing where the
// path world refuses (pathWorldTestTileFlag4); cGoToAreaOrder handles it.
#ifndef GAME_COUTOFBOUNDSMESSAGE_H
#define GAME_COUTOFBOUNDSMESSAGE_H

#include "game/gtypes.h"

class cOutOfBoundsMessage {
public:
    virtual void send(void* queue);
};

#endif
