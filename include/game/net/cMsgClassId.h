// The message queue's class descriptor that the net objects hand to the message dispatcher:
// a link to the parent class's descriptor and the list of handlers registered for the class.
#ifndef GAME_NET_CMSGCLASSID_H
#define GAME_NET_CMSGCLASSID_H

#include "game/gtypes.h"

class cMsgHandler;
class cMsgTarget;

class cMsgClassId {
public:
    cMsgClassId(cMsgClassId* parent) : mpParent(parent), mpHandlers(0) {}

  cMsgClassId* mpParent;            // the descriptor of the base class (msgQueueDispatch walks up through getOwner)
  cMsgHandler* mpHandlers;          // newest handler first (msgClassPushHandler pushes at the front)
};

extern cMsgClassId gMsgQueueMsgClassId;                // descriptor of the message queue base class
extern cMsgClassId gNetObjectTableMsgClassId;                // descriptor of cNetObjectTable

extern "C" void msgClassPushHandler(cMsgClassId* classId, cMsgHandler* handler);

#endif
