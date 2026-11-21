// cDamageableBase (the damage data of unit and object types), the damage interface of the destroyable base
// (sProbeMaterial, cDestroyableMaterial) and the file's static initialiser.
#define CDAMAGEABLEBASE_LATE_COPIES
#include "game/cDamageableBase.h"
#include "game/sDestroyBase.h"
#include "game/cDestroyableObject.h"
#include "game/cMovingUnit.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cDestroyableMaterial.h"
#include "game/cObject.h"
#include "game/cImpactTableBase.h"
#include "game/cEffectManager.h"
#include "game/cHandleBase.h"
#include "game/cAttachPoint.h"
#include "game/cSceneRenderer.h"
#include "game/net/sRenderSettings.h"
#include "game/net/libc.h"
#include "game/sprite_unit_calls.h"
#include "game/cTequilaEffectResource.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cClassDescriptor.h"
#include "game/scalar_ops.h"
#include "game/fxString.h"

#pragma sym on
#include "game/cDamageableBaseImpl_cClassDescriptor.h"

// cDamageableBase:
REFLECT_SUPER_RESOLVE(cDamageableBase)

REFLECT_REGISTER_PROPERTY(cDamageableBase)

REFLECT_SUPER_PROPERTIES(cDamageableBase)

REFLECT_SAVE(cDamageableBase)

REFLECT_ISKINDOF(cDamageableBase, cBase)

REFLECT_RESOLVE(cDamageableBase, cBase)
REFLECT_GET_CLASS(cDamageableBase)
REFLECT_PROPERTIES(cDamageableBase, cBase)

cDamageableBase::cDamageableBase()
    : mTakingDamageEffect(0),
      mTakingHealingEffect(0),
      mDrowningEffect(0),
      mSurfaceType(-1),
      mDeadModelDecayTime(10.0f),
      mSmoulderingThreshold(300.0f),
      mBurningThreshold(500.0f),
      mCoolingRate(0.25f),
      mFlameDamageRate(1.0f),
      mFireDamageRate(1.0f),
      mRammingStrength(1.0f),
      mRammingResistance(1.0f),
      mDefaultDamageFactor(1.0f),
      mNumLeftBehindCollisionNodes(1) {
    memset(mTaggedEffectBase, 0, sizeof(mTaggedEffectBase));
}

// the implicit ~cEntity and ~cBase

// an unknown surface becomes -1
void cDamageableBase::onLevelLoaded() {
    if (!isValidSurface((s8)mSurfaceType)) {
        mSurfaceType = -1;
    }
}

// `amount` for the damage type (8: only the flag's sign, 9: the other way round, 0: none), scaled by the
// type's damage factor and limited to +-32000
f32 sProbeMaterial::scaleDamage(f32 amount, int flag, int type) {
    if (type == 8) {
        amount = flag ? -amount : 0.0f;
    }
    if (type == 9) {
        amount = flag ? 0.0f : -amount;
    }
    if (type) {
        const u32* types = getDamageTypes(0);
        const f32* factors = getDamageFactors(0);
        if (types && factors) {
            for (int i = 0; i < 10; i++) {
                if (type == (int)types[i]) {
                    f32 scaled = amount * factors[i];
                    return clampByNamedDifferences(scaled, -32000.0f, 32000.0f);
                }
            }
        }
        return amount;
    }
    return 0.0f;
}

// the health as a percentage, 0-100
s8 sProbeMaterial::getHealthPercent() {
    u16 maxHealth = getMaxHealth();
    s8 percent = 0;
    if (maxHealth) {
        percent = (s8)(100.0f * mCurrentHealth / (f32)maxHealth);
        if (percent < 0) {
            percent = 0;
        }
        if (percent > 100) {
            percent = 100;
        }
    }
    return percent;
}

void sProbeMaterial::setHealthPercent(u8 percent) {
    u32 total = getMaxHealth();
    total *= percent;
    mCurrentHealth = (f32)total / 100.0f;
}

// adds `amount` to the health, up to the maximum; returns what was added
f32 sProbeMaterial::addHealth(f32 amount) {
    if (__fabsf(amount) < 0.0001f) {
        return 0.0f;
    }
    f32 old = mCurrentHealth;
    f32 health = old + amount;
    if (health > (u16)getMaxHealth()) {
        health = (u16)getMaxHealth();
    }
    mCurrentHealth = health;
    return (f32)(double)health - old;
}

void cDestroyableMaterial::clearTaggedEffects() {
    mEffects.clear();
}

void cDestroyableMaterial::attachTaggedEffects(cObject* owner, cModelNode* node, cTaggedEffectBase** effects, int mode) {
    if (!node || !owner || !effects) {
        return;
    }
    mEffects.attach(owner, node, effects, 20, mode);
}

extern "C" void healthChangeStartEffect(cDestroyableMaterial* base, f32 health, const sVector4* matrix, int drowning, int inCover) {
    if (!isSphereInFrustum(0, matrix + 3, 0, 1.0f)) {
        return;
    }
    if (health < 0.0f) {
        cTequilaEffect* effect;
        if (drowning) {
            effect = base->getDrowningEffect();
        } else if (inCover) {
            effect = static_cast<cMovingUnit*>(base)->getTakingDamageInCoverEffect();   // the object holding the base (cMovingUnit: its header has the 312 slot)
        } else {
            effect = base->getTakingDamageEffect();
        }
        if (effect) {
            cEffectHandle handle;
            gEffectManager->start((const cEffectDef*)effect, &handle, 0, 0, 0);
            handle.setAttachPoint((const cAttachPoint*)matrix);
            handle.setIntensity(0, -health);
        }
    } else if (health > 0.0f) {
        if (base->getTakingHealingEffect()) {
            cEffectHandle handle;
            cEffectManager* manager = gEffectManager;
            manager->start((const cEffectDef*)base->getTakingHealingEffect(), &handle, 0, 0, 0);
            handle.setAttachPoint((const cAttachPoint*)matrix);
        }
    }
}

