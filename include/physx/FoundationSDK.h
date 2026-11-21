// The foundation object: created once by createFoundationSDK, reference counted, destroyed by the last
// release. The interface it hands out is its secondary base.
#ifndef PHYSX_FOUNDATIONSDK_H
#define PHYSX_FOUNDATIONSDK_H

#include "MSL/internal/va_list.h"
#include "physx/NxArray.h"
#include "physx/NxFoundationSDK.h"

// The primary base: one virtual and the observer array (constructed and destroyed inline).
class FoundationObserver {
public:
    virtual void event(u32) = 0;

  NxArray<int> mObservers;  // 4-byte elements with no destructor
};

namespace NxFoundation {

class FoundationSDK : public FoundationObserver, public NxFoundationSDK {
public:
    FoundationSDK();
    ~FoundationSDK();                        // frees through the SDK allocator
    static void* operator new(unsigned long, int);            // defined in Box.cpp
    static void operator delete(void*);                      // defined inline in Box.cpp

    virtual void event(u32);  // event 2 deletes the object when not in use
    virtual void release();
    virtual void setErrorStream(NxUserOutputStream*);
    virtual NxUserOutputStream* getErrorStream();
    virtual NxUserAllocator* getAllocator();
    virtual int getRemoteDebugger();  // returns 0
    virtual int getLastError();
    virtual int getFirstError();

    // Not virtual: the error reporter's entry. The stream's answer to code 0x6B decides the result
    // (1: sets *ignore; 2: returns 1); every other code goes to the stream's print or reportError.
    int errorImpl(int code, char* file, int line, u8* ignore, char* format, va_list args);

  NxUserOutputStream* mpOutputStream; // the output stream errors go to
  int mErrorCount;  // 0 by the constructor
  int mFirstError;                    // set while 0; getFirstError returns and clears it
  int mLastError;                     // getLastError returns and clears it
  int mRefCount;                      // +1 per createFoundationSDK, -1 per release
  u8 mInUse;                          // 1 by the constructor and createFoundationSDK, 0 by the last release
  u8 pad_2D[3];
};

} // namespace NxFoundation

// The one object, built by createFoundationSDK and released by the interface's release.
extern NxFoundation::FoundationSDK* gPxFoundationSDK;

#endif
