#ifndef GAME_COBJECTREF_H
#define GAME_COBJECTREF_H

#include "game/gtypes.h"
#include "game/cObjectId.h"

// Reference to an object by id; the constructor makes it refer to no object.
// The camera ids gCurrentCameraIds[2] are two of them.
class cObjectRef : public cObjectId {
public:
    cObjectRef();
};

#endif
