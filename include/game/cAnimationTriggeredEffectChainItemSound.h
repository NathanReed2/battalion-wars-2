// Reflected class.
#ifndef GAME_CANIMATIONTRIGGEREDEFFECTCHAINITEMSOUND_H
#define GAME_CANIMATIONTRIGGEREDEFFECTCHAINITEMSOUND_H

#include "game/cAnimationTriggeredEffectChainItemBase.h"
#include "game/cClassDescriptor.h"
#include "game/cPropertyDef.h"
#include "game/cWriter.h"
class cSoundBase;

class cAnimationTriggeredEffectChainItemSound : public cAnimationTriggeredEffectChainItemBase {
public:
    REFLECT_DECLARE(cAnimationTriggeredEffectChainItemSound)

    cAnimationTriggeredEffectChainItemSound();
    virtual ~cAnimationTriggeredEffectChainItemSound();
    virtual void onLevelLoaded();
    virtual void trigger(cAnimatedModel*) const;

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

  cSoundBase* mSoundBase;               // property mSoundBase
};

#endif
