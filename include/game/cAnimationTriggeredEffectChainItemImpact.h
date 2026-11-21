// Animation-triggered effect chain item that spawns the impact table's effects (cAnimationTriggeredEffectChainItemImpact).
#ifndef GAME_CANIMATIONTRIGGEREDEFFECTCHAINITEMIMPACT_H
#define GAME_CANIMATIONTRIGGEREDEFFECTCHAINITEMIMPACT_H

#include "game/cAnimationTriggeredEffectChainItemBase.h"
#include "game/cClassDescriptor.h"
#include "game/cPropertyDef.h"
#include "game/cWriter.h"

class cImpactTableBase;

class cAnimationTriggeredEffectChainItemImpact : public cAnimationTriggeredEffectChainItemBase {
public:
    REFLECT_DECLARE(cAnimationTriggeredEffectChainItemImpact)                           // writeProperties

    cAnimationTriggeredEffectChainItemImpact();
    virtual ~cAnimationTriggeredEffectChainItemImpact();
    virtual void onLevelLoaded();
    virtual void trigger(cAnimatedModel*) const;

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

  cImpactTableBase* mImpactTable;
};

#endif
