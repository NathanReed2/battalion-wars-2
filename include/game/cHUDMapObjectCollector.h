// The visitor that collects objects for the map component.
#ifndef GAME_CHUDMAPOBJECTCOLLECTOR_H
#define GAME_CHUDMAPOBJECTCOLLECTOR_H

#include "game/gtypes.h"
#include "game/cPoolVisitor.h"

class cHUDMap;

class cHUDMapObjectCollector : public cPoolVisitor {
public:
    cHUDMapObjectCollector(cHUDMap* owner);              // clears the owner's collection
    virtual void visit(void* part);                 // appends the part to the owner's collection (at most 256)

  cHUDMap* mpOwner;
};

#endif
