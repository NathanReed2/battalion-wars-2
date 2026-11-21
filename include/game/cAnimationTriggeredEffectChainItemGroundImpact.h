// Reflected class.
#ifndef GAME_CANIMATIONTRIGGEREDEFFECTCHAINITEMGROUNDIMPACT_H
#define GAME_CANIMATIONTRIGGEREDEFFECTCHAINITEMGROUNDIMPACT_H

#include "game/cAnimationTriggeredEffectChainItemBase.h"
#include "game/cClassDescriptor.h"
#include "game/cPropertyDef.h"
#include "game/cWriter.h"
class cImpactTableBase;

class cAnimationTriggeredEffectChainItemGroundImpact : public cAnimationTriggeredEffectChainItemBase {
public:
    REFLECT_DECLARE(cAnimationTriggeredEffectChainItemGroundImpact)

    cAnimationTriggeredEffectChainItemGroundImpact();
    virtual ~cAnimationTriggeredEffectChainItemGroundImpact();
    virtual void onLevelLoaded();
    virtual void trigger(cAnimatedModel*) const;

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

  cImpactTableBase* mImpactTable;       // property mImpactTable
};

#endif
