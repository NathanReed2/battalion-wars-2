// cProjectileSoundBase: the sounds a projectile makes, picked by distance, chance and activation delay.
#include "game/cProjectileSoundBase.h"
#include "game/cWriter.h"
#include "game/cFxStringBuf.h"
#include "game/cMemTag.h"
#include "game/cObjectCreateArgs.h"
#include "game/cReflectionManager.h"
#include "game/cClassDescriptor.h"
#include "game/cTypeLink.h"
#include "game/cPropertyGroup.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/ReflectClass.h"
#include "game/ReflectObject.h"

void cProjectileSoundBase::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cProjectileSoundBase::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cProjectileSoundBase::create(const cObjectCreateArgs* args) {
    cProjectileSoundBase* object = new (gReflectedTag, getPool()) cProjectileSoundBase;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cProjectileSoundBase::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cBase::isKindOf(descriptor);
}

REFLECT_RESOLVE(cProjectileSoundBase, cBase)

const cClassDescriptor* cProjectileSoundBase::getClass() const {
    return &sClass;
}

const cFxString* cProjectileSoundBase::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cProjectileSoundBase, cBase)

cProjectileSoundBase::cProjectileSoundBase() {
    mTravellingSoundBase = 0;
    mTravellingUnderwaterSoundBase = 0;
    mBySoundBase = 0;
    mByDistance = 5.0f;
    mByChance = 50.0f;
    mByActivationDelay = 0.5f;
}

int cProjectileSoundBase::getPool() {
    return 0;
}

void cProjectileSoundBase::endCreate() {
}

void cProjectileSoundBase::onLevelLoaded() {
}

cProjectileSoundBase::~cProjectileSoundBase() {
}

// (__sinit)
cFxString cProjectileSoundBase::sClassName("cProjectileSoundBase");
cTypeList cProjectileSoundBase::sBaseTypes((cTypeLink(0)));
cClassDescriptor cProjectileSoundBase::sClass(cFxString("cProjectileSoundBase"), cFxString("cBase"),
                                              cProjectileSoundBase::create, &cProjectileSoundBase::sBaseTypes, 0);
static cPropertyGroup sSoundGroup(cFxString("Default"), cFxStringEmpty<cFxStringBuf>::sValue, &cProjectileSoundBase::sClass);

REFLECT_REGISTRAR(cProjectileSoundRegistrar, sProjectileSoundRegistrar)

inline cProjectileSoundRegistrar::cProjectileSoundRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cProjectileSoundBase, "cSoundBase", mTravellingSoundBase, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cProjectileSoundBase, "cSoundBase", mTravellingUnderwaterSoundBase, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cProjectileSoundBase, "cSoundBase", mBySoundBase, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cProjectileSoundBase, "sFloat", mByDistance, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cProjectileSoundBase, "sFloat", mByChance, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cProjectileSoundBase, "sFloat", mByActivationDelay, 1, 4);
}
