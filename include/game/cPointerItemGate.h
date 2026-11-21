// The controller item gate of cControllerStateSets's set.
#ifndef GAME_CPOINTERITEMGATE_H
#define GAME_CPOINTERITEMGATE_H

#include "game/cControllerItemGate.h"

class cPointerItemGate : public cControllerItemGate {
public:
    virtual int isOpen(cPlayerController* controller);
    virtual void updateLookArea(cPlayerController* controller);
    virtual void getPointer(cPlayerController* controller, sVec2* point);
    virtual void updateAimPoint(cPlayerController* controller);
    virtual void updateLockTarget(cPlayerController* controller);
};

#endif
