// The reflected class cAnimationTriggeredEffect with its static initialiser.
#include "game/cCubicCurve.h"
#include "game/cAnimationTriggeredEffect.h"
#include "game/cAnimationTriggeredEffectChainItemBase.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cFxString8PropertyDef.h"
#include "game/kuju_ps.h"
#include "game/fastSqrt.h"
#include "game/sHeapArena.h"
#include "MSL/cmath"

// ---- cAnimationTriggeredEffect ----

REFLECT_REGISTER_PROPERTY(cAnimationTriggeredEffect)

REFLECT_SAVE(cAnimationTriggeredEffect)

REFLECT_CREATE(cAnimationTriggeredEffect)

REFLECT_ISKINDOF(cAnimationTriggeredEffect, cBase)

REFLECT_RESOLVE(cAnimationTriggeredEffect, cBase)
REFLECT_GET_CLASS(cAnimationTriggeredEffect)
REFLECT_PROPERTIES(cAnimationTriggeredEffect, cBase)

int cAnimationTriggeredEffect::getPool() {
    return 0;
}

void cAnimationTriggeredEffect::endCreate() {
}

cAnimationTriggeredEffect::cAnimationTriggeredEffect() {
    mTriggerHash = 0;
    mEffectChain = 0;
}

// runs the effect chain when the animation fires this effect's trigger
void cAnimationTriggeredEffect::trigger(cAnimatedModel* model, u32 hash) {
    if (hash == mTriggerHash && mEffectChain) {
        mEffectChain->trigger(model);
    }
}

void cAnimationTriggeredEffect::onLevelLoaded() {
    updateTriggerHash();
}

// the trigger string changed (set by name): its hash follows
void cAnimationTriggeredEffect::onPropertyChanged(cStringTemp name, int index) {
    if (name == cStringTemp("mTriggerString")) {
        updateTriggerHash();
    }
}

// 37 * h + c over a string's characters, made positive
static inline int stringHash(const cFxString8& name) {
    int h = 0;
    const char* chars;
    u32 length = name.length();
    chars = name.chars();
    for (int i = 0; length--; ++i) {
        h = h * 37 + chars[i];
    }
    return h < 0 ? -h : h;
}

void cAnimationTriggeredEffect::updateTriggerHash() {
    mTriggerHash = stringHash(mTriggerString);
}

// ---- reflection statics and property tables ----

REFLECT_STATICS(cAnimationTriggeredEffect, cBase, cAnimationTriggeredEffect::create, cTypeLink(0))

REFLECT_REGISTRAR(cAnimationTriggeredEffectRegistrar, sAnimationTriggeredEffectProperties)

inline cAnimationTriggeredEffectRegistrar::cAnimationTriggeredEffectRegistrar() {
    static cFxString8PropertyDef sTriggerString("cFxString8", "mTriggerString", cAnimationTriggeredEffect::registerProperty,
                                                offsetof(cAnimationTriggeredEffect, mTriggerString), 1, 4);
    static cObjectPropertyDef sEffectChain("cAnimationTriggeredEffectChainItemBase", "mEffectChain",
                                           cAnimationTriggeredEffect::registerProperty,
                                           offsetof(cAnimationTriggeredEffect, mEffectChain), 1, 4);
}
