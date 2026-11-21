// cAdvancedWeapon, the advanced weapon (power bar, three phases, sound and effect), and cAdvancedWeaponBase, its reflected
// type: functions, reflection boilerplate, and the static initialiser (the type's property definitions).
#include "game/cAdvancedWeapon.h"
#include "game/cUnit.h"
#include "game/cAdvancedWeaponPowerBar.h"
#include "game/ReflectClass.h"
#include "game/ReflectObject.h"
#include "game/ReflectBoilerplate.h"
#include "game/cAnimatedModel.h"
#include "game/cEffectManager.h"
#include "game/cEffectDef.h"
#include "game/cSceneRenderer.h"
#include "game/frame_time.h"
#include "game/physics_calls.h"
#include "game/cMemTag.h"
#include "game/cTequilaEffect.h"
#include "game/cSoundBase.h"
#include "game/cWeaponSoundBase.h"
#include "game/cAttackSustainReleaseEnvelope.h"
#include "game/cTequilaEffectResource.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSUInt8PropertyDef.h"
#include "game/cEnumDescriptor.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cHUDUnitMarkerManager.h"
#include "game/cPhase.h"
#include "game/scalar_ops.h"

cAdvancedWeapon::cAdvancedWeapon(cAdvancedWeaponBase* type, cReflect* owner, sTreeNode* node, sTreeNode* parent)
    : cWeapon(type, owner, node, parent), mpAdvancedType(0) {
    mTime = 0.0f;
    mState = 3;
    mPhaseLevel = 0.0f;
    mbFireReady = 0;
    mbShotSpent = 0;
    mbTriggerHeld = 0;
    mOverheated = 0;
    mDamageScale = 1.0f;
    mChargeScale = 1.0f;
    if (type) {
        mpAdvancedType = type;
        mpPowerBar = new (gLevelTag, 0) cAdvancedWeaponPowerBar(mpAdvancedType);
    }
}

cAdvancedWeapon::~cAdvancedWeapon() {
}

int stateIncrement(s32* value, int) {
    return ++*value;
}

void cAdvancedWeapon::update(int) {
    cEffectManager* effects;
    f32 dt = gFrameTime;
    advancedWeaponUpdatePowerBar(this, dt);
    if (mState != 3) {
        cPhase* phase = advancedWeaponGetCurrentPhase(this);
        if (phase) {
            static_cast<cAdvancedWeaponStateCallback&>(*this).onState(mState, mTime, phase->getLevel(mTime));
            mTime += dt;
            if (mTime > phase->getTime()) {
                mTime = 0.0f;
                stateIncrement(&mState, 0);
            }
        }
    }
    cWeapon::update(1);
    if (advancedWeaponTypeGetPermanentEffect(mpAdvancedType)) {
        bool visible = false;
        if (mpNode) {
            sVector4 position = mpNode->mPosition;
            visible = isSphereInFrustum(0, &position, 0, advancedWeaponTypeGetPermanentEffect(mpAdvancedType)->mRadius);
            if (visible) {
                if (!mPermanentEffect.isActive()) {
                    effects = gEffectManager;
                    effects->start((const cEffectDef*)advancedWeaponTypeGetPermanentEffect(mpAdvancedType), &mPermanentEffect, 0, 0, 0);
                }
                effectHandleSetPositionXyz(&mPermanentEffect, &position);
                effectHandleSetOrientation(&mPermanentEffect, &mpNode->mRight);
            }
        }
        if (mPermanentEffect.isActive() && !visible) {
            mPermanentEffect.stop(0);
        }
    }
}

cObjectIdRef cAdvancedWeapon::fireShot(cObjectIdRef target, const sVector3* position) {
    return cWeapon::fireShot(target, position);
}

void cAdvancedWeapon::startCharge() {
    if (mOverheated) {
        return;
    }
    if (mState != 3) {
        return;
    }
    if (mAmmoInClip <= 0) {
        return;
    }
    if (mFlags & 0x40) {
        return;
    }
    mState = 0;
    mTime = 0.0f;
}

bool cAdvancedWeapon::isAdvancedWeapon() {
    return true;
}

