// cVehicle: the abstract base of the surface and air vehicles (reflection, constructor, light flags, static initialiser).
#include "game/cVehicle.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"

REFLECT_SUPER(cVehicle)

REFLECT_SAVE(cVehicle)
REFLECT_ISKINDOF(cVehicle, cUnitCarrier)

REFLECT_RESOLVE(cVehicle, cUnitCarrier)
REFLECT_GET_CLASS(cVehicle)
REFLECT_PROPERTIES(cVehicle, cUnitCarrier)

cVehicle::cVehicle() {
    mLightFlags = 0;
}

void cVehicle::setLightFlags(u32 flags) {
    mLightFlags |= flags;
}

void cVehicle::clearLightFlags(u32 flags) {
    mLightFlags &= ~flags;
}

// static initialiser
REFLECT_STATICS(cVehicle, cUnitCarrier, 0, cTypeLink(0))

