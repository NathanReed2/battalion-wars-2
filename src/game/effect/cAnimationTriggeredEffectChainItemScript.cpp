// cAnimationTriggeredEffectChainItemScript: a script item of the chain; it adds nothing to the base (no properties).
#include "game/cAnimationTriggeredEffectChainItemScript.h"
#include "game/cAnimationTriggeredEffectChainItemImpact.h"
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

typedef cAnimationTriggeredEffectChainItemScript cScript;
typedef cAnimationTriggeredEffectChainItemBase cItemBase;

// Impact's destructor
cAnimationTriggeredEffectChainItemImpact::~cAnimationTriggeredEffectChainItemImpact() {
}

void cScript::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cScript::create(const cObjectCreateArgs* args) {
    cScript* object = new (gReflectedTag, getPool()) cScript;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cScript::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cItemBase::isKindOf(descriptor);
}

REFLECT_RESOLVE(cAnimationTriggeredEffectChainItemScript, cAnimationTriggeredEffectChainItemBase)

const cClassDescriptor* cScript::getClass() const {
    return &sClass;
}

const cFxString* cScript::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cAnimationTriggeredEffectChainItemScript, cAnimationTriggeredEffectChainItemBase)

int cScript::getPool() {
    return 0;
}

void cScript::endCreate() {
}

cScript::cAnimationTriggeredEffectChainItemScript() {
}

void cScript::trigger(cAnimatedModel* model) const {
    cItemBase::trigger(model);
}

void cScript::onLevelLoaded() {
}

cFxString cScript::sClassName("cAnimationTriggeredEffectChainItemScript");
cTypeList cScript::sBaseTypes((cTypeLink(0)));
cClassDescriptor cScript::sClass(cFxString("cAnimationTriggeredEffectChainItemScript"),
                                 cFxString("cAnimationTriggeredEffectChainItemBase"), cScript::create,
                                 &cScript::sBaseTypes, 0);
static cPropertyGroup scScriptGroup(cFxString("Default"), cFxStringEmpty<cFxStringBuf>::sValue, &cScript::sClass);

// the registrar: the class registers no properties
REFLECT_REGISTRAR(cScriptItemRegistrar, sScriptItemRegistrar)

inline cScriptItemRegistrar::cScriptItemRegistrar() {
}
