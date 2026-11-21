// The update handle of a part: forwards the update and the sort key to it.
#ifndef GAME_CUPDATEHANDLE_H
#define GAME_CUPDATEHANDLE_H

#include "game/cSortedHandleBase.h"
#include "game/cUpdatable.h"

class cUpdateHandle : public cSortedHandleBase, public cUpdatable {
public:
    cUpdateHandle(cUpdatable*);
    virtual ~cUpdateHandle();
    virtual void acceptVisitor();
    virtual int getSortKey() {               // the part's sort key
        return static_cast<cUpdatable*>(mpOwner)->getUpdateKey();
    }
    virtual int onUpdate();
    virtual int getUpdateKey();
};

#endif
