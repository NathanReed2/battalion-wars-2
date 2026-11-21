// The controller item gate of cControllerStateSets's set: the aim follows the
// aimed object while mbAimLocked is set; the pointer stays at the screen centre.
#ifndef GAME_CSTICKITEMGATE_H
#define GAME_CSTICKITEMGATE_H

#include "game/cControllerItemGate.h"

class cStickItemGate : public cControllerItemGate {
public:
    virtual int isOpen(cPlayerController* controller);
    virtual int getAimPoint(cPlayerController* controller, sVector4* point, int flag);
    virtual void updateLookArea(cPlayerController* controller);
    virtual void getPointer(cPlayerController* controller, sVec2* point);
    virtual void adjustAimPoint(cPlayerController* controller, sVector4* point);
    virtual void updateAimPoint(cPlayerController* controller);
    virtual void updateLockTarget(cPlayerController* controller);
};

#endif
