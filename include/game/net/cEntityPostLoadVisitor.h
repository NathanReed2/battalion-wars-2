// Object-manager visitor: calls cEntity's post-load virtual on every entity it is shown.
#ifndef GAME_CENTITYPOSTLOADVISITOR_H
#define GAME_CENTITYPOSTLOADVISITOR_H

#include "game/cReflect.h"

class cEntityPostLoadVisitor {
public:
    virtual void visit(cReflect* object);
};

#endif
