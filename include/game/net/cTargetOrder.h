// cTargetOrder: the base of the
// orders that act on a target object with the unit's weapon (cAerialAttackOrder and cAttackOrder); the update is left to the derived
// classes.
#ifndef GAME_CTARGETORDER_H
#define GAME_CTARGETORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"

class cCapturePoint;
class cAttachedWeapon;
struct sUnitScanQuery;

class cTargetOrder : public cOrder {
public:
    cTargetOrder(cOrderUnit*, int, cReflect*);                       // (owner, kind, target)
    virtual void onReplaced();                                            // forgets the weapon's target
    virtual ~cTargetOrder();
    virtual void onTargetSwapped(cReflect*, cReflect*, bool);                   // the bool replaces mbCommanded while it is set
    virtual bool isPlayerCommanded();                                            // returns mbCommanded
    virtual int getMarkerState() const;
    virtual int getLinkGroup();
    virtual int getOrderType() const;
    virtual int sendOrderTo(cWorldObject*) const;                     // the receiver of the order message
    virtual bool refreshTarget(void*, cAttachedWeapon*);                         // refreshes the target (the weapon is the argument; the first one is not read); true while the target is usable
    virtual cReflect* chooseTarget(int, cReflect*, cAttachedWeapon*, int);      // the constructor calls it (0, target, weapon, 2); 0 when no target is found
    virtual f32 updateRangeState(cAttachedWeapon*, const sVector4*, f32);           // (weapon, position, extra range): sets mFlags by the distance to the second target / the position
    virtual void filterTargetsByRange(sUnitScanQuery*, cOrderUnit**, cAttachedWeapon*);    // drops the units of the query's list A (and the unit in *target) that are farther from the second target than the weapon's range
    virtual bool endWithReason(const char*);                                  // ends the order, the argument is the logged reason; returns 0

  sTargetRef mTarget50;
  u8 pad_74[4];
  sVector4 mTargetStartPosition;                                     // the constructor copies the target's position here
  u8 mbRetargeted;                                           // the constructor clears it
  u8 pad_89[3];
  cCapturePoint* mpCapturePoint;                       // the constructor stores the target when it is one
  bool mbCommanded;                                          // isPlayerCommanded returns it; onTargetSwapped replaces it while it is set
  u8 mbGuardResponse;                                           // getMarkerState tests it (== 1)
  u8 mCarrier;                                         // the constructor sets it for a cUnitCarrier target
  u8 pad_93;
  cOrderUnit* mpCommander;                                   // a unit: its life, type, position and info are read
  f32 mFutileTime;                                     // the time spent unable to reach or hurt the target: aborts the order once it exceeds 3.0, cAttackOrder::update after 2.0 (cannot reach) / 5.0 (ineffective)
};

extern "C" void orderSetSecondTarget(cTargetOrder*, cReflect*, f32);

extern "C" {
int targetOrderCanWeaponHitTarget(cTargetOrder* order, cAttachedWeapon* weapon);  // (cTargetOrder.cpp)
}

#endif
