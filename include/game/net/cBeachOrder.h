// A behaviour of cMoveToTargetOrder that walks its owner to a destination
// on the shore (cIdleOrder base).
#ifndef GAME_CBEACHORDER_H
#define GAME_CBEACHORDER_H

#include "game/gtypes.h"
#include "game/net/cMoveToTargetOrder.h"
#include "game/cWaterVehicle.h"

class cBeachOrder : public cMoveToTargetOrder {
public:
    cBeachOrder(cOrderUnit*, f32, f32, const sVector4*, bool);   // (owner, heading, target radius, destination, unload passengers)
    virtual ~cBeachOrder();
    virtual bool update(f32);
    virtual void onReplaced();                                // clears the owner's beached byte (as the destructor does)
    void clearBeached() { reinterpret_cast<cWaterVehicle*>(mpOwner)->mbBeached = 0; }
    virtual int allowsPassingAttacks();
    virtual int getMarkerState() const;
    virtual int getOrderType() const;
    virtual bool onReachedTarget();

  u8 mbUnloadPassengers;                               // the ctor's last argument
  u8 pad_5E[2];
  sVector4 mHeadingDirection;                         // the ctor copies gAxisZ; update scales it by 30.0 and rotates it
  sVector4 mDestination;                         // the ctor's position argument; onReachedTarget hands it to targetRefSetPosition
  u8 mbShoreFound;                               // 0 in the ctor, 1 once the unit is 0.1 above the terrain
  u8 pad_81[3];
  f32 mHeading;                              // the constructor's heading argument
  f32 mTargetRadius;                              // onReachedTarget passes it as the radius of the target
  s32 mState;                              // state: 0 in the ctor; update switches on it (0..4), onReachedTarget sets 1
};

#endif
