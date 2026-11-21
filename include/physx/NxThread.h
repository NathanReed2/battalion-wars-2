// NxThread: the base of the two worker classes (PhysicsThread and NpInternalThread).
#ifndef PHYSX_NXTHREAD_H
#define PHYSX_NXTHREAD_H

#include "physx/px_types.h"

class NxThread {
public:
    NxThread();
    virtual ~NxThread();
    virtual void execute();     // empty; the derived classes run their loops here
    virtual int setAffinityMask();      // returns 0
};

#endif
