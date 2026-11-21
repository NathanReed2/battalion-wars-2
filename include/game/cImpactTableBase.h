// Reflected class.
#ifndef GAME_CIMPACTTABLEBASE_H
#define GAME_CIMPACTTABLEBASE_H

#include "game/cImpactBase.h"

struct cObjectId;
class cOrderUnit;
class cWorldObject;
struct sMatrix;

class cEffectDef;

// Effects by surface type (one entry per surface, 0..26): the table owns the 27 impacts and registers them as its members.
class cImpactTableBase : public cBase {
public:
    REFLECT_DECLARE(cImpactTableBase)                                                   // writeProperties

    cImpactTableBase();
    virtual ~cImpactTableBase();
    virtual void onLevelLoaded();                                                              // empty

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

    const cEffectDef* getEffect(s8 surface) const;
    cImpactBase* getImpact(int surface) const;                                          // the surface limited to 0..27

    static cTypeList sBaseTypes;

  cImpactBase* mpImpact[27];           // "mImpactBase" (cImpactBase, 27 elements): points into mImpact
  cImpactBase mImpact[27];
};
bool isValidSurface(s8 surface);

extern "C" {
cWorldObject* impactPlayAtMatrix(void* effects, s8 kind, const sMatrix* matrix, cOrderUnit* unit, cObjectId id, int flag, f32 scale);
}

#endif
