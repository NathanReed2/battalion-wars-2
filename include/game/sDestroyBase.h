// Reflected class (cDestroyableObject). The shared data of one kind of
// destroyable object (models, health, damage factors, cover points, effects); cDestroyableObject::mpShape points at it.
#ifndef GAME_SDESTROYBASE_H
#define GAME_SDESTROYBASE_H

#include "game/cDamageableBase.h"

struct cObjectCreateArgs;
class cNodeHierarchy;
class cTexture;
class cTequilaEffect;
class sExplodeBase;
class cImpactTableBase;
class cSoundBase;
class cCoverPointBase;
class cTypeList;

class sDestroyBase : public cDamageableBase {
public:
    REFLECT_DECLARE(sDestroyBase)

    sDestroyBase();

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;                    // cSimpleTequilaTaggedEffectBase, cCoverPointBase, cSoundBase

    virtual void onLevelLoaded();                                          // after load, clears duplicate cover tags and makes the decal sprite

  cNodeHierarchy* Model;
  cNodeHierarchy* DamagedModel;
  cNodeHierarchy* DeadModel;
  f32 Mass;
  u32 CollideType;                     // cGroundProbe tests it: 0x800008 both set = not hit; bit 0x8: has cover / links
  u32 ObjFlags;                        // object flag bits
  u16 MaxHealth;
  sExplodeBase* ExplodeType;
  cImpactTableBase* mSoftCollisionImpactTable;
  cImpactTableBase* mHardCollisionImpactTable;
  s8 UseAnim;
  f32 AnimPos;
  u32 DamageType[10];                  // eDamageType
  f32 DamageFactor[10];                // 1.0 each
  f32 mfGroundLightFactor;
  f32 mfGroundLightColourSaturation;
  f32 mfAlphaFadeDistBias;
  f32 mfAlphaFadeDistMax;
  cSoundBase* mLoopingAliveSB;
  cCoverPointBase* mCoverPointBase[4];
  cTexture* mpScorchTexture;
  cTexture* mCoverPointDecalTexture;
  void* mpCoverPointDecalSprite;                      // made from the decal texture (spriteFindByTexture / spriteConstructFromTexture)
  f32 mCameraClampHeight;
  cTequilaEffect* mEffectWesternFrontier;
  cTequilaEffect* mEffectXylvanian;
  cTequilaEffect* mEffectTundran;
  cTequilaEffect* mEffectSolar;
  cTequilaEffect* mEffectUnderWorld;
  cTequilaEffect* mEffectNeutral;            // the army between UnderWorld and Anglo has no property; cleared by the constructor
  cTequilaEffect* mEffectAnglo;
};

#endif
