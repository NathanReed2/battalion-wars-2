// cAnimationTriggeredEffectChainItemGroundImpact: plays the impact effect of the surface under the character when its animation triggers.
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
#include "game/cAnimatedModel.h"
#include "game/cImpactTableBase.h"
#include "game/cUnit.h"
#include "game/cWorld.h"
#include "game/cMovementController.h"
#include "game/cProbeHit.h"
#include "game/cPhysicsObject.h"
#include "game/kuju_ps.h"

typedef cAnimationTriggeredEffectChainItemGroundImpact cGround;
typedef cAnimationTriggeredEffectChainItemBase cItemBase;

extern "C" int moveIsObjectPickable(cMovementController* controller);
extern sVector4 gAxisX;
extern sVector4 gAxisZ;

void cGround::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cGround::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cGround::create(const cObjectCreateArgs* args) {
    cGround* object = new (gReflectedTag, getPool()) cGround;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cGround::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cItemBase::isKindOf(descriptor);
}

REFLECT_RESOLVE(cAnimationTriggeredEffectChainItemGroundImpact, cAnimationTriggeredEffectChainItemBase)

const cClassDescriptor* cGround::getClass() const {
    return &sClass;
}

const cFxString* cGround::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cAnimationTriggeredEffectChainItemGroundImpact, cAnimationTriggeredEffectChainItemBase)

int cGround::getPool() {
    return 0;
}

void cGround::endCreate() {
}

cGround::cAnimationTriggeredEffectChainItemGroundImpact() {
    mImpactTable = 0;
}

void cGround::trigger(cAnimatedModel* model) const {
    if (model && !model->mDetailLevelView0 && mImpactTable) {
        sMatrix* matrix = refreshTransform(model);
        if (matrix) {
            s8 surface = -1;
            cUnit* owner = static_cast<cUnit*>(model->mpOwner);
            if (owner && owner->isKindOf(&cUnit::sClass)) {
                cMovementController* controller = reinterpret_cast<cMovementController*>(owner->getMoveController());
                // the controller's ground probe found ground, and its flags do not block it
                if (controller && controller->mProbe.mHit.isHit() && !(controller->mProbe.mHit.mFlags & 0x10)) {
                    f32 waterLevel = gWorld->mWaterLevel;
                    if (moveIsObjectPickable(controller)) {
                        // lying on a bridge-like object: a flat matrix, surface 1
                        psCopyVec4(&matrix->mRow[0], &gAxisX);
                        psCopyVec4(&matrix->mRow[1], &gAxisY);
                        psCopyVec4(&matrix->mRow[2], &gAxisZ);
                        surface = 1;
                    } else if (owner->mPosition.y < waterLevel) {
                        surface = 4;
                    } else {
                        // the controller's ground probe
                        surface = controller->mProbe.mHit.getSurface();
                    }
                }
            }
            if (surface != -1) {
                cObjectId id;
                id.mValue = gNoObject[0];
                impactPlayAtMatrix(mImpactTable, surface, matrix, 0, id, 0, 1.0f);
            }
        }
    }
    cItemBase::trigger(model);
}

void cGround::onLevelLoaded() {
}

cFxString cGround::sClassName("cAnimationTriggeredEffectChainItemGroundImpact");
cTypeList cGround::sBaseTypes((cTypeLink(0)));
cClassDescriptor cGround::sClass(cFxString("cAnimationTriggeredEffectChainItemGroundImpact"),
                                 cFxString("cAnimationTriggeredEffectChainItemBase"), cGround::create,
                                 &cGround::sBaseTypes, 0);
static cPropertyGroup scGroundGroup(cFxString("Default"), cFxStringEmpty<cFxStringBuf>::sValue, &cGround::sClass);

REFLECT_REGISTRAR(cGroundRegistrar, scGroundRegistrar)

// The registrar's statics as static data members of a class template, instantiated by the constructor's uses.
template <int N> struct sGroundProps {
    static char name[];
    static char typeName[];
    static cObjectPropertyDef sDef;
};
template <int N> char sGroundProps<N>::typeName[] = "cImpactTableBase";
template <int N> char sGroundProps<N>::name[] = "mImpactTable";
template <int N> cObjectPropertyDef sGroundProps<N>::sDef(typeName, name, cGround::registerProperty,
    offsetof(cGround, mImpactTable), 1, 4);
inline cGroundRegistrar::cGroundRegistrar() { (void)&sGroundProps<0>::sDef; }