void advancedWeaponSetTriggerHeld(cAdvancedWeapon* self, bool on) {
    if (on) {
        if (!self->mbTriggerHeld) {
            sWeaponSoundPlayer* player = self->mpSoundPlayer;
            if (player) {
                int flag = 1;
                cUnit* owner = self->mpOwner;
                if (owner && owner->mpPlayer && ((sWeaponPlayer*)owner->mpPlayer)->mpUnit) {
                    flag = 0;
                }
                player->startDraw(&self->mpNode->mPosition, flag);
            }
        }
        self->mbTriggerHeld = 1;
        self->startCharge();
    } else if (!on) {
        if (self->mbTriggerHeld) {
            if (self->mbTriggerHeld && self->mpSoundPlayer) {
                self->mpSoundPlayer->stopDraw();
            }
            u32 state = self->mState;
            self->mbTriggerHeld = 0;
            if (state <= 1) {
                self->mState = 2;
                self->mTime = 0.0f;
            }
        }
    }
}

int advancedWeaponIsTriggerHeld(cAdvancedWeapon* self) {
    return self->mbTriggerHeld;
}

void advancedWeaponUpdatePowerBar(cAdvancedWeapon* self, f32 frameTime) {
    if (self->mpPowerBar) {
        u8 rumbleAtMin;
        u8 rumbleAtMax;
        bool filling = false;
        if ((u32)self->mState <= 1) {
            filling = true;
            self->mpPowerBar->fill(frameTime);
        } else {
            self->mpPowerBar->drain(frameTime);
        }
        if (self->mOverheated && self->mpPowerBar->getValue() <= 0.0f) {
            self->mOverheated = 0;
        }
        rumbleAtMax = self->mpAdvancedType->mRumbleAtMaxPower;
        rumbleAtMin = self->mpAdvancedType->mRumbleAtMinPower;
        if ((rumbleAtMax || rumbleAtMin) && self->mpOwner && self->mpOwner->mpPlayer && filling && !self->mOverheated) {
            if (advancedWeaponGetPowerPercent(self) > 0.0f && advancedWeaponGetPowerPercent(self) < 100.0f) {
                f32 power = advancedWeaponGetPowerPercent(self) / 100.0f;
                f32 low = 0.0f;
                { f32 d = 1.0f - power; if (d < 0.0f) { power = 1.0f; } }
                { f32 d = power - low; if (d < 0.0f) { power = low; } }
                f32 inverse = 1.0f - power;
                u8 amount = (int)(rumbleAtMax * power + rumbleAtMin * inverse);
                playerStartRumble(reinterpret_cast<sDriver*>(self->mpOwner->mpPlayer), amount, amount, 0.0f);
            }
        }
    }
}

cPhase* advancedWeaponGetCurrentPhase(cAdvancedWeapon* self) {
    return advancedWeaponGetPhase(self, self->mState);
}

cPhase* advancedWeaponGetPhase(cAdvancedWeapon* self, u32 state) {
    cAdvancedWeaponBase* type = self->mpAdvancedType;
    if (type) {
        cAttackSustainReleaseEnvelope* envelope = advancedWeaponTypeGetAttackSustainReleaseEnvelope(type);
        if (envelope) {
            return envelope->getPhase(state);
        }
    }
    return 0;
}

f32 advancedWeaponGetDamageScale(cAdvancedWeapon* self) {
    return self->mDamageScale;
}

f32 advancedWeaponGetChargeScale(cAdvancedWeapon* self) {
    return self->mChargeScale;
}

f32 advancedWeaponGetPowerPercent(cAdvancedWeapon* self) {
    if (self->mpPowerBar) {
        f32 value = self->mpPowerBar->getValue();
        f32 limit = self->mpPowerBar->getLimit();
        return 100.0f * (value / limit);
    }
    return 0.0f;
}

f32 advancedWeaponGetPowerLimit(cAdvancedWeapon* self) {
    if (self->mpPowerBar) {
        return self->mpPowerBar->getLimit();
    }
    return 0.0f;
}

