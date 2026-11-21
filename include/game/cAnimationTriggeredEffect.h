// Reflected class. An effect that an animation fires by
// name: when the trigger hash matches, its chain of effect items is run (cAnimationTriggeredEffectManager lists them).
#ifndef GAME_CANIMATIONTRIGGEREDEFFECT_H
#define GAME_CANIMATIONTRIGGEREDEFFECT_H

#include "game/cBase.h"
#include "game/cFxString8.h"
#include "game/cStringTemp.h"

class cTypeList;
struct cObjectCreateArgs;
class cAnimationTriggeredEffectChainItemBase;
class cAnimatedModel;

class cAnimationTriggeredEffect : public cBase {
public:
    REFLECT_DECLARE(cAnimationTriggeredEffect)                          // writeProperties

    cAnimationTriggeredEffect();
    virtual ~cAnimationTriggeredEffect() {}                             // (cFxString8, then cReflect)
    virtual void onLevelLoaded();                                              // updateTriggerHash
    virtual void onPropertyChanged(cStringTemp name, int);

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    void trigger(cAnimatedModel*, u32);
    void updateTriggerHash();

    static cTypeList sBaseTypes;

  cFxString8 mTriggerString;                               // reflected
  u32 mTriggerHash;                                        // 37 * h + c over mTriggerString, made positive
  cAnimationTriggeredEffectChainItemBase* mEffectChain;    // reflected object property
};

#endif
