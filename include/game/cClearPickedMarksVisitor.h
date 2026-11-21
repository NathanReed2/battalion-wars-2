// A pool visitor that clears the two low flag bits of every unit of the object list.
#ifndef GAME_CCLEARPICKEDMARKSVISITOR_H
#define GAME_CCLEARPICKEDMARKSVISITOR_H

#include "game/cPoolVisitor.h"

class cClearPickedMarksVisitor : public cPoolVisitor {
public:
    virtual void visit(void*);
};

#endif