f32 advancedWeaponGetPowerValue(cAdvancedWeapon* self) {
    if (self->mpPowerBar) {
        return self->mpPowerBar->getValue();
    }
    return 0.0f;
}

cAdvancedWeaponBase* advancedWeaponGetType(cAdvancedWeapon* self) {
    return self->mpAdvancedType;
}

bool cAdvancedWeapon::wantsToFire(sWeaponPlayer* player) {
    if (player) {
        int fire = player->mbFireItemDisabled ? 0 : (player->mFireItemState & 1);
        advancedWeaponSetTriggerHeld(this, fire != 0);
        return mbFireReady;
    }
    return false;
}

void cAdvancedWeapon::interruptFiring() {
    advancedWeaponSetTriggerHeld(this, false);
    mbShotSpent = 1;
}

void* cAdvancedWeapon::getLaunchSound() {
    cWeaponSoundBase* set = mpSoundPlayer->mpSet;
    if (set) {
        if (mpPowerBar) {
            f32 ratio = mpPowerBar->getValue() / mpPowerBar->getLimit();
            ratio = clampInPlace(ratio, 0.0f, 1.0f);
            if (ratio > 0.66f) {
                if (set->mpFirePowerLevelHigh) {
                    return set->mpFirePowerLevelHigh;
                }
                return set->mLaunchSoundBase;
            } else if (ratio > 0.33f) {
                if (set->mpFirePowerLevelMedium) {
                    return set->mpFirePowerLevelMedium;
                }
                return set->mLaunchSoundBase;
            } else {
                if (set->mpFirePowerLevelLow) {
                    return set->mpFirePowerLevelLow;
                }
                return set->mLaunchSoundBase;
            }
        }
        return set->mLaunchSoundBase;
    }
    return 0;
}

void* cAdvancedWeapon::getDistantLaunchSound() {
    cWeaponSoundBase* set = mpSoundPlayer->mpSet;
    if (set) {
        if (mpPowerBar) {
            f32 ratio = mpPowerBar->getValue() / mpPowerBar->getLimit();
            ratio = clampInPlace(ratio, 0.0f, 1.0f);
            if (ratio > 0.66f) {
                if (set->mpFirePowerLevelHighDistant) {
                    return set->mpFirePowerLevelHighDistant;
                }
                return set->mDistantLaunchSoundBase;
            } else if (ratio > 0.33f) {
                if (set->mpFirePowerLevelMediumDistant) {
                    return set->mpFirePowerLevelMediumDistant;
                }
                return set->mDistantLaunchSoundBase;
            } else {
                if (set->mpFirePowerLevelLowDistant) {
                    return set->mpFirePowerLevelLowDistant;
                }
                return set->mDistantLaunchSoundBase;
            }
        }
        return set->mDistantLaunchSoundBase;
    }
    return 0;
}

void cAdvancedWeapon::stopFiringEffects() {
    mPermanentEffect.stop(0);
    cWeapon::stopFiringEffects();
}

bool cAdvancedWeapon::usesPowerBar() {
    return false;
}

// --- cAdvancedWeaponBase ---

REFLECT_REGISTER_PROPERTY(cAdvancedWeaponBase)

REFLECT_SAVE(cAdvancedWeaponBase)

REFLECT_CREATE(cAdvancedWeaponBase)

REFLECT_ISKINDOF(cAdvancedWeaponBase, sWeaponBase)

REFLECT_RESOLVE(cAdvancedWeaponBase, sWeaponBase)
REFLECT_GET_CLASS(cAdvancedWeaponBase)
REFLECT_PROPERTIES(cAdvancedWeaponBase, sWeaponBase)

cAdvancedWeaponBase::cAdvancedWeaponBase() {
    mAttackSustainReleaseEnvelope = 0;
    mAdvancedWeaponType = 0;
    mPowerUpTime = 1.0f;
    mPowerDownTime = 1.0f;
    mPowerBarMax = 1.0f;
    mRumbleAtMaxPower = 150;
    mRumbleAtMinPower = 50;
    mOverheatEffect = 0;
    mPermanentEffect = 0;
    mpOverheatSound = 0;
}

cAdvancedWeaponBase::~cAdvancedWeaponBase() {
}

