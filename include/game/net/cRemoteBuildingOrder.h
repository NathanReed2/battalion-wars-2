// A cRemoteOrder behaviour for a capture point; its update aims the weapon.
// One message handler.
#ifndef GAME_CREMOTEBUILDINGORDER_H
#define GAME_CREMOTEBUILDINGORDER_H

#include "game/gtypes.h"
#include "game/net/cRemoteOrder.h"

class cNetBuildingStateMessage;

extern cMsgClassId gRemoteBuildingOrderMsgClassId;                // handler list of this class (parent: gRemoteOrderMsgClassId, cRemoteOrder's list)

class cRemoteBuildingOrder : public cRemoteOrder {
public:
    cRemoteBuildingOrder(cOrderUnit* owner, int kind);
    virtual ~cRemoteBuildingOrder();
    virtual void* getClassId();
    virtual bool update(f32);

    bool onNetBuildingStateMessage(cNetBuildingStateMessage* msg);          // applies the lobby state, then sets the flag height of a side or hands the target ids on
};

#endif
