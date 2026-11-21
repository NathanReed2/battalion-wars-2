// A behaviour attached to a character: a timed sequence of three
// phases (0, 1, 2) that starts at -1 (mFlags holds the phase here). It handles 15 messages; the node lists are built by the
// static initialiser of cVictoryDanceOrder. Its message class ids are the statics of the message classes.
#ifndef GAME_CVICTORYDANCEORDER_H
#define GAME_CVICTORYDANCEORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"
#include "game/net/cMsgNode.h"

// the 15 message classes of the handler list
class cDamagedMessage;
class cObjectInReachMessage;
class cIncomingProjectileMessage;
class cBoardRequestMessage;
class cPushMessage;
class cFallingMessage;
class cPassengerLeftMessage;
class cEnterCapturePointOrderMessage;
class cFollowWaypointOrderMessage;
class cGoToAreaOrderMessage;
class cEnterVehicleOrderMessage;
class cFollowObjectOrderMessage;
class cAttackTargetOrderMessage;
class cUnusedOrderMessageA;
class cEnemyNotificationEvent;

extern cMsgClassId gVictoryDanceOrderMsgClassId;               // handler list of this class (parent: gOrderMsgClassId, the base class's list)

class cVictoryDanceOrder : public cOrder {
public:
    cVictoryDanceOrder(cOrderUnit* owner, int kind);
    virtual ~cVictoryDanceOrder();
    virtual bool update(f32);                         // the update time is not read
    virtual void* getClassId();
    virtual int getOrderType() const;

    s16 nextPhase(s16 phase);
    void startPhase(s16 phase);                     // (reads mFlags, ignores the argument)
    void onWaiting();
    bool isPhaseOver();                             // inline: the phase's time has come

    // each one passes the message to orderIgnoreMessage (the base's "not handled": returns 0)
    MSG_HANDLER(cVictoryDanceOrder, cDamagedMessage, onMessage)
    MSG_HANDLER(cVictoryDanceOrder, cFallingMessage, onMessage)
    MSG_HANDLER(cVictoryDanceOrder, cFollowObjectOrderMessage, onMessage)
    MSG_HANDLER(cVictoryDanceOrder, cGoToAreaOrderMessage, onMessage)
    MSG_HANDLER(cVictoryDanceOrder, cFollowWaypointOrderMessage, onMessage)
    MSG_HANDLER(cVictoryDanceOrder, cEnterVehicleOrderMessage, onMessage)
    MSG_HANDLER(cVictoryDanceOrder, cEnterCapturePointOrderMessage, onMessage)
    MSG_HANDLER(cVictoryDanceOrder, cAttackTargetOrderMessage, onMessage)
    MSG_HANDLER(cVictoryDanceOrder, cIncomingProjectileMessage, onMessage)
    MSG_HANDLER(cVictoryDanceOrder, cPushMessage, onMessage)
    MSG_HANDLER(cVictoryDanceOrder, cObjectInReachMessage, onMessage)
    MSG_HANDLER(cVictoryDanceOrder, cUnusedOrderMessageA, onMessage)
    MSG_HANDLER(cVictoryDanceOrder, cEnemyNotificationEvent, onMessage)
    MSG_HANDLER(cVictoryDanceOrder, cPassengerLeftMessage, onMessage)
    MSG_HANDLER(cVictoryDanceOrder, cBoardRequestMessage, onMessage)
};

#endif
