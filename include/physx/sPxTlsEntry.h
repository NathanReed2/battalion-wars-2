// One entry of the per-thread table. The thread functions fill the next entry with the current thread and zero
// the rest, remove the caller's entry, read / write value n of the caller's entry, hand out / take back
// n (0-7) and clear value n in every entry.
#ifndef PHYSX_SPXTLSENTRY_H
#define PHYSX_SPXTLSENTRY_H

#include "physx/px_types.h"

struct OSThread;

class sPxTlsEntry {
public:
    sPxTlsEntry() {
        mpThread = 0;
        for (int i = 0; i < 8; i++) {
            mValues[i] = 0;
        }
    }

  OSThread* mpThread;
  int mValues[8];  // whole words, never dereferenced or compared
};

#endif
