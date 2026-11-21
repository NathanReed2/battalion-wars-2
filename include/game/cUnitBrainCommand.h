// A command object that keeps its unit; cUnitBrain builds one.
#ifndef GAME_CUNITBRAINCOMMAND_H
#define GAME_CUNITBRAINCOMMAND_H

#include "game/gtypes.h"

class cUnit;

class cUnitBrainCommand {
public:
    cUnitBrainCommand(cUnit* owner);
    virtual ~cUnitBrainCommand();

  cUnit* mpOwner;
};

#endif
