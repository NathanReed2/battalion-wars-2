// cObject: the root of the world's objects (reflected class on cEntity, never created itself), plus the constructor of
// the sound helper cGroundVehicleSounds that sits in front of it.
#include "game/cObject.h"
#include "game/cGroundVehicleSounds.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cPropertyGroupEnd.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cReflectionManager.h"
#include "game/cObjectId.h"

cGroundVehicleSounds::cGroundVehicleSounds(void* owner) : cSurfaceVehicleSounds(owner) {
}

REFLECT_SUPER_RESOLVE(cObject)
REFLECT_REGISTER_PROPERTY(cObject)
REFLECT_SUPER_PROPERTIES(cObject)

REFLECT_ISKINDOF(cObject, cEntity)

REFLECT_CLASS(cObject, cEntity)

cObject::~cObject() {
}

extern "C" cObject* objectFindLiveById(const s32* id) {
    cObjectHeader* found = cReflectionManager::get().findObject(*reinterpret_cast<const cObjectId*>(id));
    cObject* object = found ? static_cast<cObject*>(found) : 0;
    if (object && !(object->mFlags & 0x900000)) {
        return object;
    }
    return 0;
}

// the object is not hidden or destroyed (flags 0x100000 and 0x800000)
extern "C" bool objectIsLive(cObject* object) {
    return !(object->mFlags & 0x900000);
}

REFLECT_STATICS(cObject, cEntity, 0, cTypeLink(0))

REFLECT_REGISTRAR(cObjectRegistrar, sObjectRegistrar)

// The group and the flags' definition are the constructor's guarded statics
inline cObjectRegistrar::cObjectRegistrar() {
    static cPropertyGroup sGroup(cFxString("cObject"), cFxStringBuf(""), &cObject::sClass);
    static cSUInt32PropertyDef sFlagsDef("sUInt32", "SystemFlags", cObject::registerProperty, offsetof(cObject, mFlags), 1, 4);
    static cPropertyGroupEnd sEnd;
}
