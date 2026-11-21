// A command on a unit that works on the unit's animation controller.
#ifndef GAME_CUNITANIMATIONCOMMAND_H
#define GAME_CUNITANIMATIONCOMMAND_H

#include "game/cUnit.h"

class cUnitAnimationCommand {
public:
    cUnitAnimationCommand(cUnit* owner);
    virtual ~cUnitAnimationCommand() {}

  cUnit* mpOwner;
};

extern "C" {
int unitPlayAnimation(void* block, u32 value);  // sets the animation state of a block (cHillSlideOrder.h)
}

#endif
