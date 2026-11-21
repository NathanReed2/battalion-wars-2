// A cRemoteGroundUnitOrder behaviour that aims the unit's weapon (update) and places the unit on its curve (followMotionCurve)
// or keeps it still (holdStill). One message handler.
#ifndef GAME_CREMOTESURFACEVEHICLEORDER_H
#define GAME_CREMOTESURFACEVEHICLEORDER_H

#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/net/cRemoteGroundUnitOrder.h"

class cNetSurfaceVehicleStateMessage;
class cNetGroundVehicleStateMessage;

extern cMsgClassId gRemoteSurfaceVehicleOrderMsgClassId;                // handler list of this class (parent: gRemoteGroundUnitOrderMsgClassId, cRemoteGroundUnitOrder's list)

class cRemoteSurfaceVehicleOrder : public cRemoteGroundUnitOrder {
public:
    cRemoteSurfaceVehicleOrder(cOrderUnit* owner, int kind);
    virtual void* getClassId();
    virtual ~cRemoteSurfaceVehicleOrder() {}
    virtual bool update(f32);
    virtual int getOrderType() const;
    virtual void followMotionCurve();
    virtual void holdStill();

    void applySurfaceVehicleState(const cNetSurfaceVehicleStateMessage* msg); // applies the lobby state, stores the message's aim yaw, hands its target ids on and sets a surface vehicle's byte
    bool onNetGroundVehicleStateMessage(cNetGroundVehicleStateMessage* msg);

  f32 mHeading;                        // heading: unitGetHeadingAngle of the owner in the constructor, followMotionCurve sets it from the turn range
  u8 pad_12C[4];
  sVector4 mLastClearPosition;                   // the owner's position in the constructor; followMotionCurve sets it to the curve's position when isClear
};

#endif
