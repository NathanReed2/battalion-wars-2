// A flags type registered with the reflection manager: a name and a table of its cFlagValue flags.
// The static instances live in the units that name the flags.
#ifndef GAME_CFLAGSDESCRIPTOR_H
#define GAME_CFLAGSDESCRIPTOR_H

#include "game/cFlagValue.h"

class cFlagsDescriptor {
public:
    cFlagsDescriptor(const cFxString& name, const cFlagValue& flags);

  cFlagsDescriptor* mpNext;               // chain of the manager's bucket
  cFlagValue* mpFlag[8];             // hash table of the flags, by name
  cFxString mName;
};

#endif
