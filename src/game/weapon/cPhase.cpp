// The envelope's phase (cPhase): its reflection, constructor, level and registration; first, cMortarWeapon's usesPowerBar.
#include "game/cPhase.h"
#include "game/cMortarWeapon.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cEnumDescriptor.h"
#include "game/cEnumPropertyDef.h"
#include "game/cSFloatPropertyDef.h"

bool cMortarWeapon::usesPowerBar() {
    return true;
}

// cPhase: registerProperty, save, create, isKindOf, getClass, getClassName
REFLECT_REGISTER_PROPERTY(cPhase)
REFLECT_SAVE(cPhase)
REFLECT_CREATE(cPhase)
REFLECT_ISKINDOF(cPhase, cEntity)

// resolve
REFLECT_RESOLVE(cPhase, cEntity)
REFLECT_GET_CLASS(cPhase)

REFLECT_PROPERTIES(cPhase, cEntity)

cPhase::cPhase() {
    mPhase = 3;
    mTime = 0.0f;
    mValue = 0.0f;
}

int cPhase::getPool() {
    return 0;
}

void cPhase::endCreate() {
}

f32 cPhase::getTime() {
    return mTime;
}

f32 cPhase::getLevel(f32 time) {
    if (mTime > 0.0f) {
        switch (mPhase) {
        case PHASE_ATTACK:
            return mValue * (time / mTime);
        case PHASE_SUSTAIN:
            return mValue;
        case PHASE_RELEASE:
            return mValue * (1.0f - time / mTime);
        }
    }
    return 0.0f;
}

cPhase::~cPhase() {
}

// static initialiser
static cEnumDescriptor sPhaseType("ePhase",
    cEnumValue("PHASE_ATTACK", PHASE_ATTACK) | cEnumValue("PHASE_SUSTAIN", PHASE_SUSTAIN)
    | cEnumValue("PHASE_RELEASE", PHASE_RELEASE));

REFLECT_STATICS(cPhase, cEntity, cPhase::create, cTypeLink(0))

REFLECT_REGISTRAR(cPhaseRegistrar, sPhaseRegistrar)

inline cPhaseRegistrar::cPhaseRegistrar() {
    REFLECT_PROPERTY(cEnumPropertyDef, cPhase, "ePhase", mPhase, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPhase, "sFloat32", mTime, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPhase, "sFloat32", mValue, 1, 4);
}
