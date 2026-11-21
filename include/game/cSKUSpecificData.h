// The level's SKU-specific switches (cLevelSettings' mpSkuSpecificData): pause menu, the KW target
// evaluation, player control.
#ifndef GAME_CSKUSPECIFICDATA_H
#define GAME_CSKUSPECIFICDATA_H

#include "game/cEntity.h"

class cTypeList;
class cKWTargetEvaluationBase;
struct cObjectCreateArgs;

class cSKUSpecificData : public cEntity {
public:
    REFLECT_DECLARE(cSKUSpecificData)

    cSKUSpecificData();
    virtual void onLevelLoaded();                                          // empty

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

  u8 mbFullPauseMenu;                                  // 1 in the constructor
  cKWTargetEvaluationBase* mpKWTargetEvaluationBase;
  u8 mbUseKWRevconsetup;
};

#endif
