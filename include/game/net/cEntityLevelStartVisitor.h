// Object-manager visitor: calls cEntity's level-start virtual on every entity it is shown.
#ifndef GAME_CENTITYLEVELSTARTVISITOR_H
#define GAME_CENTITYLEVELSTARTVISITOR_H

#include "game/cReflect.h"

class cEntityLevelStartVisitor {
public:
    virtual void visit(cReflect* object);
};

#endif
