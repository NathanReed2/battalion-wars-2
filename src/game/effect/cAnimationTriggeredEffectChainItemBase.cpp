// cAnimationTriggeredEffectChainItemBase: the base of the effect items an animation triggers; it places each item's
// effect on the model (refreshTransform) and passes the model on to the next item of the chain.
#include "game/cAnimationTriggeredEffectChainItemBase.h"
#include "game/ReflectClass.h"
#include "game/ReflectObject.h"
#include "game/cAnimatedModel.h"
#include "game/cCharacter.h"
#include "game/cEnumPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSVector4PropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cFlagValue.h"
#include "game/cFlagsDescriptor.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/cMovementController.h"
#include "game/cPhysicsObject.h"
#include "game/kuju_ps.h"
#include "game/sVector4.h"
#include "game/cJoint.h"

typedef cAnimationTriggeredEffectChainItemBase cItemBase;

REFLECT_SUPER_RESOLVE(cAnimationTriggeredEffectChainItemBase)

extern "C" {
void matrixLayOnSurface(sVector4* matrix, const sVector4* normal);
}

void cItemBase::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

REFLECT_SUPER_PROPERTIES(cAnimationTriggeredEffectChainItemBase)

void cItemBase::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

bool cItemBase::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cBase::isKindOf(descriptor);
}

REFLECT_RESOLVE(cAnimationTriggeredEffectChainItemBase, cBase)

const cClassDescriptor* cItemBase::getClass() const {
    return &sClass;
}

const cFxString* cItemBase::getClassName() const {
    return &sClassName;
}

// (reflection functions)
REFLECT_PROPERTIES(cAnimationTriggeredEffectChainItemBase, cBase)

// The flags of mFlags
#define ITEM_FLAG(flag) cFlagValue(#flag, cItemBase::flag)

static cFlagsDescriptor sItemFlags("eAnimationTriggeredEffectChainItemFlags",
    ITEM_FLAG(IGNORE_ORIENTATION) | ITEM_FLAG(USE_TERRAIN_NORMAL) | ITEM_FLAG(USE_OFFSET));

cFxString cItemBase::sClassName("cAnimationTriggeredEffectChainItemBase");
cTypeList cItemBase::sBaseTypes((cTypeLink(0)));
cClassDescriptor cItemBase::sClass(cFxString("cAnimationTriggeredEffectChainItemBase"), cFxString("cBase"), 0,
                                   &cItemBase::sBaseTypes, 0);
static cPropertyGroup sItemGroup(cFxString("Default"), cFxStringEmpty<cFxStringBuf>::sValue, &cItemBase::sClass);

REFLECT_REGISTRAR(cItemBaseRegistrar, sItemBaseRegistrar)

// The property definitions: the registrar constructor's statics
inline cItemBaseRegistrar::cItemBaseRegistrar() {
    static cEnumPropertyDef s_mTag("eObjtag", "mTag", cItemBase::registerProperty, offsetof(cItemBase, mTag), 1, 4);
    static cObjectPropertyDef sDef("cAnimationTriggeredEffectChainItemBase", "mEffectChain", cItemBase::registerProperty,
                                   offsetof(cItemBase, mEffectChain), 1, 4);
    static cSUInt32PropertyDef s_mFlags("sUInt32", "mFlags", cItemBase::registerProperty, offsetof(cItemBase, mFlags), 1,
                                        4);
    static cSVector4PropertyDef sOffsetDef("sVector4", "mOffset", cItemBase::registerProperty,
                                           offsetof(cItemBase, mOffset), 1, 16);
}

cItemBase::cAnimationTriggeredEffectChainItemBase() {
    mTag = 0;
    mEffectChain = 0;
    mFlags = 0;
    psCopyVec4(mOffset, &gOrigin);
}

void cItemBase::trigger(cAnimatedModel* model) const {
    if (mEffectChain) {
        mEffectChain->trigger(model);
    }
}

void cItemBase::onLevelLoaded() {
}

extern "C" sMatrix* itemFindModelNodeMatrix(const cItemBase* item, const cAnimatedModel* model) {
    if (model && model->mpNode) {
        sContactNode* node = jointFindByKind(reinterpret_cast<cJoint*>(model->mpNode), (u16)item->mTag, 0);
        if (node) {
            return &node->mTransform;
        }
    }
    return 0;
}

// the effect's placement in the world: the model's matrix (or its node's), turned upright or onto the terrain
// under the character, with the item's offset added; the matrix is a static
sMatrix* cItemBase::refreshTransform(const cAnimatedModel* model) const {
    sVector4 up(0.0f, 1.0f, 0.0f, 0.0f);
    static f32 sTransform[4][4];        // plain floats (an sMatrix static would get an init guard)
    if (mTag && itemFindModelNodeMatrix(this, model)) {
        sMatrix* node = itemFindModelNodeMatrix(this, model);
        psCopyMtx44(sTransform, node);
    } else {
        psCopyMtx44(sTransform, model);
    }
    if (mFlags & IGNORE_ORIENTATION) {
        psCopyVec4(sTransform[2], &model->mMatrix[2]);
        matrixLayOnSurface(reinterpret_cast<sVector4*>(sTransform), &up);
    }
    if (mFlags & USE_TERRAIN_NORMAL) {
        psCopyVec4(sTransform[2], &model->mMatrix[2]);
        cUnit* owner = static_cast<cUnit*>(model->mpOwner);
        if (owner->isKindOf(&cCharacter::sClass)) {
            const cMovementController* controller = reinterpret_cast<const cMovementController*>(
                static_cast<cCharacter*>(owner)->getMoveController());
            // the controller's ground probe: the hit height and the hit normal
            bool hit = controller->mProbe.mHit.mPosition.y > -1.0f;
            const sVector4* normal = hit
                ? reinterpret_cast<const sVector4*>(reinterpret_cast<const u8*>(controller) + 0xB8) : &gAxisY;
            matrixLayOnSurface(reinterpret_cast<sVector4*>(sTransform), normal);
        }
    }
    if (mFlags & USE_OFFSET) {
        sVector4 offset;
        psXformDirWAfterHigh(&offset, mOffset, sTransform);
        psAddVec3(sTransform[3], sTransform[3], &offset);
    }
    return reinterpret_cast<sMatrix*>(sTransform);
}

extern "C" void matrixLayOnSurface(sVector4* matrix, const sVector4* normal);
