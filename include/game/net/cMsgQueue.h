// The per-object message dispatcher of a net object.
#ifndef GAME_NET_CMSGQUEUE_H
#define GAME_NET_CMSGQUEUE_H

#include "game/gtypes.h"
#include "game/net/cNetObjectMessage.h"           // msgQueueDispatch, gNetTypeCounter
#include "game/net/cMsgTarget.h"

class cNetObjectMessage;

// The message queue base of cWorldObject.
typedef cMsgTarget cMsgQueue;

// The dispatch slot of an object message: the class gets its type id on first use.
#define NET_MSG_DISPATCH()                                                      static int typeId()                                                         {                                                                               static int sTypeId = ++gNetTypeCounter;                                        return sTypeId;                                                         }                                                                           virtual void dispatch(cMsgQueue* queue)                                     {                                                                               msgQueueDispatch(queue, this, typeId());                                     }

#endif
