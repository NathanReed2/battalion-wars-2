// cAttackSustainReleaseEnvelope: the three phases of an advanced weapon's power envelope.
#include "game/cAttackSustainReleaseEnvelope.h"
#include "game/cPhase.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cObjectPropertyDef.h"

// cAttackSustainReleaseEnvelope: registerProperty, save, create, isKindOf,
// getClass, getClassName
REFLECT_REGISTER_PROPERTY(cAttackSustainReleaseEnvelope)
REFLECT_SAVE(cAttackSustainReleaseEnvelope)
REFLECT_CREATE(cAttackSustainReleaseEnvelope)
REFLECT_ISKINDOF(cAttackSustainReleaseEnvelope, cEntity)

// resolve
REFLECT_RESOLVE(cAttackSustainReleaseEnvelope, cEntity)
REFLECT_GET_CLASS(cAttackSustainReleaseEnvelope)

REFLECT_PROPERTIES(cAttackSustainReleaseEnvelope, cEntity)

cAttackSustainReleaseEnvelope::cAttackSustainReleaseEnvelope() {
    mPhases[0] = 0;
    mPhases[1] = 0;
    mPhases[2] = 0;
}

int cAttackSustainReleaseEnvelope::getPool() {
    return 0;
}

void cAttackSustainReleaseEnvelope::endCreate() {
}

cPhase* cAttackSustainReleaseEnvelope::getPhase(u32 index) {
    if (index < 3) {
        return mPhases[index];
    }
    return 0;
}

cAttackSustainReleaseEnvelope::~cAttackSustainReleaseEnvelope() {
}

// static initialiser
REFLECT_STATICS(cAttackSustainReleaseEnvelope, cEntity, cAttackSustainReleaseEnvelope::create, cTypeLink(0))

REFLECT_REGISTRAR(cAttackSustainReleaseEnvelopeRegistrar, sAttackSustainReleaseEnvelopeRegistrar)

inline cAttackSustainReleaseEnvelopeRegistrar::cAttackSustainReleaseEnvelopeRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cAttackSustainReleaseEnvelope, "cPhase", mPhases, 3, 4);
}
