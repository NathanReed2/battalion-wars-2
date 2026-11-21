// cScriptedSound (a sound a script plays) with its static reflection data and initialiser.
#include "game/cScriptedSound.h"
#include "game/cSoundBase.h"
#include "game/ReflectObject.h"
#include "game/ReflectBoilerplate.h"
#include "game/cObjectPropertyDef.h"

REFLECT_REGISTER_PROPERTY(cScriptedSound)
REFLECT_SAVE(cScriptedSound)
REFLECT_CREATE(cScriptedSound)

REFLECT_ISKINDOF(cScriptedSound, cObject)

REFLECT_RESOLVE(cScriptedSound, cObject)

REFLECT_GET_CLASS(cScriptedSound)

REFLECT_PROPERTIES(cScriptedSound, cObject)

int cScriptedSound::getPool() {
    return 0;
}

void cScriptedSound::endCreate() {
}

cScriptedSound::cScriptedSound() {
    mSound = 0;
}

cScriptedSound::~cScriptedSound() {
    if (mSound) {
        delete mSound;
        mSound = 0;
    }
}

void cScriptedSound::onLevelLoaded() {
    if (mSound && mSound->mHasLoop) {
        mSound = 0;
    }
}

// ---- the static reflection data and its initialiser ----

REFLECT_STATICS(cScriptedSound, cObject, cScriptedSound::create, cTypeLink(0))

REFLECT_REGISTRAR(cScriptedSoundRegistrar, sScriptedSoundRegistrar)

inline cScriptedSoundRegistrar::cScriptedSoundRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cScriptedSound, "cSoundBase", mSound, 1, 4);
}
