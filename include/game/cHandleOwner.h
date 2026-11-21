// A base of the world objects: owns the handle (cUpdateHandle) in mpOwner. The other
// classes with a cUpdatable base (cUpdateHandle, cCameraPoolEntry) destroy it trivially, so the destructor is not the interface's.
// Its destructor is called by cWorldObject's and by cGlobalScriptEntity's.
#ifndef GAME_CHANDLEOWNER_H
#define GAME_CHANDLEOWNER_H

#include "game/cUpdatable.h"

class cHandleOwner : public cUpdatable {
public:
    cHandleOwner() { mpOwner = 0; }     // inline: cWorldObject's and cGlobalScriptEntity's constructors clear it before the vptrs
    ~cHandleOwner();                    // deletes the handle (not virtual)
    void setHandle(int);                // on makes the handle in the list, off deletes it
    virtual int getUpdateKey();
};

#endif
