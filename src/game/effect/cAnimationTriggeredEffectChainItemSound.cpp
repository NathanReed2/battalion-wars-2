// cAnimationTriggeredEffectChainItemSound: plays the sound when its animation triggers, at the placed matrix.
#include "game/cAnimationTriggeredEffectChainItemSound.h"
#include "game/cAnimationTriggeredEffectChainItemScript.h"
#include "game/cWriter.h"
#include "game/cFxStringBuf.h"
#include "game/cMemTag.h"
#include "game/cObjectCreateArgs.h"
#include "game/cReflectionManager.h"
#include "game/cClassDescriptor.h"
#include "game/cTypeLink.h"
#include "game/cPropertyGroup.h"
#include "game/cObjectPropertyDef.h"
#include "game/cResource.h"
#include "game/ReflectClass.h"
#include "game/cAnimatedModel.h"
#include "game/cSoundBase.h"
#include "game/cPhysicsObject.h"
#include "game/cWaterVehicleSounds.h"

typedef cAnimationTriggeredEffectChainItemSound cSound;
typedef cAnimationTriggeredEffectChainItemBase cItemBase;

// Script's destructor
cAnimationTriggeredEffectChainItemScript::~cAnimationTriggeredEffectChainItemScript() {
}

void cSound::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cSound::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cSound::create(const cObjectCreateArgs* args) {
    cSound* object = new (gReflectedTag, getPool()) cSound;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cSound::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cItemBase::isKindOf(descriptor);
}

REFLECT_RESOLVE(cAnimationTriggeredEffectChainItemSound, cAnimationTriggeredEffectChainItemBase)

const cClassDescriptor* cSound::getClass() const {
    return &sClass;
}

const cFxString* cSound::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cAnimationTriggeredEffectChainItemSound, cAnimationTriggeredEffectChainItemBase)

int cSound::getPool() {
    return 0;
}

void cSound::endCreate() {
}

cSound::cAnimationTriggeredEffectChainItemSound() {
    mSoundBase = 0;
}

void cSound::trigger(cAnimatedModel* model) const {
    if (model && mSoundBase && !mSoundBase->mHasLoop) {
        sMatrix* matrix = refreshTransform(model);
        if (matrix) {
            soundPlay(mSoundBase, 'ANM0', 0, &matrix->mRow[3], 0, 0, 0, 0);
        }
    }
    cItemBase::trigger(model);
}

void cSound::onLevelLoaded() {
}

cFxString cSound::sClassName("cAnimationTriggeredEffectChainItemSound");
cTypeList cSound::sBaseTypes((cTypeLink(0)));
cClassDescriptor cSound::sClass(cFxString("cAnimationTriggeredEffectChainItemSound"),
                                 cFxString("cAnimationTriggeredEffectChainItemBase"), cSound::create,
                                 &cSound::sBaseTypes, 0);
static cPropertyGroup scSoundGroup(cFxString("Default"), cFxStringEmpty<cFxStringBuf>::sValue, &cSound::sClass);

REFLECT_REGISTRAR(cSoundRegistrar, sSoundRegistrar)

// The registrar's statics as static data members of a class template, instantiated by the constructor's uses.
template <int N> struct sSoundProps {
    static char name[];
    static char typeName[];
    static cObjectPropertyDef sDef;
};
template <int N> char sSoundProps<N>::typeName[] = "cSoundBase";
template <int N> char sSoundProps<N>::name[] = "mSoundBase";
template <int N> cObjectPropertyDef sSoundProps<N>::sDef(typeName, name, cSound::registerProperty,
    offsetof(cSound, mSoundBase), 1, 4);
inline cSoundRegistrar::cSoundRegistrar() { (void)&sSoundProps<0>::sDef; }
