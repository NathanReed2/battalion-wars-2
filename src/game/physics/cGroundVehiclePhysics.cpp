// cGroundVehiclePhysicsBase: movement parameters of a ground vehicle; and the physics controller made from them.
#include "game/cGroundVehiclePhysicsBase.h"
#include "game/cGroundVehiclePhysics.h"
#include "game/ReflectClass.h"
#include "game/cMemTag.h"
#include "game/cReflectionManager.h"
#include "game/cTypeLink.h"
#include "game/cPropertyGroup.h"

typedef cGroundVehiclePhysicsBase cGround;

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
    return cSurfaceVehiclePhysicsBase::isKindOf(descriptor);
}

REFLECT_RESOLVE(cGroundVehiclePhysicsBase, cSurfaceVehiclePhysicsBase)

const cClassDescriptor* cGround::getClass() const {
    return &sClass;
}

const cFxString* cGround::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cGroundVehiclePhysicsBase, cSurfaceVehiclePhysicsBase)

cGround::cGroundVehiclePhysicsBase() {
}

// the destructor the class inherits, defined inline here so the ground destructor inlines it
inline cSurfaceVehiclePhysicsBase::~cSurfaceVehiclePhysicsBase() {
}

void cGround::onLevelLoaded() {
    cSurfaceVehiclePhysicsBase::onLevelLoaded();
}

cGroundVehiclePhysics::cGroundVehiclePhysics(cSurfaceVehiclePhysicsBase* params, int handle) : cSurfaceVehiclePhysics(params, handle) {
}

cGroundVehiclePhysics::~cGroundVehiclePhysics() {
}

// the interface slots the controller class defines inline
f32 cSurfaceVehiclePhysics::getCollisionMass() {
    return getParams()->collisionMass;
}

f32 cSurfaceVehiclePhysics::getMomentOfInertia() {
    return getParams()->MomentOfInertia;
}

cFxString cGround::sClassName("cGroundVehiclePhysicsBase");
cTypeList cGround::sBaseTypes((cTypeLink("cSurfaceVehiclePhysicsBase")));
cClassDescriptor cGround::sClass(cFxString("cGroundVehiclePhysicsBase"), cFxString("cSurfaceVehiclePhysicsBase"),
                                 cGround::create, &cGround::sBaseTypes, 0);
static cPropertyGroup sGroundGroup(cFxString("Default"), cFxStringEmpty<cFxStringBuf>::sValue, &cGround::sClass);

// The registration object of the class: it registers no properties
REFLECT_REGISTRAR(cGroundRegistrar, sGroundRegistrar)

inline cGroundRegistrar::cGroundRegistrar() {
}
