// The reflected class cWaterVehicleSoundBase (the sounds of a water vehicle: spray loop, grounding damage).
#include "game/cWaterVehicleSoundBase.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cSoundBase.h"

REFLECT_REGISTER_PROPERTY(cWaterVehicleSoundBase)
REFLECT_SAVE(cWaterVehicleSoundBase)
REFLECT_CREATE(cWaterVehicleSoundBase)
REFLECT_ISKINDOF(cWaterVehicleSoundBase, cSurfaceVehicleSoundBase)
REFLECT_RESOLVE(cWaterVehicleSoundBase, cSurfaceVehicleSoundBase)
REFLECT_GET_CLASS(cWaterVehicleSoundBase)
REFLECT_PROPERTIES(cWaterVehicleSoundBase, cSurfaceVehicleSoundBase)

cWaterVehicleSoundBase::cWaterVehicleSoundBase() {
    mpSprayLoopSoundBase = 0;
    mpGroundingDamageSoundBase = 0;
}

void cWaterVehicleSoundBase::onLevelLoaded() {
    cSurfaceVehicleSoundBase::onLevelLoaded();
}

REFLECT_STATICS(cWaterVehicleSoundBase, cSurfaceVehicleSoundBase, cWaterVehicleSoundBase::create, cTypeLink(0))

REFLECT_REGISTRAR(cWaterVehicleSoundBaseRegistrar, sWaterVehicleSoundBaseRegistrar)

inline cWaterVehicleSoundBaseRegistrar::cWaterVehicleSoundBaseRegistrar() {
    static cObjectPropertyDef sSprayLoopSoundBase("cSoundBase", "mSprayLoopSoundBase", cWaterVehicleSoundBase::registerProperty,
                                                  offsetof(cWaterVehicleSoundBase, mpSprayLoopSoundBase), 1, 4);
    static cObjectPropertyDef sGroundingDamageSoundBase("cSoundBase", "mGroundingDamageSoundBase", cWaterVehicleSoundBase::registerProperty,
                                                        offsetof(cWaterVehicleSoundBase, mpGroundingDamageSoundBase), 1, 4);
}
