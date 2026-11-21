#ifndef GAME_COBJECTCREATEARGS_H
#define GAME_COBJECTCREATEARGS_H

#include "game/cObjectId.h"

class cReflect;

struct cObjectCreateArgs {
  cObjectId mId;
};
typedef cReflect* (*cReflectFactory)(const cObjectCreateArgs* args);

#endif
