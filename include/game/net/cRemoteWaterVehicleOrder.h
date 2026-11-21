// A cRemoteSurfaceVehicleOrder behaviour for a submarine; it replaces followMotionCurve.
// One message handler.
#ifndef GAME_CREMOTEWATERVEHICLEORDER_H
#define GAME_CREMOTEWATERVEHICLEORDER_H

#include "game/gtypes.h"
#include "game/net/cRemoteSurfaceVehicleOrder.h"

class cNetWaterVehicleStateMessage;

extern cMsgClassId gRemoteWaterVehicleOrderMsgClassId;                // handler list of this class (parent: gRemoteSurfaceVehicleOrderMsgClassId, cRemoteSurfaceVehicleOrder's list)

class cRemoteWaterVehicleOrder : public cRemoteSurfaceVehicleOrder {
public:
    cRemoteWaterVehicleOrder(cOrderUnit* owner, int kind);
    virtual ~cRemoteWaterVehicleOrder();
    virtual void* getClassId();
    virtual void followMotionCurve();                            // the base's step, then the dive or surfacing over mDiveTime

    bool onNetWaterVehicleStateMessage(cNetWaterVehicleStateMessage* msg);          // applies the lobby state, restarts the float state when the flag byte changes, hands the second byte to the owner

  u8 mbDive;                         // a float of the owner was above 0.9 (constructor), later the message's flag byte
  f32 mDiveStartDepth;                        // that float
  f32 mDiveStartTime;                        // 0.0 in the constructor, the game time when the flag changes
  u8 pad_14C[4];
};

#endif
