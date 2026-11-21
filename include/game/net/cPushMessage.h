// A push on a character, sent to its own queue by cCharacter::applyBlast and applyRamForce: the pushing object,
// the strength and the direction; cOrder's handler throws the character (a cJumpOrder) by strength / mass.
#ifndef GAME_CPUSHMESSAGE_H
#define GAME_CPUSHMESSAGE_H

#include "game/gtypes.h"

class cMovingUnit;

class cPushMessage {
public:
    virtual void send(void* queue);

  cMovingUnit* mpUnit;               // the pushing object (the blast's source, the rammer)
  f32 mStrength;
  u8 pad_0C[4];
  f32 mDirX;                         // the direction is scaled by the strength / mass
  f32 mDirY;
  f32 mDirZ;
  f32 mDirW;                         // cCharacter::applyBlast copies the impulse's fourth float here
  f32 mMaxY;                         // limits the scaled y to [mMinY, mMaxY]
  f32 mMinY;
};

#endif
