// cCameraEntity: an entity held by object id. Only the
// member the HOME Button Menu sounds pass on is declared.
#ifndef GAME_CCAMERAENTITY_H
#define GAME_CCAMERAENTITY_H

#include "game/cEntity.h"

class cCameraEntity : public cEntity {
public:
  u8 pad_14[0x4C];
  u8 mPosition;               // its address is the sound's parameter (cHomeButtonSoundBlock::play)
};

#endif
