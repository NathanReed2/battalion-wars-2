// cAmbientAreaPointSoundBox: the ambient area sound whose area is a box around the object; and its static
// initialiser.
#include "game/cAmbientAreaPointSoundBox.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cSVector4PropertyDef.h"
#include "game/cCamera.h"
#include "game/cPhysicsObject.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/cCubicCurve.h"

// a point through a matrix
static inline void transformPoint(sVector4* out, const sVector4* p, const sVector4* matrix) {
    psXformPoint(out, p, matrix);
}

// the rigid inverse, as rigidInverse (vec_ops.h)
static inline void rigidInverseCut(sVector4* inverse, const sVector4* m) {
    invertRigidCut(inverse, m);
}

// a point seen from the frame of a matrix: the inverse an inline of its own
static inline void pointToFrameOf(sVector4* out, const sVector4* p, const sMatrix* frame) {
    sVector4 inverse[4];
    rigidInverseCut(inverse, frame->mRow);
    transformPoint(out, p, inverse);
}

REFLECT_REGISTER_PROPERTY(cAmbientAreaPointSoundBox)
REFLECT_SAVE(cAmbientAreaPointSoundBox)
REFLECT_CREATE(cAmbientAreaPointSoundBox)
REFLECT_ISKINDOF(cAmbientAreaPointSoundBox, cAmbientAreaPointSound)
REFLECT_RESOLVE(cAmbientAreaPointSoundBox, cAmbientAreaPointSound)

REFLECT_GET_CLASS(cAmbientAreaPointSoundBox)
REFLECT_PROPERTIES(cAmbientAreaPointSoundBox, cAmbientAreaPointSound)

cAmbientAreaPointSoundBox::cAmbientAreaPointSoundBox() {
    mAreaOfEffect.x = 20.0f;
    mAreaOfEffect.y = 10.0f;
    mAreaOfEffect.z = 5.0f;
    mAreaOfEffect.w = 0.0f;
}

cAmbientAreaPointSoundBox::~cAmbientAreaPointSoundBox() {
}

int cAmbientAreaPointSoundBox::getPool() {
    return 0;
}

void cAmbientAreaPointSoundBox::endCreate() {
}

// The nearest camera, in the box's frame, lies within half the extent on every axis
int cAmbientAreaPointSoundBox::isCameraInArea() {
    cCamera* camera = cameraFindNearestToPosition(&mPosition, 0);
    if (camera) {
        sVector4 position = camera->mPosition;
        sVector4 local;
        pointToFrameOf(&local, &position, reinterpret_cast<const sMatrix*>(&mRight));
        if (local.x <= mAreaOfEffect.x / 2.0f && local.y <= mAreaOfEffect.y / 2.0f && local.z <= mAreaOfEffect.z / 2.0f
            && local.x >= -(mAreaOfEffect.x * 0.5f) && local.y >= -(mAreaOfEffect.y * 0.5f) && local.z >= -(mAreaOfEffect.z * 0.5f)) {
            return 1;
        }
    }
    return 0;
}

// the offset turned by the box's rows
void cAmbientAreaPointSoundBox::randomizePosition(sVector4* position) {
    sVector4 offset;
    sVector4 rotated;
    offset.x = randomFloatBelow(mAreaOfEffect.x) - mAreaOfEffect.x / 2.0f;
    offset.z = randomFloatBelow(mAreaOfEffect.z) - mAreaOfEffect.z / 2.0f;
    offset.y = 0.0f;
    psXformDirWAfterHigh(&rotated, &offset, &mRight);
    position->x += rotated.x;
    position->z += rotated.z;
}

void cAmbientAreaPointSoundBox::onOneShotPlayed(sVector4*) {
}

void cAmbientAreaPointSoundBox::onUpdated() {
}

REFLECT_STATICS(cAmbientAreaPointSoundBox, cAmbientAreaPointSound, cAmbientAreaPointSoundBox::create, cTypeLink("cSoundBase"))

REFLECT_REGISTRAR(cAmbientAreaPointSoundBoxRegistrar, sAmbientAreaPointSoundBoxProperties)

inline cAmbientAreaPointSoundBoxRegistrar::cAmbientAreaPointSoundBoxRegistrar() {
    REFLECT_PROPERTY(cSVector4PropertyDef, cAmbientAreaPointSoundBox, "sVector4", mAreaOfEffect, 1, 16);
}
