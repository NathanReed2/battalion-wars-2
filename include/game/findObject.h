#ifndef GAME_FINDOBJECT_H
#define GAME_FINDOBJECT_H

#include "game/cObjectHeader.h"
#include "game/cObjectId.h"
#include "game/cReflect.h"
#include "game/cReflectionManager.h"

// The reflected object registered under an id (0 if none).
inline cReflect* findObject(const cObjectId& id) {
    cObjectHeader* header = cReflectionManager::get().findObject(id);
    return header ? static_cast<cReflect*>(header) : 0;
}

// findObject with the null test written as an if.
inline cReflect* findObjectIf(const cObjectId& id) {
    cObjectHeader* header = cReflectionManager::get().findObject(id);
    if (header) {
        return static_cast<cReflect*>(header);
    }
    return 0;
}

#endif
