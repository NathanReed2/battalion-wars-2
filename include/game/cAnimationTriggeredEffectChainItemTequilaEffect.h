// Animation-triggered effect chain item that starts a Tequila effect.
#ifndef GAME_CANIMATIONTRIGGEREDEFFECTCHAINITEMTEQUILAEFFECT_H
#define GAME_CANIMATIONTRIGGEREDEFFECTCHAINITEMTEQUILAEFFECT_H

#include "game/cAnimationTriggeredEffectChainItemBase.h"

class cTequilaEffect;
class cTypeList;
struct cObjectCreateArgs;

class cAnimationTriggeredEffectChainItemTequilaEffect : public cAnimationTriggeredEffectChainItemBase {
public:
    REFLECT_DECLARE(cAnimationTriggeredEffectChainItemTequilaEffect)                    // writeProperties

    cAnimationTriggeredEffectChainItemTequilaEffect();
    virtual ~cAnimationTriggeredEffectChainItemTequilaEffect();
    virtual void onLevelLoaded();
    virtual void trigger(cAnimatedModel*) const;

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

  cTequilaEffect* mTequilaEffect;                                          // registered member "mTequilaEffect"
};

#endif
