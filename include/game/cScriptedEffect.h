// One running scripted effect: a world object that
// carries the sound and the Tequila effect of a cScriptedEffectBase and follows its owner.
#ifndef GAME_CSCRIPTEDEFFECT_H
#define GAME_CSCRIPTEDEFFECT_H

#include "game/cIncidental.h"
#include "game/cEffectHandle.h"

class cScriptedEffectBase;

class cScriptedEffect : public cPoolItem, public sIncidentalPoolWord, public cWorldObject {
public:
    // a sound when flags has bit 0, the effect when it has bit 1, the offset is relative to the owner
    cScriptedEffect(cScriptedEffectBase* def, const sVector4* offset, u32 flags, cWorldObject* owner);
    virtual int onUpdate();                           // the object deletes itself when done
    virtual ~cScriptedEffect();
    virtual void acceptVisitor(cPoolVisitor* visitor);      // hands the visitor the world object

  cScriptedEffectBase* mpDef;
  u32 mSoundHandle;                    // soundPlay's voice, cleared by scriptedEffectOnSoundEnded when it ends
  cEffectHandle mHandle;
  cWorldObject* mpOwner;
    f32 mEndTime;                        // game time (gGameTime) after which the effect may end; -1 at first
    u8 pad_A4[0x4];
    sVector4 mWorldPosition;             // where the owner's offset is now
};

#endif
