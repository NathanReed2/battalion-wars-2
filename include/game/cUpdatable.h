// Interface (vptr, owner): a second base of many world classes.
#ifndef GAME_CUPDATABLE_H
#define GAME_CUPDATABLE_H

#include "game/gtypes.h"

class cUpdatable {
public:
    virtual int onUpdate() = 0;
    virtual void postPhysicsUpdate();              // empty
    virtual int getUpdateKey() = 0;           // type code in bits 28-31

  void* mpOwner;            // the handle (cUpdateHandle); in the handle itself: the part it forwards the update to
};

#endif
