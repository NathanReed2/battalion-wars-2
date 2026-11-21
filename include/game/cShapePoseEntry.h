// Class of the 0x60-byte entries of the slot containers.
#ifndef GAME_CSHAPEPOSEENTRY_H
#define GAME_CSHAPEPOSEENTRY_H

#include "game/gtypes.h"

class cShapePoseEntry {
public:
    cShapePoseEntry();
    virtual ~cShapePoseEntry();

  s8 mShapeKind;
  u8 pad_05[3];
  f32 mSize[3];
  u8 pad_14[4];
  f32 mMatrix[16];
  f32 mMass;
  u8 pad_5C[4];
};

#endif
