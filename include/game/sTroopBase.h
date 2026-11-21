// Reflected class (cTroop). The type data of a troop;
// the ten cRevCon members are cUnitBase's, registered again.
#ifndef GAME_STROOPBASE_H
#define GAME_STROOPBASE_H

#include "game/cCharacterBase.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"

class sTroopBase : public cCharacterBase {
public:
    REFLECT_DECLARE(sTroopBase)

    sTroopBase();
    virtual ~sTroopBase();
    virtual void onLevelLoaded();
    static int getPool();
    static void endCreate();
    static cReflect* create(const cObjectCreateArgs* args);
    static cTypeList sBaseTypes;

  f32 mfBlockedHorseImpactImpulseScale;
  f32 mfCollisionSphereScale;             // cTroop::getCollisionSphereRadius multiplies the model radius by it
  f32 mfCollisionSphereOffsetY;
  u32 mCoverDamageType[10];               // eDamageType
  f32 mCoverDamageFactor[10];
  f32 mDefaultCoverDamageFactor;
  u8 pad_4BC[0x4];
};

#endif
