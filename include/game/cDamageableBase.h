// Reflected class. The damage data shared by the type data of
// units (cUnitBase) and of destroyable objects (sDestroyBase): effects, surface, burning and ramming values, the
// default damage factor. The members are the registered properties; the constructor
// stores them all.
#ifndef GAME_CDAMAGEABLEBASE_H
#define GAME_CDAMAGEABLEBASE_H

#include "game/cBase.h"

class cTaggedEffectBase;
class cTequilaEffect;
class cTypeList;

class cDamageableBase : public cBase {
public:
    REFLECT_DECLARE(cDamageableBase)
    REFLECT_DECLARE_SUPER(cDamageableBase)
#ifdef CDAMAGEABLEBASE_LATE_COPIES
    virtual ~cDamageableBase();
#endif

    cDamageableBase();
    virtual void onLevelLoaded();

    static cTypeList sBaseTypes;                                    // cBase's type list

  cTequilaEffect* mTakingDamageEffect;
  cTequilaEffect* mTakingHealingEffect;
  u8 pad_1C[0x4];                             // not stored by the constructor, no registered property
  cTequilaEffect* mDrowningEffect;
  cTaggedEffectBase* mTaggedEffectBase[20];   // passes the array to cDestroyableObject's material base
  u32 mSurfaceType;   // eSurfaceType
  f32 mDeadModelDecayTime;             // tests it, fades the model out over it
  f32 mSmoulderingThreshold;
  f32 mBurningThreshold;
  f32 mCoolingRate;
  f32 mFlameDamageRate;
  f32 mFireDamageRate;
  f32 mRammingStrength;
  f32 mRammingResistance;
  f32 mDefaultDamageFactor;
  u32 mNumLeftBehindCollisionNodes;
};

#endif
