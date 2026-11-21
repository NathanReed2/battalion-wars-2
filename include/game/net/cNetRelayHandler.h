// Handler record of one message class of the net object table: the table's relay method (a pointer to member) invoked when the
// dispatcher (msgQueueDispatch) finds a message of the class's type id for an object of class cNetObjectTable. The record registers
// itself in the class descriptor gNetObjectTableMsgClassId. The ten instances are statics of cNetObjectTable.
#ifndef GAME_CNETRELAYHANDLER_H
#define GAME_CNETRELAYHANDLER_H

#include "game/gtypes.h"
#include "game/net/cMsgHandler.h"

class cNetObjectTable;
class cMsgTarget;

template <class Msg>
class cNetRelayHandler : public cMsgHandler {
public:
    typedef bool (cNetObjectTable::*Relay)(Msg&);

    cNetRelayHandler(Relay relay) : cMsgHandler(Msg::typeId()), mRelay(relay) { msgClassPushHandler(&gNetObjectTableMsgClassId, this); }

    virtual bool invoke(cMsgTarget* target, void* message)
    {
        return (static_cast<cNetObjectTable*>(target)->*mRelay)(*static_cast<Msg*>(message));
    }

  Relay mRelay;
};

#endif
