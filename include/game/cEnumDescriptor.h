// An enum type registered with the reflection manager: a name and a table of its cEnumValue values.
// The static instances live in the units that name the enums.
#ifndef GAME_CENUMDESCRIPTOR_H
#define GAME_CENUMDESCRIPTOR_H

#include "game/cEnumValue.h"

class cEnumDescriptor {
public:
    cEnumDescriptor(const cFxString&, const cEnumValue&);   // copies the values, registers the type
    cEnumValue* find(const cFxString&) const;                   // 0 when the type has no such value
    cFxString getName(int) const;                                // "no value" when none has that number
    int getValue(const cFxString&) const;                         // -12345678 when there is no such name

  cEnumDescriptor* mpNext;                // chain of the manager's bucket
  cEnumValue* mpValue[8];            // hash table of the values, by name
  cFxString mName;
};

#endif
