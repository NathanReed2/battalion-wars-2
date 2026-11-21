// A command on a unit that steers it through the unit's movement controller.
#ifndef GAME_CUNITMOVEMENTCOMMAND_H
#define GAME_CUNITMOVEMENTCOMMAND_H

#include "game/cUnit.h"

struct sVector4;

class cUnitMovementCommand {
public:
    cUnitMovementCommand(cUnit* owner);
    virtual ~cUnitMovementCommand() {}

  cUnit* mpOwner;
};

extern "C" {
int unitFacePosition(cUnitMovementCommand* self, const sVector4* position, f32 value);
}

#endif
