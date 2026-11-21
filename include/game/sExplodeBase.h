// Reflected class (cExplosion).
// The definition of an explosion: damage, light, effects, debris and the explosions that follow. cExplosion is
// the live one. Member names are the property names registered.
#ifndef GAME_SEXPLODEBASE_H
#define GAME_SEXPLODEBASE_H

#include "game/cBase.h"
#include "game/sU8Color.h"

class cTequilaEffect;
class cTypeList;
class cIncidentalBase;
class cTexture;
class cSoundBase;
class cTaggedEffectBase;
struct sSprite;                                     // the renderer's sprite object (cSprite.h)
struct cObjectCreateArgs;

// sExplodeBase::mObjFlags
enum eExplodeFlags {
    EXPLODEFLAG_FRAGMENTMODEL = 0x1,
    EXPLODEFLAG_SINGLEFRAGMENT = 0x2,
    EXPLODEFLAG_FRAGMENTALLBUTROOT = 0x4,
    EXPLODEFLAG_SIZEFROMEXPLODER = 0x8,
    EXPLODEFLAG_LIGHTOBJECTS = 0x10,
    EXPLODEFLAG_LIGHTLANDSCAPE = 0x20,
    EXPLODEFLAG_SCREENFLASH = 0x40,
    EXPLODEFLAG_DARKENOBJECT = 0x80,
    EXPLODEFLAG_SCORCHMARK = 0x200,
    EXPLODEFLAG_ROOTNODEFLYOFF = 0x400,
    EXPLODEFLAG_MODELS_HALF_ALPHA = 0x800,
    EXPLODEFLAG_PARTICLES_USEVECTOR = 0x1000,
    EXPLODEFLAG_WAVEMODEL_ROTATE = 0x2000,
    EXPLODEFLAG_THROWLIVEMODEL = 0x4000,
    EXPLODEFLAG_USEREALVERTICAL = 0x8000,
    EXPLODEFLAG_CATASTROPHIC = 0x10000,
    EXPLODEFLAG_SEQUENCED = 0x20000,
    EXPLODEFLAG_STICKEMITTERTOMODEL = 0x40000,
    EXPLODEFLAG_UNDERWATER = 0x80000,
    EXPLODEFLAG_SCORCHLASTFOREVER = 0x100000,
    EXPLODEFLAG_MAKECAMERASHAKE = 0x200000,
    EXPLODEFLAG_DAMAGEONLYSUBMERGED = 0x400000
};

class sExplodeBase : public cBase {
public:
    REFLECT_DECLARE(sExplodeBase)
    static cTypeList sBaseTypes;

    sExplodeBase();
    static cReflect* create(const cObjectCreateArgs* args);     // the registered factory
    static int getPool();
    static void endCreate();                        // empty
    // the damage of the four types against a target's types and factors (cExplosion::getDamageFactor tail-calls it)
    f32 damageAgainst(int armed, const u32* types, const f32* factors, int count, f32 defaultFactor) const;
    u32 hasDamageType(int what) const;                    // cExplosion::hasDamageType tail-calls it
    virtual ~sExplodeBase();
    virtual void onLevelLoaded();                          // after loading, makes the sprites of the two textures,
                                                    // drops the mObjFlags bits whose asset is missing, sets bit 0x800000 when a damage amount is nonzero

  u32 mDamageType[4];                  // eDamageType
  s16 mDamageAmount[4];
  f32 mUnderwaterDamageFactor;
  f32 mFlashTime;
  f32 mWaveTime;
  f32 mMaxBlastRadius;
  f32 mMinBlastRadius;
  f32 mTroopForceFactor;
  u32 mCollideType;
  u32 mCollideWith;
  u32 mObjFlags;                       // bit 0x8000: the effect follows an upright copy of the impact's matrix
  cTequilaEffect* mTequilaEffect;
  u32 mTequilaEffectRadius;            // registered as sFloat; the constructor stores the integer 10
  f32 mFlashTimeIn;
  f32 mFlashTimeOut;
  sU8Color mFlashColour;
  u8 mFlashState;
  u8 pad_65[0x3];
  sU8Color mLightColour;
  f32 mEffectLightRadius;
  sU8Color mEffectLightColour;
  u32 mEffectLightDuration;
  s32 mNumFragmentTrails;
  cIncidentalBase* mFragmentType;
  cTexture* mScorchTexturePtr;
  sSprite* mpScorchSprite;             // the sprite already made for mScorchTexturePtr, else a new one
  cTexture* mGroundGlowTexturePtr;
  sSprite* mpGroundGlowSprite;         // the same for mGroundGlowTexturePtr
  f32 mGlowSize;
  cSoundBase* mBoomSoundBase;
  u8 mNumRubbleBits;
  u8 pad_99[0x3];
  cIncidentalBase* mRubbleType;
  u8 mNumExtraExplosions;
  u8 pad_A1[0x3];
  f32 mExtraExplosionDelay;
  sExplodeBase* mNextExplosionType1;
  sExplodeBase* mNextExplosionType2;
  s8 mNextExplosion1Probability;
  u8 pad_B1[0x3];
  f32 mNextExplosionDelay;
  sExplodeBase* mUnderwaterExplosionType;  // used for an impact under water
  cTaggedEffectBase* mTaggedEffectBase[2];
  f32 mShakeFactor;
};

extern "C" int explodeGetObjFlags(sExplodeBase* explode);

#endif
