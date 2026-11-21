// The interaction states that target what the aim finds: the stick's and controller set 1's.
#ifndef GAME_CSTICKINTERACTIONSTATE_H
#define GAME_CSTICKINTERACTIONSTATE_H

#include "game/cInteractionState.h"

class cStickInteractionState : public cInteractionState {
public:
    virtual int isCommandPressed(sInteraction*);
    virtual void releaseCursorEntity(sInteraction*);
    virtual int getFollowOrderMode(sInteraction*);
};

#endif