int cAdvancedWeaponBase::getPool() {
    return 0;
}

void cAdvancedWeaponBase::endCreate() {
}

cAttackSustainReleaseEnvelope* advancedWeaponTypeGetAttackSustainReleaseEnvelope(cAdvancedWeaponBase* type) {
    return type->mAttackSustainReleaseEnvelope;
}

int cAdvancedWeaponBase::getAdvancedWeaponType() {
    return mAdvancedWeaponType;
}

f32 advancedWeaponTypeGetPowerUpTime(cAdvancedWeaponBase* type) {
    return type->mPowerUpTime;
}

f32 advancedWeaponTypeGetPowerDownTime(cAdvancedWeaponBase* type) {
    return type->mPowerDownTime;
}

f32 advancedWeaponTypeGetPowerBarMax(cAdvancedWeaponBase* type) {
    return type->mPowerBarMax;
}

void cAdvancedWeaponBase::onPropertyChanged(const cFxString&, int) {
}

cTequilaEffect* advancedWeaponTypeGetOverheatEffect(cAdvancedWeaponBase* type) {
    return type->mOverheatEffect;
}

cTequilaEffect* advancedWeaponTypeGetPermanentEffect(cAdvancedWeaponBase* type) {
    return type->mPermanentEffect;
}

cSoundBase* advancedWeaponTypeGetOverheatSound(cAdvancedWeaponBase* type) {
    return type->mpOverheatSound;
}

// --- static initialiser: the weapon type enum, the class's name, type list, descriptor, "Default" group and
// property definitions ---

#define ENUM_VALUE(name, value) cEnumValue(name, value)

// the resource members' definitions
inline cTequilaEffectResource::cTequilaEffectResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

static cEnumDescriptor sAdvancedWeaponType("eAdvancedWeaponType",
    ENUM_VALUE("AW_BAZOOKA", 1) | ENUM_VALUE("AW_FLAMETHROWER", 2) | ENUM_VALUE("AW_MISSILE", 4)
    | ENUM_VALUE("AW_CHAINGUN", 6) | ENUM_VALUE("AW_RIFLE", 7) | ENUM_VALUE("AW_MORTAR", 3)
    | ENUM_VALUE("AW_SHOTGUN", 5));

REFLECT_STATICS(cAdvancedWeaponBase, sWeaponBase, cAdvancedWeaponBase::create, cTypeLink(0))

REFLECT_REGISTRAR(cAdvancedWeaponBaseRegistrar, sAdvancedWeaponBaseRegistrar)

inline cAdvancedWeaponBaseRegistrar::cAdvancedWeaponBaseRegistrar() {
    REFLECT_PROPERTY(cEnumPropertyDef, cAdvancedWeaponBase, "eAdvancedWeaponType", mAdvancedWeaponType, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAdvancedWeaponBase, "cAttackSustainReleaseEnvelope", mAttackSustainReleaseEnvelope, 1, 4);
    REFLECT_PROPERTY(cTequilaEffectResource, cAdvancedWeaponBase, "cTequilaEffect", mOverheatEffect, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAdvancedWeaponBase, "cSoundBase", mpOverheatSound, 1, 4);
    REFLECT_PROPERTY(cTequilaEffectResource, cAdvancedWeaponBase, "cTequilaEffect", mPermanentEffect, 1, 4);
    static cPropertyGroup sPowerBar(cFxString("PowerBar"), cFxStringBuf("Power Bar"), &cAdvancedWeaponBase::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, cAdvancedWeaponBase, "sFloat32", mPowerBarMax, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cAdvancedWeaponBase, "sFloat32", mPowerUpTime, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cAdvancedWeaponBase, "sFloat32", mPowerDownTime, 1, 4);
    REFLECT_PROPERTY(cSUInt8PropertyDef, cAdvancedWeaponBase, "sUInt8", mRumbleAtMaxPower, 1, 1);
    REFLECT_PROPERTY(cSUInt8PropertyDef, cAdvancedWeaponBase, "sUInt8", mRumbleAtMinPower, 1, 1);
    static cPropertyGroupEnd sPowerBarEnd;
}
