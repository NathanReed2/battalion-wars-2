// The message handler base, apart from cMsgClassId.
#ifndef GAME_NET_CMSGHANDLER_H
#define GAME_NET_CMSGHANDLER_H

#include "game/net/cMsgClassId.h"

// A registered handler of one message type: invoked with the receiving object and the message.
class cMsgHandler {
public:
    cMsgHandler(int typeId) : mTypeId(typeId), mpNext(0) {}
#ifdef CMSGHANDLER_INVOKE_DECLARED
    virtual bool invoke(cMsgTarget* target, void* message);
#else
    virtual bool invoke(cMsgTarget* target, void* message) = 0;   // pure
#endif

  int mTypeId;                     // the message class's type id (cMsgQueue.h)
  cMsgHandler* mpNext;             // next handler of the same class
};

#endif
