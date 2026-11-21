// cGroundVehicleSoundBase: reflected sound class on top of cSurfaceVehicleSoundBase (cGroundVehicleEngineSoundBase); its destructor,
// constructor, factory and static data.
#include "game/cGroundVehicleSoundBase.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"

REFLECT_SAVE(cGroundVehicleSoundBase)

REFLECT_CREATE(cGroundVehicleSoundBase)

REFLECT_ISKINDOF(cGroundVehicleSoundBase, cSurfaceVehicleSoundBase)

REFLECT_RESOLVE(cGroundVehicleSoundBase, cSurfaceVehicleSoundBase)
REFLECT_GET_CLASS(cGroundVehicleSoundBase)
REFLECT_PROPERTIES(cGroundVehicleSoundBase, cSurfaceVehicleSoundBase)

cGroundVehicleSoundBase::cGroundVehicleSoundBase() {
}

void cGroundVehicleSoundBase::onLevelLoaded() {
    cSurfaceVehicleSoundBase::onLevelLoaded();
}

cGroundVehicleSoundBase::~cGroundVehicleSoundBase() {
}

// (__sinit)
REFLECT_STATICS(cGroundVehicleSoundBase, cSurfaceVehicleSoundBase, cGroundVehicleSoundBase::create, cTypeLink(0))

// The class registers no properties: its registrar has an empty constructor
REFLECT_REGISTRAR(cGroundVehicleSoundBaseRegistrar, sGroundVehicleSoundBaseRegistrar)

inline cGroundVehicleSoundBaseRegistrar::cGroundVehicleSoundBaseRegistrar() {
}
