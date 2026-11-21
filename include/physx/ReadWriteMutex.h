// ReadWriteMutex: the smallest base of the Np layer (the actors, the scene and the materials derive from it).
// Its two words are the scene's pair of locks (NpScene's constructor makes both); actors, shapes, joints and
// materials copy the scene's pair.
#ifndef PHYSX_READWRITEMUTEX_H
#define PHYSX_READWRITEMUTEX_H

#include "physx/px_types.h"

class ReadWriteMutex {
public:
    ReadWriteMutex();
    virtual ~ReadWriteMutex();      // out of line

  u32 mApiLock;
  u32 mWriteLock;
};

#endif
