// cAnimationTriggeredEffectChainItemTequilaEffect: effect chain item that starts a Tequila effect at the item's transform.
#include "game/cAnimationTriggeredEffectChainItemTequilaEffect.h"
#include "game/cAnimationTriggeredEffectChainItemSound.h"
#include "game/ReflectObject.h"
#include "game/cTequilaEffect.h"
#include "game/cTequilaEffectResource.h"
#include "game/cEffectManager.h"
#include "game/cEffectHandle.h"
#include "game/cAttachPoint.h"
#include "game/cSceneRenderer.h"
#include "game/cObjectPropertyDef.h"

typedef cAnimationTriggeredEffectChainItemTequilaEffect cTequila;
typedef cAnimationTriggeredEffectChainItemBase cItemBase;

// the Sound item's destructor
cAnimationTriggeredEffectChainItemSound::~cAnimationTriggeredEffectChainItemSound() {
}

void cTequila::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cTequila::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cTequila::create(const cObjectCreateArgs* args) {
    cTequila* object = new (gReflectedTag, getPool()) cTequila;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cTequila::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cItemBase::isKindOf(descriptor);
}

REFLECT_RESOLVE(cAnimationTriggeredEffectChainItemTequilaEffect, cAnimationTriggeredEffectChainItemBase)

const cClassDescriptor* cTequila::getClass() const {
    return &sClass;
}

const cFxString* cTequila::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cAnimationTriggeredEffectChainItemTequilaEffect, cAnimationTriggeredEffectChainItemBase)

cTequila::cAnimationTriggeredEffectChainItemTequilaEffect() {
    mTequilaEffect = 0;
}

void cTequila::trigger(cAnimatedModel* model) const {
    if (model && mTequilaEffect) {
        // the transform has the attach point's layout (position in the last row), as cDamageableBase uses it
        const cAttachPoint* attach = (const cAttachPoint*)refreshTransform(model);
        if (attach && isSphereInFrustum(0, &attach->mPosition, 1, mTequilaEffect->mRadius)) {
            cEffectHandle handle;
            gEffectManager->start(reinterpret_cast<const cEffectDef*>(mTequilaEffect), &handle, 0, 0, 0);
            handle.setAttachPoint(attach);
        }
    }
    cItemBase::trigger(model);
}

void cTequila::onLevelLoaded() {
}

int cTequila::getPool() {
    return 0;
}

void cTequila::endCreate() {
}

// The static initialiser
REFLECT_STATICS(cAnimationTriggeredEffectChainItemTequilaEffect, cAnimationTriggeredEffectChainItemBase, cTequila::create,
                (cTypeLink(0)))

REFLECT_REGISTRAR(cTequilaItemRegistrar, sTequilaItemRegistrar)

inline cTequilaEffectResource::cTequilaEffectResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

inline cTequilaItemRegistrar::cTequilaItemRegistrar() {
    static cTequilaEffectResource sTequilaEffect("cTequilaEffect", "mTequilaEffect", cTequila::registerProperty,
                                                 offsetof(cTequila, mTequilaEffect), 1, 4);
}
