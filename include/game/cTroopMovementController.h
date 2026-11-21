// The movement controller of a troop.
#ifndef GAME_CTROOPMOVEMENTCONTROLLER_H
#define GAME_CTROOPMOVEMENTCONTROLLER_H

#include "game/cCharacterMovementController.h"

class cTroopMovementController : public cCharacterMovementController {
public:
    cTroopMovementController(cUnit* owner);
    ~cTroopMovementController();
    virtual void updateGroundContact();
    virtual f32 getMinSlopeNormalY();
    virtual void standOnGround();
    virtual void probeGround();
    virtual void touchCharacterBox(cMovingUnit* other, sContactRecord* contact, f32 distanceSquared, int push, int test);
};

#endif
