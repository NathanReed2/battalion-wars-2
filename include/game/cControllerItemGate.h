// The base of the four controller item gates (cStickItemGate, cPointerItemGate, cControllerSet2ItemGate, cControllerSet1ItemGate; no
// data members): what the current controller state set gives the controller.
#ifndef GAME_CCONTROLLERITEMGATE_H
#define GAME_CCONTROLLERITEMGATE_H

#include "game/gtypes.h"

class cPlayerController;
struct sVector4;
struct sVec2;

// isOpen is asked first: while it answers nonzero every controller item is usable; getAimPoint gives the
// point the aim follows, which is handed to adjustAimPoint
class cControllerItemGate {
public:
    virtual int isOpen(cPlayerController* controller);
    virtual int getAimPoint(cPlayerController* controller, sVector4* point, int flag);
    virtual void updateAim(cPlayerController* controller);                                // while no menu is open
    virtual void select(cPlayerController* controller);                              // then mActive is set
    virtual void deselect(cPlayerController* controller);                            // then mActive is cleared
    virtual void updateSelection(cPlayerController* controller);                                // each update
    virtual int keepsLookAxes(cPlayerController* controller);                                 // nonzero keeps the look axes
    virtual void updateLookArea(cPlayerController* controller) = 0;                            // before the look area is set
    virtual void getPointer(cPlayerController* controller, sVec2* point) = 0;        // the pointer in 640 x 480
    virtual void updateCursorCommands(cPlayerController* controller);                                // empty
    virtual void issueCursorCommands(cPlayerController* controller);                                // empty
    virtual void adjustAimPoint(cPlayerController* controller, sVector4* point);     // empty
    virtual void updateAimPoint(cPlayerController* controller);
    virtual void updateLockTarget(cPlayerController* controller);
};

#endif
