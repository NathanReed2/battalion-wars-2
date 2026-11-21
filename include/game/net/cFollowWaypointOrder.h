// An entity behaviour that walks to a waypoint. The order
// FollowWaypoint (cFollowWaypointOrderMessage, with StopAndGuard's cStopAndGuardOrderMessage when there is no waypoint) creates it and is built back
// from it by sendOrderTo.
#ifndef GAME_CFOLLOWWAYPOINTORDER_H
#define GAME_CFOLLOWWAYPOINTORDER_H

#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/net/cOrder.h"

class cWaypoint;

class cFollowWaypointOrder : public cOrder {
public:
    cFollowWaypointOrder(cOrderUnit*, int, cWaypoint*, const sVector4*, f32);     // (owner, kind, target, offset, radius)
    virtual ~cFollowWaypointOrder();
    virtual bool update(f32);
    virtual int isFollowingWaypoints();
    virtual int getLinkGroup();
    virtual int getOrderType() const;
    virtual int isDefensive() const;
    virtual int sendOrderTo(cWorldObject*) const;
    virtual bool isLinkable();
    virtual sActionData* getActionData() const;
    virtual int isLeaveTimePending();                                     // the arrival delay has not run out
    virtual void setLinkable(bool value);
    virtual int isWaypointOrder();

    void updateArrival(f32);                                // the frame time is passed and not read
    f32 getHeight();                                        // not in the vtable (cAirVehiclePhysics calls it)

  cWaypoint* mpTarget;
  f32 mRadius;                                 // the radius argument of the constructor
  u8 mArrived;
  u8 mWaiting;
  u8 pad_5A[2];
  f32 mLeaveTime;                              // game time at which the unit goes on to the next waypoint
  bool mbLinkable;                                 // setLinkable sets it, isLinkable returns it
  u8 pad_61;
  u8 mbFinished;
  u8 pad_63[5];
  sVector4 mGoalPosition;                      // the waypoint's position (sendOrderTo sends it as the order's)
  sTargetRef mOwnerGoal;                     // the unit's own position and range
  u8 pad_9C[4];
};

#endif
