// The order a building with seats and no player creates (cBuilding::createDefaultOrder). A cGuardPositionOrder
// that runs the base update only while the owner holds; base of cCapturePointOrder.
#ifndef GAME_CBUILDINGGUARDORDER_H
#define GAME_CBUILDINGGUARDORDER_H

#include "game/gtypes.h"
#include "game/net/cGuardPositionOrder.h"
#include "game/net/cMsgNode.h"

class cIncomingProjectileMessage;
class cPassengerEnteredMessage;

extern cMsgClassId gBuildingGuardOrderMsgClassId;                // handler list of this class (parent: gOrderMsgClassId, the base class's list)

class cBuildingGuardOrder : public cGuardPositionOrder {
public:
    cBuildingGuardOrder(cOrderUnit*);                       // the owner
    virtual ~cBuildingGuardOrder() {}
    virtual void* getClassId();
    virtual bool update(f32);

    MSG_HANDLER(cBuildingGuardOrder, cPassengerEnteredMessage, onPassengerEnteredMessage)
    MSG_HANDLER(cBuildingGuardOrder, cIncomingProjectileMessage, onIncomingProjectileMessage)
};

#endif
