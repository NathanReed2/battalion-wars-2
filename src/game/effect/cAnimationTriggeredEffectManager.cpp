// cAnimationTriggeredEffectManager: the list of the animation-triggered effects, and the destructor of the Tequila effect chain item.
#include "game/cAnimationTriggeredEffectManager.h"
#include "game/cAnimationTriggeredEffectChainItemTequilaEffect.h"
#include "game/cAnimationTriggeredEffect.h"
#include "game/ReflectObject.h"
#include "game/cObjectPropertyDef.h"

typedef cAnimationTriggeredEffectManager cManager;

// the Tequila item's destructor
cAnimationTriggeredEffectChainItemTequilaEffect::~cAnimationTriggeredEffectChainItemTequilaEffect() {
}

void cManager::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cManager::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cManager::create(const cObjectCreateArgs* args) {
    cManager* object = new (gReflectedTag, getPool()) cManager;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cManager::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cBase::isKindOf(descriptor);
}

REFLECT_RESOLVE(cAnimationTriggeredEffectManager, cBase)

const cClassDescriptor* cManager::getClass() const {
    return &sClass;
}

const cFxString* cManager::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cAnimationTriggeredEffectManager, cBase)

int cManager::getPool() {
    return 0;
}

void cManager::endCreate() {
}

cManager::cAnimationTriggeredEffectManager() {
    mCount = 0;
    for (int i = 0; i < 100; i++) {
        mEffectArray[i] = 0;
    }
}

extern "C" void animEffectManagerTrigger(cManager* manager, cAnimatedModel* object, u32 hash) {
    for (u32 i = 0; i < manager->mCount; i++) {
        if (manager->mEffectArray[i]) {
            manager->mEffectArray[i]->trigger(object, hash);
        }
    }
}

// counts the used slots and fills the free ones from the next used slot after them
void cManager::onLevelLoaded() {
    mCount = 0;
    for (u32 i = 0; i < 100; i++) {
        if (mEffectArray[i] == 0) {
            for (u32 j = i + 1; j < 100; j++) {
                if (mEffectArray[j]) {
                    mEffectArray[i] = mEffectArray[j];
                    mEffectArray[j] = 0;
                    mCount++;
                    break;
                }
            }
        } else {
            mCount++;
        }
    }
}

extern "C" void animEffectManagerTriggerChecked(cManager* manager, cAnimatedModel* object, u32 hash) {
    if (manager && object) {
        animEffectManagerTrigger(manager, object, hash);
    }
}

// The static initialiser
REFLECT_STATICS(cAnimationTriggeredEffectManager, cBase, cManager::create, (cTypeLink(0)))

REFLECT_REGISTRAR(cManagerRegistrar, sManagerRegistrar)

inline cManagerRegistrar::cManagerRegistrar() {
    static cObjectPropertyDef sEffectArray("cAnimationTriggeredEffect", "mEffectArray", cManager::registerProperty,
                                           offsetof(cManager, mEffectArray), 100, 4);
}
