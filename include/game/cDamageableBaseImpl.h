// The inline functions cDamageableBase.cpp defines after its static initialiser: cReflect's and cEntity's
// empty virtuals, sProbeMaterial / cDestroyableMaterial's implementations and the destructors.
#ifndef GAME_CDAMAGEABLEBASEIMPL_H
#define GAME_CDAMAGEABLEBASEIMPL_H

int cReflect::skipsSave() {
    return 0;
}

void cReflect::onPropertyChanged(const cFxString&, int) {
}

int cReflect::isRoot() {
    return 0;
}

// no effect
cTequilaEffect* cDestroyableMaterial::getDrowningEffect() {
    return 0;
}

cTequilaEffect* cDestroyableMaterial::getTakingDamageEffect() {
    return 0;
}

cTequilaEffect* cDestroyableMaterial::getTakingHealingEffect() {
    return 0;
}

inline cEffectHandle::~cEffectHandle() {
}

s8 cDestroyableMaterial::getSurface() {
    return -1;
}

bool sProbeMaterial::isOnFire() {
    return mbOnFire != 0;
}

// x clamped to lo..hi, each bound kept through a conditional assignment
static inline f32 clampIf(f32 x, f32 lo, f32 hi) {
    f32 d = hi - x;
    if (d >= 0.0f) {
        hi = x;
    }
    d = hi - lo;
    if (d < 0.0f) {
        hi = lo;
    }
    return hi;
}
// the damage taken as a fraction, 0-1
f32 sProbeMaterial::getDamageFraction() {
    f32 fraction = (100 - getHealthPercent()) / 100.0f;
    return clampIf(fraction, 0.0f, 1.0f);
}

f32 cDestroyableMaterial::getActionDamageScale(int) {
    return 1.0f;
}

f32 sProbeMaterial::getHealth() {
    return mCurrentHealth;
}

// full health
void sProbeMaterial::setFullHealth() {
    mCurrentHealth = (f32)getMaxHealth();
}

// the bits of mMaterialFlags (0: blast, 1: dying, 2: destroyed, 3: burnt, 5: damaged, 6: network)
int sProbeMaterial::isBurnt() {
    return (mMaterialFlags >> 3) & 1;
}

void sProbeMaterial::setBurnt() {
    mMaterialFlags |= 0x8;
}

int sProbeMaterial::isDestroyed() {
    return (mMaterialFlags >> 2) & 1;
}

void sProbeMaterial::setDestroyed() {
    mMaterialFlags |= 0x4;
}

int sProbeMaterial::takeDamagedFlag() {
    int flag = (mMaterialFlags >> 5) & 1;
    mMaterialFlags &= 0xDF;
    return flag;
}

void sProbeMaterial::setDamagedFlag() {
    mMaterialFlags |= 0x20;
}

int sProbeMaterial::isDying() {
    return (mMaterialFlags >> 1) & 1;
}

int sProbeMaterial::hasNetworkFlag() {
    return (mMaterialFlags >> 6) & 1;
}

void sProbeMaterial::setNetworkFlag() {
    mMaterialFlags |= 0x40;
}

void sProbeMaterial::setBlastFlag() {
    mMaterialFlags |= 0x1;
}

// clears the bits of the mask
void sProbeMaterial::clearMaterialFlags(int mask) {
    mMaterialFlags &= (u8)~mask;
}

// sets the bits of the mask
void sProbeMaterial::setMaterialFlags(int mask) {
    mMaterialFlags |= mask;
}

u32 sProbeMaterial::getMaterialFlags() {
    return mMaterialFlags;
}

inline sProbeMaterial* cProbeMaterialInterface::getMaterial() {
    return (sProbeMaterial*)this;
}

inline void cEntity::onLevelStart() {
}

inline cDamageableBase::~cDamageableBase() {
}

// destroys the table bucket (unlinks every node, link offset 4)
inline cPropertyDefList::~cPropertyDefList() {
    slistUnlinkAll(this, 4);
}

// the definitions (link offset 8), the description, the name
inline cPropertyGroup::~cPropertyGroup() {
    if (&mpFirst) {
        slistUnlinkAll(&mpFirst, 8);
    }
}

// the name, then the resource
inline cTequilaEffectResource::~cTequilaEffectResource() {
}

inline cSUInt32PropertyDef::~cSUInt32PropertyDef() {
}

#endif
