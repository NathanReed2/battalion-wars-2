// One named value of an enum type (cEnumDescriptor): a list node with the value's name and number.
#ifndef GAME_CENUMVALUE_H
#define GAME_CENUMVALUE_H

#include "game/cFxString.h"
#include "game/scratchArena.h"
#include "game/gtypes.h"

class cEnumValue {
public:
    cEnumValue();                                             // used by clone
    cEnumValue(const cFxString&, s32);
    cEnumValue& operator|(const cEnumValue&);          // links next at the end of the list
    ~cEnumValue() {}                                          // inline
    virtual cEnumValue* clone() const;                        // called for each node by the type's constructor
    static void* operator new(unsigned long size) { return allocScratch(size); }
    static void operator delete(void*);                         // empty

  cEnumValue* mpNext;
  cFxString mName;
  s32 mValue;
};

#endif
