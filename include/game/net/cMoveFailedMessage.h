// Message telling a behaviour that the movement controller could not reach its goal.
#ifndef GAME_CMOVEFAILEDMESSAGE_H
#define GAME_CMOVEFAILEDMESSAGE_H

#include "game/gtypes.h"

class cMoveFailedMessage {
public:
    virtual void dispatch(void* queue);
};

#endif
