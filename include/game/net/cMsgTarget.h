// The small base class of the game's typed objects: a trivial destructor,
// the class descriptor and the owner (null).
#ifndef GAME_CMSGTARGET_H
#define GAME_CMSGTARGET_H

#include "game/gtypes.h"
#include "game/net/cMsgClassId.h"

// It is cMsgQueue: cWorldObject's inner base; msgQueueDispatch
// calls getClassId and walks up through getOwner.
class cMsgTarget {
public:
    virtual ~cMsgTarget() {}                               // the world objects' tables hold a thunk to their own destructor
    virtual void* getClassId() { return &gMsgQueueMsgClassId; }
    virtual void* getOwner() { return 0; }                   // no owner, the end of the descriptor chain
};

#endif
