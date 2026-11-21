#ifndef GAME_SPROBEMATERIAL_H
#define GAME_SPROBEMATERIAL_H

#include "game/gtypes.h"

class cObject;
class cNodeHierarchy;

// The damage interface of an object (the base of cDestroyableObject and of every unit class).
// Implementations: cDamageableBase and cDestroyableMaterial, which adds the effect virtuals.
struct cModelNode;
class cTaggedEffectBase;
class cTequilaEffect;
class sProbeMaterial;
// The probe-material interface: pure but for getMaterial.
class cProbeMaterialInterface {
public:
#ifndef CDAMAGEABLEBASE_LATE_COPIES
    virtual sProbeMaterial* getMaterial() { return (sProbeMaterial*)this; }   // every object class overrides it
#else
    inline virtual sProbeMaterial* getMaterial();
#endif
    virtual s8 getHealthPercent() = 0;
    virtual void setHealthPercent(u8) = 0;
    virtual u16 getMaxHealth() = 0;
    virtual f32 getHealth() = 0;
    virtual f32 addHealth(f32 amount) = 0;
    virtual void setFullHealth() = 0;
    virtual bool isOnFire() = 0;
    virtual const u32* getDamageTypes(int) = 0;
    virtual const f32* getDamageFactors(int) = 0;
    virtual f32 getDefaultDamageFactor(int) = 0;
    virtual int takeDamage(f32, cObject*, int, int, f32*) = 0;
    virtual f32 scaleDamage(f32, int, int) = 0;
    virtual u32 getMaterialFlags() = 0;
    virtual void setMaterialFlags(int) = 0;
    virtual void clearMaterialFlags(int) = 0;
    virtual cNodeHierarchy* getDeadModel() = 0;
    virtual void setBlastFlag() = 0;
    virtual void setNetworkFlag() = 0;
    virtual int hasNetworkFlag() = 0;
    virtual int isDying() = 0;
    virtual void setDamagedFlag() = 0;
    virtual int takeDamagedFlag() = 0;
    virtual void setDestroyed() = 0;
    virtual int isDestroyed() = 0;
    virtual void setBurnt() = 0;
    virtual int isBurnt() = 0;
    virtual s8 getSurface() = 0;
    virtual f32 getFireLevel() = 0;
    virtual f32 getDamageFraction() = 0;
    virtual u32 getNumLeftBehindCollisionNodes() = 0;
    virtual f32 getActionDamageScale(int type) = 0;
    virtual void updateTaggedEffects(cObject*, int) = 0;                                          // cDestroyableMaterial's
    virtual void attachTaggedEffects(cObject*, cModelNode*, cTaggedEffectBase**, int) = 0;
    virtual void clearTaggedEffects() = 0;
    virtual cTequilaEffect* getTakingDamageEffect() = 0;
    virtual cTequilaEffect* getDrowningEffect() = 0;
    virtual cTequilaEffect* getTakingHealingEffect() = 0;
};
// Declares only the virtuals it defines.
class sProbeMaterial : public cProbeMaterialInterface {
public:
    sProbeMaterial();

    virtual s8 getHealthPercent();          // 100 * health / getMaxHealth()
    virtual void setHealthPercent(u8);      // 0 when the wreck is finished
    virtual f32 getHealth();                // the health: > 0 for the units NumItemsInWorld counts
    virtual f32 addHealth(f32 amount);          // adds it to the health, up to getMaxHealth()
    virtual void setFullHealth();                   // full health
    virtual bool isOnFire();                // mbOnFire != 0
    virtual f32 scaleDamage(f32, int, int);              // (amount, flag, damage type): scales a damage; negates or zeroes it for damage types 8 / 9, 0 gives 0
    virtual u32 getMaterialFlags();           // mMaterialFlags
    virtual void setMaterialFlags(int);       // flags |= mask
    virtual void clearMaterialFlags(int);       // flags &= ~mask
    virtual void setBlastFlag();          // sets flag bit 0
    virtual void setNetworkFlag();          // sets bit 6; the net code calls it (cNetPlayerUnits)
    virtual int hasNetworkFlag();           // bit 6 test
    virtual int isDying();           // bit 1 test
    virtual void setDamagedFlag();          // sets bit 5 (the object became damaged)
    virtual int takeDamagedFlag();           // bit 5 test and clear
    virtual void setDestroyed();          // sets bit 2
    virtual int isDestroyed();           // bit 2 test
    virtual void setBurnt();          // sets bit 3
    virtual int isBurnt();           // bit 3 test
    virtual f32 getFireLevel();
    virtual f32 getDamageFraction();           // 1 - health percent as a 0-1 fraction

    // No member has a destructor.
  f32 mAlpha;                  // 255.0; faded out, drawn as a byte
  f32 mFadeTimer;              // adds the frame time; compared with the destroy base's fade time
  f32 mHeat;                   // 20.0 = cold; capped at half of the type data's smouldering + burning thresholds
  f32 mFireLevel;
  f32 mCurrentHealth;                  // the health, read against getMaxHealth()
  u8 mMaterialFlags;                   // flag bits; bit 0x40 is sent to the network with the carrier message (unloadSeat)
  u8 mbOnFire;
};

#endif
