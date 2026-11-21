// Message class with vtable and no data.
#ifndef GAME_CDROWNINGMESSAGE_H
#define GAME_CDROWNINGMESSAGE_H

#include "game/gtypes.h"

class cDrowningMessage {
public:
    virtual void send(void* queue);         // msgQueueDispatch with the type id
};

#endif
