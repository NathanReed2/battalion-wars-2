// Animation-triggered effect chain item: the reflected base class (cAnimationTriggeredEffectChainItemBase).
#ifndef GAME_CANIMATIONTRIGGEREDEFFECTCHAINITEMBASE_H
#define GAME_CANIMATIONTRIGGEREDEFFECTCHAINITEMBASE_H

#include "game/cBase.h"

class cAnimatedModel;
class cTypeList;
struct sMatrix;

class cAnimationTriggeredEffectChainItemBase : public cBase {
public:
    REFLECT_DECLARE(cAnimationTriggeredEffectChainItemBase)                             // writeProperties
    REFLECT_DECLARE_SUPER(cAnimationTriggeredEffectChainItemBase)

    // The flag names of mFlags
    enum { IGNORE_ORIENTATION = 1, USE_TERRAIN_NORMAL = 2, USE_OFFSET = 4 };

    cAnimationTriggeredEffectChainItemBase();
    virtual ~cAnimationTriggeredEffectChainItemBase() {}
    virtual void onLevelLoaded();
    // The animated model the effect plays on (the chain's entry hands the model to mEffectChain)
    virtual void trigger(cAnimatedModel*) const;                                                // (model)

    sMatrix* refreshTransform(const cAnimatedModel*) const;                                   // (model)

    static cTypeList sBaseTypes;

  u32 mTag;                // property mTag (enum eObjtag): the model node's tag, 0 for the model itself
  cAnimationTriggeredEffectChainItemBase* mEffectChain;   // property mEffectChain: the next item
  u32 mFlags;              // property mFlags
  f32 mOffset[4];         // property mOffset (an sVector4)
  u8 pad_30[4];
};

#endif
