// Tagged effect that picks its effect from an impact table (cImpactTableTaggedEffectBase).
#ifndef GAME_CIMPACTTABLETAGGEDEFFECTBASE_H
#define GAME_CIMPACTTABLETAGGEDEFFECTBASE_H

#include "game/cTaggedEffectBase.h"
#include "game/cTaggedEffect.h"
#include "game/cClassDescriptor.h"
#include "game/cPropertyDef.h"
#include "game/cWriter.h"

class cExternalChannel;
class cImpactTableBase;

class cImpactTableTaggedEffectBase : public cTaggedEffectBase {
public:
    REFLECT_DECLARE(cImpactTableTaggedEffectBase)                                       // writeProperties

    cImpactTableTaggedEffectBase();
    virtual ~cImpactTableTaggedEffectBase();
    virtual void onLevelLoaded();
    virtual cTaggedEffect* createEffect(void* source, cModelNode*) const;

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

  int mBindingReadType;
  cExternalChannel* mExternalChannel;
  cImpactTableBase* mImpactTable;
  f32 mResampleDistance;
};

#endif
