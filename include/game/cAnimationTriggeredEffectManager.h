// Reflected class. The list of the animation-triggered effects (100 slots).
#ifndef GAME_CANIMATIONTRIGGEREDEFFECTMANAGER_H
#define GAME_CANIMATIONTRIGGEREDEFFECTMANAGER_H

#include "game/cBase.h"

class cAnimatedModel;

class cAnimationTriggeredEffect;
class cTypeList;
struct cObjectCreateArgs;

class cAnimationTriggeredEffectManager : public cBase {
public:
    REFLECT_DECLARE(cAnimationTriggeredEffectManager)                                   // writeProperties

    cAnimationTriggeredEffectManager();
    virtual ~cAnimationTriggeredEffectManager();
    virtual void onLevelLoaded();                                                              // moves the effects down into the free slots

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

  cAnimationTriggeredEffect* mEffectArray[100];                            // registered member "mEffectArray" (100 pointers)
  u32 mCount;                                                             // the used slots, counted by onLevelLoaded
  u8 pad_1A8[4];
};

// does the same as animEffectManagerTrigger when both arguments are given
extern "C" void animEffectManagerTrigger(cAnimationTriggeredEffectManager*, cAnimatedModel*, u32);
extern "C" void animEffectManagerTriggerChecked(cAnimationTriggeredEffectManager*, cAnimatedModel*, u32);

#endif
