// Reflected class.
#ifndef GAME_CANIMATIONTRIGGEREDEFFECTCHAINITEMSCRIPT_H
#define GAME_CANIMATIONTRIGGEREDEFFECTCHAINITEMSCRIPT_H

#include "game/cAnimationTriggeredEffectChainItemBase.h"
#include "game/cClassDescriptor.h"
#include "game/cPropertyDef.h"
#include "game/cWriter.h"

class cAnimationTriggeredEffectChainItemScript : public cAnimationTriggeredEffectChainItemBase {
public:
    REFLECT_DECLARE(cAnimationTriggeredEffectChainItemScript)

    cAnimationTriggeredEffectChainItemScript();
    virtual ~cAnimationTriggeredEffectChainItemScript();
    virtual void onLevelLoaded();
    virtual void trigger(cAnimatedModel*) const;

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

  u8 pad_34[4];             // no property
};

#endif
