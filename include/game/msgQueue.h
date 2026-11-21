// The functions of msgQueue.cpp that other files call.
#ifndef GAME_MSGQUEUE_H
#define GAME_MSGQUEUE_H

#include "game/gtypes.h"

class cMsgClassId;
class cMsgHandler;

extern "C" {
bool msgQueueFindNextHandler(void*, u32 typeId, cMsgClassId** pClass, cMsgHandler** pHandler);
// cNetMessages: posts a message to a queue under its type id
void msgQueueDispatch(void* queue, void* msg, int typeId);
}

#endif
