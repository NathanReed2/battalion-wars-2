// The foundation interface (NxFoundationSDK): a secondary base of the foundation object; the foundation
// creation function returns a pointer to it.
#ifndef PHYSX_NXFOUNDATIONSDK_H
#define PHYSX_NXFOUNDATIONSDK_H

#include "physx/px_types.h"

class NxUserAllocator;
class NxUserOutputStream;

class NxFoundationSDK {
public:
    virtual void release() = 0;
    virtual void setErrorStream(NxUserOutputStream*) = 0;
    virtual NxUserOutputStream* getErrorStream() = 0;
    virtual int getLastError() = 0;              // last error code
    virtual int getFirstError() = 0;             // first error code
    virtual NxUserAllocator* getAllocator() = 0;
    virtual int getRemoteDebugger() = 0;                     // returns 0
};

#endif
