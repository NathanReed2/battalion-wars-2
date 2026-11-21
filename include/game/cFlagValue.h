// One named flag of a flags type (cFlagsDescriptor): a list node with the flag's name and its bit.
#ifndef GAME_CFLAGVALUE_H
#define GAME_CFLAGVALUE_H

#include "game/cFxString.h"
#include "game/scratchArena.h"
#include "game/gtypes.h"

class cFlagValue {
public:
    cFlagValue();                                             // used by clone
    cFlagValue(const cFxString& name, u32 value);
    cFlagValue& operator|(const cFlagValue& next);          // links next at the end of the list
    virtual cFlagValue* clone() const;                        // called for each node by the type's constructor
    ~cFlagValue() {}
    static void* operator new(unsigned long size) { return allocScratch(size); }

  cFlagValue* mpNext;
  cFxString mName;
  u32 mValue;
};

#endif
