// The secondary base of the physics-SDK implementation: vptr only. getVersionNumber and getInterfaceType are inline
// functions of its own (returning the version 0x64 and the stats interface type 0); getHeapSize is overridden by the SDK. The SDK interface's
// getInterface returns a pointer to it. Size 0x4.
#ifndef PHYSX_NXINTERFACESTATS_H
#define PHYSX_NXINTERFACESTATS_H

#include "physx/px_types.h"

class NxInterfaceStats {
public:
    virtual int getVersionNumber() { return 0x64; }
    virtual int getInterfaceType() { return 0; }
    virtual int getHeapSize(u32*, u32*) = 0;         // both outputs 0, returns 0
};

#endif
