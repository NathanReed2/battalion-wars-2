#ifndef GAME_CSIMPLETEQUILATAGGEDEFFECT_H
#define GAME_CSIMPLETEQUILATAGGEDEFFECT_H

#include "game/cTaggedEffect.h"
#include "game/cEffectHandle.h"

class cSimpleTequilaTaggedEffectBase;
class cBindingReader;

// The effect object: plays the base's Tequila effect while its reader's value is positive and scales it by that value.
class cSimpleTequilaTaggedEffect : public cTaggedEffect {
public:
    cSimpleTequilaTaggedEffect(const cSimpleTequilaTaggedEffectBase* owner);
    virtual ~cSimpleTequilaTaggedEffect();
    virtual void update(cObject*);
    virtual void stop(cObject*);
    void setIntensity(const void* channel, f32 value);

  const cSimpleTequilaTaggedEffectBase* mpOwner;
  cBindingReader* mpReader;
  cEffectHandle mHandle;
  f32 mIntensity;
};

#endif
