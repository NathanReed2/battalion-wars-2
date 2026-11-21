// cAerialStrafeAttackOrder: another attack run of the
// aerial attack order cAerialAttackOrder; the update flies the strafe run.
#ifndef GAME_CAERIALSTRAFEATTACKORDER_H
#define GAME_CAERIALSTRAFEATTACKORDER_H

#include "game/gtypes.h"
#include "game/net/cAerialAttackOrder.h"

extern cMsgClassId gAerialStrafeAttackOrderMsgClassId;                // handler list of this class (parent gAerialAttackOrderMsgClassId)

// the side the aircraft strafes to (picked at random by the update)
enum eStrafeSide { STRAFE_RIGHT, STRAFE_LEFT, STRAFE_NONE };

class cAerialStrafeAttackOrder : public cAerialAttackOrder {
public:
    cAerialStrafeAttackOrder(cOrderUnit*, int, cReflect*, f32);   // (owner, kind, target, time)
    virtual ~cAerialStrafeAttackOrder();
    virtual void* getClassId();
    virtual bool update(f32);

    bool onMessage(const cAerialManoeuvreOrderMessage* msg);

    eStrafeSide mSide;                   // the constructor stores STRAFE_NONE
    f32 mStrafeChangeTimer;                          // the constructor clears it
};

#endif
