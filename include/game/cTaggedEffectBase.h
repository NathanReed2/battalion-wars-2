// Reflected base of the tagged effect types; the impact table variant is cImpactTableTaggedEffectBase.
#ifndef GAME_CTAGGEDEFFECTBASE_H
#define GAME_CTAGGEDEFFECTBASE_H

#include "game/cBase.h"

class cTaggedEffect;
struct cModelNode;
class cTypeList;
struct cObjectCreateArgs;

class cTaggedEffectBase : public cBase {
public:
    REFLECT_DECLARE(cTaggedEffectBase)
    REFLECT_DECLARE_SUPER(cTaggedEffectBase)

    cTaggedEffectBase();
    virtual ~cTaggedEffectBase() {}
    virtual void onLevelLoaded();
    virtual cTaggedEffect* createEffect(void* source, cModelNode*) const;          // cTaggedEffectList::createEffects passes the owner and the node

    static cReflect* create(const cObjectCreateArgs*);

    static cTypeList sBaseTypes;

  cTaggedEffectBase* mChained;
  f32 mAdditionalRadius;
};

extern "C" {
void effectAttachToNode(cTaggedEffect* effect, cModelNode* node);
}

#endif
