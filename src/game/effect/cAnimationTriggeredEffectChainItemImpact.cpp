// cAnimationTriggeredEffectChainItemImpact: effect chain item that spawns the impact effect table's effects.
#include "game/cAnimationTriggeredEffectChainItemImpact.h"
#include "game/cAnimationTriggeredEffectChainItemGroundImpact.h"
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
#include "game/ReflectObject.h"
#include "game/cUnit.h"

typedef cAnimationTriggeredEffectChainItemImpact cImpact;
typedef cAnimationTriggeredEffectChainItemBase cItemBase;

// answers 0 (a virtual other classes share: cSurfaceVehicle, cBuildingImp, ...). This and the next function are
// cAnimationTriggeredEffectChainItemGroundImpact's out-of-line inline functions.
cUnitSensor* cUnit::getMoveController() {
    return 0;
}

// GroundImpact's destructor
cAnimationTriggeredEffectChainItemGroundImpact::~cAnimationTriggeredEffectChainItemGroundImpact() {
}

void cImpact::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cImpact::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cImpact::create(const cObjectCreateArgs* args) {
    cImpact* object = new (gReflectedTag, getPool()) cImpact;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cImpact::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cItemBase::isKindOf(descriptor);
}

REFLECT_RESOLVE(cAnimationTriggeredEffectChainItemImpact, cAnimationTriggeredEffectChainItemBase)

const cClassDescriptor* cImpact::getClass() const {
    return &sClass;
}

const cFxString* cImpact::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cAnimationTriggeredEffectChainItemImpact, cAnimationTriggeredEffectChainItemBase)

int cImpact::getPool() {
    return 0;
}

void cImpact::endCreate() {
}

cImpact::cAnimationTriggeredEffectChainItemImpact() {
    mImpactTable = 0;
}

void cImpact::trigger(cAnimatedModel* model) const {
    if (model && mImpactTable) {
        refreshTransform(model);
    }
    cItemBase::trigger(model);
}

void cImpact::onLevelLoaded() {
}

cFxString cImpact::sClassName("cAnimationTriggeredEffectChainItemImpact");
cTypeList cImpact::sBaseTypes((cTypeLink(0)));
cClassDescriptor cImpact::sClass(cFxString("cAnimationTriggeredEffectChainItemImpact"),
                                 cFxString("cAnimationTriggeredEffectChainItemBase"), cImpact::create,
                                 &cImpact::sBaseTypes, 0);
static cPropertyGroup sImpactItemGroup(cFxString("Default"), cFxStringEmpty<cFxStringBuf>::sValue, &cImpact::sClass);

REFLECT_REGISTRAR(cImpactItemRegistrar, sImpactItemRegistrar)

inline cImpactItemRegistrar::cImpactItemRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cImpact, "cImpactTableBase", mImpactTable, 1, 4);
}
