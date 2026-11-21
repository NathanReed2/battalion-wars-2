// cAerialFlybyAttackOrder: the first of the aerial attack
// orders' attack runs: mRunState is its state (0 approaches, 1 flies at the position kept in mFlyOutPoint).
#ifndef GAME_CAERIALFLYBYATTACKORDER_H
#define GAME_CAERIALFLYBYATTACKORDER_H

#include "game/gtypes.h"
#include "game/net/cAerialAttackOrder.h"

extern cMsgClassId gAerialFlybyAttackOrderMsgClassId;                // handler list of this class (parent gAerialAttackOrderMsgClassId)

class cAerialFlybyAttackOrder : public cAerialAttackOrder {
public:
    cAerialFlybyAttackOrder(cOrderUnit*, int, cReflect*, f32);   // (owner, kind, target, time)
    virtual ~cAerialFlybyAttackOrder();
    virtual void* getClassId();
    virtual bool update(f32);

    bool onMessage(const cAerialManoeuvreOrderMessage* msg);

    s32 mRunState;                       // the state: the constructor clears it; clears it when the aircraft has arrived
    u8 pad_A4[4];
    sVector4 mFlyOutPoint;               // the position the aircraft flies to
    u8 mOverTarget;                      // a falling bomb's run: set once the aircraft is over the target; the constructor clears it
    u8 mNewLeg;                          // the next run gives the aircraft a new destination; the constructor sets it, sets it again
    u8 pad_BA[6];
};

extern "C" {
bool aerialFlybyAttackUpdateRun(cAerialFlybyAttackOrder*);                    // state 0
void aerialFlybyPickFlyOutPoint(cAerialFlybyAttackOrder*);                    // state 0 arrived: the fly-out point into mFlyOutPoint
bool aerialFlybyFlyOut(cAerialFlybyAttackOrder*);                    // state 1
}

#endif
