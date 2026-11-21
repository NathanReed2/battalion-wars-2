// The order of a capture point: a
// cBuildingGuardOrder that hands the unit it was ordered for to the capture point and passes messages on to
// the units in the owner's seats.
#ifndef GAME_CCAPTUREPOINTORDER_H
#define GAME_CCAPTUREPOINTORDER_H

#include "game/gtypes.h"
#include "game/net/cBuildingGuardOrder.h"
#include "game/net/cMsgNode.h"

class cEnemyNotificationMessage;

extern cMsgClassId gCapturePointOrderMsgClassId;                // handler list of this class (parent: gBuildingGuardOrderMsgClassId)

class cCapturePointOrder : public cBuildingGuardOrder {
public:
    cCapturePointOrder(cOrderUnit*, cOrderUnit*);           // the owner, the unit it was ordered for
    virtual ~cCapturePointOrder();
    virtual void* getClassId();
    virtual bool update(f32);

    MSG_HANDLER(cCapturePointOrder, cPassengerEnteredMessage, onPassengerEnteredMessage)
    MSG_HANDLER(cCapturePointOrder, cIncomingProjectileMessage, onIncomingProjectileMessage)
    MSG_HANDLER(cCapturePointOrder, cEnemyNotificationMessage, onEnemyNotificationMessage)
};

#endif
