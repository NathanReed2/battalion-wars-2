// The static initialiser of gNoObject: the id that means no object, copied from sNoObjectInit.
#include "game/gtypes.h"

#pragma explicit_zero_data on

// A template whose constructor is defined outside the class without inline.
template <class T>
struct sObjectIdPair {
    sObjectIdPair(const T* other);

  T mValue;
  T mSecondValue;
};

template <class T>
sObjectIdPair<T>::sObjectIdPair(const T* other) : mValue(other[0]) {}

s32 sNoObjectInit[2] = {0, 0};

sObjectIdPair<s32> gNoObject(sNoObjectInit);
