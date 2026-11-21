// A behaviour of a ground vehicle leaving a carrier:
// a countdown that plays a direction on the owner's animation block until it runs out.
#ifndef GAME_CDRIVEOFFCARRIERORDER_H
#define GAME_CDRIVEOFFCARRIERORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"

// The unit's flag that it is driving off a carrier: set by cDriveOffCarrierOrder's constructor and cleared by its destructor.
struct sSurfaceDriveState {
  u8 pad_000[0x3A4];
  u8 mbDrivingOffCarrier;
  u8 mbOnCarrier;                    // cRemoteSurfaceVehicleOrder stores the byte of its lobby message here for a surface vehicle
};

class cDriveOffCarrierOrder : public cOrder {
public:
    cDriveOffCarrierOrder(cOrderUnit* owner, cOrderUnit* target);
    virtual ~cDriveOffCarrierOrder();
    virtual bool update(f32);
    virtual int getOrderType() const;
    virtual f32 getRequestedHeight(sActionQuery* query, sVector4* up);                            // how far the point is in front of the target's zone; up = the direction to approach

  f32 mDistanceLeft;                          // the countdown: 3 * the target's model radius, between 10 and 20
  cOrderUnit* mpTarget;
  f32 mStartHeight;                          // the owner's height (mPosition.y) when it started
  u8 pad_5C[4];
};

#endif
