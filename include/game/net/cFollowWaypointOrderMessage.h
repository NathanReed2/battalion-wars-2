// Event class with vtable: dispatch() hands the event to the listeners, create() builds its handler object.
#ifndef GAME_CFOLLOWWAYPOINTORDERMESSAGE_H
#define GAME_CFOLLOWWAYPOINTORDERMESSAGE_H

#include "game/net/cOrderMessage.h"
#include "game/sVector4.h"

class cWaypoint;

class cFollowWaypointOrderMessage : public cOrderMessage {
public:
    cFollowWaypointOrderMessage();
    virtual void dispatch(void* listeners);
    virtual void* create(cOrderUnit* unit, void* parent) const;

  u8 pad_13;
  cWaypoint* mpWaypoint;       // FollowWaypoint stores the waypoint object here; create passes it on
  sVector4 mPos;
  f32 mScale;
  bool mbLinkable;
};

#endif
