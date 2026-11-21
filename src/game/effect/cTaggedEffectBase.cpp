// cTaggedEffectBase and cTaggedEffect (the effect it makes) and the effect pool.
#include "game/cTaggedEffectBase.h"
#include "game/cTaggedEffect.h"
#include "game/cSizeClassPool.h"
#include "game/cAnimatedModel.h"
#include "game/tequila.h"
#include "game/ReflectObject.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSFloatPropertyDef.h"

extern cMemTag gLevelTag;

REFLECT_SUPER_RESOLVE(cTaggedEffectBase)

void cTaggedEffectBase::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

REFLECT_SUPER_PROPERTIES(cTaggedEffectBase)

void cTaggedEffectBase::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cTaggedEffectBase::create(const cObjectCreateArgs* args) {
    cTaggedEffectBase* object = new (gReflectedTag, 0) cTaggedEffectBase;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    return object;
}

bool cTaggedEffectBase::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cBase::isKindOf(descriptor);
}

REFLECT_RESOLVE(cTaggedEffectBase, cBase)

const cClassDescriptor* cTaggedEffectBase::getClass() const {
    return &sClass;
}

const cFxString* cTaggedEffectBase::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cTaggedEffectBase, cBase)

cTaggedEffectBase::cTaggedEffectBase() {
    mAdditionalRadius = 0.0f;
    mChained = 0;
}

cTaggedEffect* cTaggedEffectBase::createEffect(void*, cModelNode*) const {
    return new (gEffectPool) cTaggedEffect;
}

void cTaggedEffectBase::onLevelLoaded() {
}

cTaggedEffect::cTaggedEffect() {
    mpNext = 0;
    mpAttach = 0;
    mTagType = 0;
    mbStopped = 0;
}

cTaggedEffect::~cTaggedEffect() {
}

void cTaggedEffect::update(cObject*) {
}

void cTaggedEffect::stop(cObject*) {
}

extern "C" void effectAttachToNode(cTaggedEffect* effect, cModelNode* node) {
    if (node) {
        effect->mpAttach = reinterpret_cast<cAttachPoint*>(&node->mRight);
    }
}

// The static initialiser
REFLECT_STATICS(cTaggedEffectBase, cBase, cTaggedEffectBase::create, (cTypeLink(0)))

REFLECT_REGISTRAR(cTaggedEffectRegistrar, sTaggedEffectRegistrar)

inline cTaggedEffectRegistrar::cTaggedEffectRegistrar() {
    static cObjectPropertyDef sChained("cTaggedEffectBase", "mChained", cTaggedEffectBase::registerProperty,
                                       offsetof(cTaggedEffectBase, mChained), 1, 4);
    static cSFloatPropertyDef sAdditionalRadius("sFloat32", "mAdditionalRadius", cTaggedEffectBase::registerProperty,
                                                offsetof(cTaggedEffectBase, mAdditionalRadius), 1, 4);
}

cSizeClassPool gEffectPool(&gLevelTag, 0);
