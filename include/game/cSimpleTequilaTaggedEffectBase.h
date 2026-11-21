// Tagged effect that plays a Tequila effect following a binding reader.
#ifndef GAME_CSIMPLETEQUILATAGGEDEFFECTBASE_H
#define GAME_CSIMPLETEQUILATAGGEDEFFECTBASE_H

#include "game/cTaggedEffectBase.h"
#include "game/cTaggedEffect.h"
#include "game/cClassDescriptor.h"
#include "game/cPropertyDef.h"
#include "game/cWriter.h"

class cTequilaEffect;
class cExternalChannel;
struct cObjectCreateArgs;

class cSimpleTequilaTaggedEffectBase : public cTaggedEffectBase {
public:
    REFLECT_DECLARE(cSimpleTequilaTaggedEffectBase)

    cSimpleTequilaTaggedEffectBase();
    virtual ~cSimpleTequilaTaggedEffectBase();
    virtual cTaggedEffect* createEffect(void* source, cModelNode*) const;

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

  cTequilaEffect* mTequilaEffect;
  int mBindingReadType;
  cExternalChannel* mExternalChannel;
};

#endif
