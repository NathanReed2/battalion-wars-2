// cAerialAttackOrder: the order of a bombing aircraft. Its derived classes do the attack runs.
#ifndef GAME_CAERIALATTACKORDER_H
#define GAME_CAERIALATTACKORDER_H

#include "game/gtypes.h"
#include "game/net/cTargetOrder.h"

class cAerialManoeuvreOrderMessage;
class cAttachedWeapon;
struct sActionData;

extern cMsgClassId gAerialAttackOrderMsgClassId;                // handler list of this class (parent gOrderMsgClassId)

class cAerialAttackOrder : public cTargetOrder {
public:
    cAerialAttackOrder(cOrderUnit*, int, cReflect*, f32);   // (owner, kind, target, time: how long the order may last)
    virtual bool update(f32);
    virtual ~cAerialAttackOrder();
    virtual void* getClassId();
    virtual sActionData* getActionData() const;              // the action data by whether the target is within 60 units

    bool onMessage(const cAerialManoeuvreOrderMessage* msg);              // the only message the class handles

  f32 mEndTime;                        // the constructor stores time + the clock (orderGetTime); the runs end once the clock reaches it
};

extern "C" {
bool orderRefreshWeaponTarget(cAerialAttackOrder*);
bool orderIsPositionInWeaponReach(cAerialAttackOrder*, const sVector4*);
void orderStartNextAttackRun(cAerialAttackOrder*);
bool aerialAttackTryFire(cAerialAttackOrder*, cAttachedWeapon* weapon, cReflect* target);   // whether the weapon fires at the target now
bool bomberAimAtPoint(cAerialAttackOrder*, cAttachedWeapon* weapon, sVector4* aim);  // the bomber's heading and pitch fit the aim
}

#endif
