// cAmbientAreaPointSoundSphere: the ambient area sound whose area is a sphere around the object; and its static
// initialiser.
#include "game/cAmbientAreaPointSoundSphere.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cSFloatPropertyDef.h"
#include "game/physics_calls.h"
#include "game/cCamera.h"
#include "game/msl_math_calls.h"
#include "game/cCubicCurve.h"

REFLECT_REGISTER_PROPERTY(cAmbientAreaPointSoundSphere)
REFLECT_SAVE(cAmbientAreaPointSoundSphere)
REFLECT_CREATE(cAmbientAreaPointSoundSphere)
REFLECT_ISKINDOF(cAmbientAreaPointSoundSphere, cAmbientAreaPointSound)
REFLECT_RESOLVE(cAmbientAreaPointSoundSphere, cAmbientAreaPointSound)

REFLECT_GET_CLASS(cAmbientAreaPointSoundSphere)
REFLECT_PROPERTIES(cAmbientAreaPointSoundSphere, cAmbientAreaPointSound)

cAmbientAreaPointSoundSphere::cAmbientAreaPointSoundSphere() {
    mAreaOfEffect = 100.0f;
}

cAmbientAreaPointSoundSphere::~cAmbientAreaPointSoundSphere() {
}

int cAmbientAreaPointSoundSphere::getPool() {
    return 0;
}

void cAmbientAreaPointSoundSphere::endCreate() {
}

// The nearest camera is within the radius
int cAmbientAreaPointSoundSphere::isCameraInArea() {
    return cameraNearestDistance(&mPosition, 0, 0) <= mAreaOfEffect;
}

void cAmbientAreaPointSoundSphere::randomizePosition(sVector4* position) {
    f32 angle = randomFloatBelow(360.0f) - 180.0f;
    f32 radius = randomFloatBelow(mAreaOfEffect);
    position->x += radius * (f32)cos(angle);
    position->z += radius * (f32)sin(angle);
}

void cAmbientAreaPointSoundSphere::onOneShotPlayed(sVector4*) {
}

void cAmbientAreaPointSoundSphere::onUpdated() {
}

REFLECT_STATICS(cAmbientAreaPointSoundSphere, cAmbientAreaPointSound, cAmbientAreaPointSoundSphere::create, cTypeLink("cSoundBase"))

REFLECT_REGISTRAR(cAmbientAreaPointSoundSphereRegistrar, sAmbientAreaPointSoundSphereProperties)

inline cAmbientAreaPointSoundSphereRegistrar::cAmbientAreaPointSoundSphereRegistrar() {
    REFLECT_PROPERTY(cSFloatPropertyDef, cAmbientAreaPointSoundSphere, "sFloat32", mAreaOfEffect, 1, 4);
}
