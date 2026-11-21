// The third base of the scene implementation: the scene's contact and statistics callbacks. The scene's table
// holds thunks to the primary copies in its own part.
// reportContacts takes an array of contact records and their count; reportProfiling a record with a count and
// its entries.
#ifndef PHYSX_NVSCENEREPORTER_H
#define PHYSX_NVSCENEREPORTER_H

#include "physx/px_types.h"

class NvSceneReporter {
public:
    virtual void reportContacts(void*, u32) = 0;
    virtual void reportStatistics() = 0;             // empty in the scene
    virtual void reportProfiling(void*) = 0;
};

#endif
