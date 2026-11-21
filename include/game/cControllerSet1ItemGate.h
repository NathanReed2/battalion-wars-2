// The controller item gate of cControllerStateSets's set: selecting activates the
// HUD's selection.
#ifndef GAME_CCONTROLLERSET1ITEMGATE_H
#define GAME_CCONTROLLERSET1ITEMGATE_H

#include "game/cControllerItemGate.h"

class cControllerSet1ItemGate : public cControllerItemGate {
public:
    virtual void select(cPlayerController* controller);
    virtual void deselect(cPlayerController* controller);
    virtual void updateSelection(cPlayerController* controller);
    virtual void updateLookArea(cPlayerController* controller);
    virtual void getPointer(cPlayerController* controller, sVec2* point);
    virtual void updateCursorCommands(cPlayerController* controller);
    virtual void issueCursorCommands(cPlayerController* controller);
};

#endif
