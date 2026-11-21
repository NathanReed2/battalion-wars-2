// The controller item gate of cControllerStateSets's set: the base's gate with the
// look area copied from mLookArea194C and the pointer as read.
#ifndef GAME_CCONTROLLERSET2ITEMGATE_H
#define GAME_CCONTROLLERSET2ITEMGATE_H

#include "game/cControllerItemGate.h"

class cControllerSet2ItemGate : public cControllerItemGate {
public:
    virtual void updateLookArea(cPlayerController* controller);
    virtual void getPointer(cPlayerController* controller, sVec2* point);
};

#endif
