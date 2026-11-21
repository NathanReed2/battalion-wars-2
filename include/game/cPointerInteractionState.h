// An interaction state.
#ifndef GAME_CPOINTERINTERACTIONSTATE_H
#define GAME_CPOINTERINTERACTIONSTATE_H

#include "game/cInteractionState.h"

class cPointerInteractionState : public cInteractionState {
public:
    virtual int isTargetAllied(sInteraction*);
    virtual cOrderUnit* getTargetObject(sInteraction*);
};

#endif
