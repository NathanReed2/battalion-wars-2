#ifndef GAME_CIMPACTTABLETAGGEDEFFECT_H
#define GAME_CIMPACTTABLETAGGEDEFFECT_H

#include "game/cTaggedEffect.h"
#include "game/cEffectHandle.h"
#include "game/sVector4.h"

class cImpactTableTaggedEffectBase;
class cBindingReader;

// The effect object: follows its reader's value and respawns the impact effect when the source has moved.
class cImpactTableTaggedEffect : public cTaggedEffect {
public:
    cImpactTableTaggedEffect(const cImpactTableTaggedEffectBase* owner);
    virtual ~cImpactTableTaggedEffect();
    virtual void update(cObject*);
    virtual void stop(cObject*);

  const cImpactTableTaggedEffectBase* mpOwner;
  cBindingReader* mpReader;
  cEffectHandle mHandles[2];
  int mCurrent;
  f32 mLastValue;
  f32 mTimer;
  s8 mSurface;
  u8 pad_39[7];
  sVector4 mPosition;
};

#endif
