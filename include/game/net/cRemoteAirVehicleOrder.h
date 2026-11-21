// A cRemoteMovingUnitOrder behaviour that
// moves its unit along a cubic curve and turns it by a rotation interpolation; followMotionCurve starts the move, the handler of cNetAirVehicleMotionMessage
// fits a new curve and turn to a transform from another machine. Two message handlers.
#ifndef GAME_CREMOTEAIRVEHICLEORDER_H
#define GAME_CREMOTEAIRVEHICLEORDER_H

#include "game/gtypes.h"
#include "game/cCubicCurve.h"
#include "game/sQuatInterp.h"
#include "game/net/cRemoteMovingUnitOrder.h"
#include "game/net/cMsgNode.h"

class cNetAirVehicleMotionMessage;
class cNetAirVehicleStateMessage;

extern cMsgClassId gRemoteAirVehicleOrderMsgClassId;                // handler list of this class (parent: gRemoteMovingUnitOrderMsgClassId, cRemoteMovingUnitOrder's list)

class cRemoteAirVehicleOrder : public cRemoteMovingUnitOrder {
public:
    cRemoteAirVehicleOrder(cOrderUnit* owner, int kind);
    virtual ~cRemoteAirVehicleOrder() {}
    virtual void* getClassId();
    virtual void followMotionCurve();
    virtual void holdStill();                            // empty

    MSG_HANDLER(cRemoteAirVehicleOrder, cNetAirVehicleMotionMessage, onNetAirVehicleMotionMessage)
    MSG_HANDLER(cRemoteAirVehicleOrder, const cNetAirVehicleStateMessage, onNetAirVehicleStateMessage)     // takes the lobby state, hands the target ids on and sets two values of the unit

  u8 pad_84[4];
  cCubicCurve mCurve;                  // evaluate it by time (positionAt, velocityAt)
  sQuatInterp mTurn;
};

#endif