// runs the tagged effects while the object is in view
void cDestroyableMaterial::updateTaggedEffects(cObject* object, int inView) {
    if (object) {
        if (inView) {
            if (!(object->mFlags & 0x4000000)) {
                object->mFlags |= 0x4000000;
            }
            mEffects.update(object);
        } else if (object->mFlags & 0x4000000) {
            mEffects.stop(object);
            object->mFlags &= ~0x4000000;
        }
    }
}

extern "C" f32 burningUpdate(cDestroyableMaterial* base, sDestroyBase* __restrict shape, f32 time) {
    f32 damage = 0.0f;
    f32 threshold;
    if (base->mHeat == 20.0f) {
        return damage;
    }
    if ((f32)(u16)base->getMaxHealth() <= 0.0f || 0.0f == (threshold = shape->mBurningThreshold)) {
        base->mHeat = 20.0f;
        return 0.0f;
    }
    f32 cooling = shape->mCoolingRate;
    base->mHeat = base->mHeat - time * (300000.0f * (cooling / (f32)(u16)base->getMaxHealth()));
    if (base->mHeat < 20.0f) {
        base->mHeat = 20.0f;
    }
    f32 smouldering = shape->mSmoulderingThreshold;
    if (base->mHeat < smouldering) {
        base->mbOnFire = 0;
        base->mFireLevel = 0.0f;
    } else {
        f32 burning = shape->mBurningThreshold;
        if (base->mHeat < burning) {
            base->mbOnFire = 1;
            base->mFireLevel = 0.5f * (base->mHeat - smouldering) / (burning - smouldering);
        } else {
            base->mbOnFire = 1;
            base->mFireLevel = 0.5f + 0.5f * (base->mHeat - burning) / burning;
            f32 fireRate = shape->mFireDamageRate;
            damage = time * -fireRate * (f32)(u16)base->getMaxHealth() / 10.0f;
            base->addHealth(damage);
        }
    }
    return damage;
}

f32 sProbeMaterial::getFireLevel() {
    return mFireLevel;
}

extern "C" void burningHeatByFlames(cDestroyableMaterial* base, sDestroyBase* __restrict shape, f32 amount) {
    f32 limit;
    f32 flameRate = shape->mFlameDamageRate;
    f32 maxHealth = (f32)(u16)base->getMaxHealth();
    f32 share = flameRate / maxHealth;
    f32 heat = 2000.0f * amount * share + base->mHeat;
    f32 threshold = shape->mBurningThreshold;
    limit = 2.0f * threshold;
    base->mHeat = heat;
    if (heat > limit) {
        base->mHeat = limit;
    }
}

extern "C" void scorchTextureApplyForHealth(cDestroyableMaterial* base, cTexture* scorch) {
    cTexture* texture = scorch;
    if (!texture && gRenderParams) {
        texture = gRenderParams->mpScorchTexture;
    }
    if (texture) {
        s8 health = base->getHealthPercent();
        if (health < 100) {
            int alpha = health <= 0 ? 255 : (100 - health) * 255 / 100;
            if ((u8)alpha) {
                drawStateSetTextureAndKColor(texture, (u8)alpha);
            }
        }
    }
}

#include "game/cDamageableBaseImpl.h"
#include "game/cDamageableBaseImpl_cTypeLink.h"
// --- static initialiser: the class name, type list, descriptor, "Default" group and the properties ---

// The resource member definition.
inline cTequilaEffectResource::cTequilaEffectResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

REFLECT_STATICS(cDamageableBase, cBase, 0, cTypeLink(0))

REFLECT_REGISTRAR(cDamageableBaseRegistrar, sDamageableBaseRegistrar)

inline cDamageableBaseRegistrar::cDamageableBaseRegistrar() {
    static cPropertyGroup sEffects(cFxString("SpecialEffects"), cFxStringBuf("Special Effects"), &cDamageableBase::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cDamageableBase, "cTaggedEffectBase", mTaggedEffectBase, 20, 4);
    REFLECT_PROPERTY(cTequilaEffectResource, cDamageableBase, "cTequilaEffect", mTakingDamageEffect, 1, 4);
    REFLECT_PROPERTY(cTequilaEffectResource, cDamageableBase, "cTequilaEffect", mTakingHealingEffect, 1, 4);
    REFLECT_PROPERTY(cTequilaEffectResource, cDamageableBase, "cTequilaEffect", mDrowningEffect, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cDamageableBase, "sFloat", mDeadModelDecayTime, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cDamageableBase, "eSurfaceType", mSurfaceType, 1, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, cDamageableBase, "sUInt32", mNumLeftBehindCollisionNodes, 1, 4);
    static cPropertyGroupEnd sEffectsEnd;
    static cPropertyGroup sHealth(cFxString("Health_And_Damage"), cFxStringBuf("Collision and Health"), &cDamageableBase::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, cDamageableBase, "sFloat", mSmoulderingThreshold, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cDamageableBase, "sFloat", mBurningThreshold, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cDamageableBase, "sFloat", mCoolingRate, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cDamageableBase, "sFloat", mFlameDamageRate, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cDamageableBase, "sFloat", mFireDamageRate, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cDamageableBase, "sFloat", mRammingStrength, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cDamageableBase, "sFloat", mRammingResistance, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cDamageableBase, "sFloat", mDefaultDamageFactor, 1, 4);
    static cPropertyGroupEnd sHealthEnd;
}

