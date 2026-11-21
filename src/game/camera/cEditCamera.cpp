// cEditCamera (the level editor's camera, a reflected entity) and its static initialiser.
#include "game/cEditCamera.h"
#include "game/cDestroyableMaterial.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cPropertyDefList.h"
#include "game/cPropertyGroup.h"
#include "game/cMatrix4x4PropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cTequilaEffectResource.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"

REFLECT_REGISTER_PROPERTY(cEditCamera)

REFLECT_SAVE(cEditCamera)

cReflect* cEditCamera::create(const cObjectCreateArgs* args) {
    cEditCamera* object = new (gReflectedTag, 0) cEditCamera;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    return object;
}

REFLECT_ISKINDOF(cEditCamera, cReflect)

REFLECT_RESOLVE(cEditCamera, cReflect)
REFLECT_GET_CLASS(cEditCamera)
REFLECT_PROPERTIES(cEditCamera, cReflect)

cEditCamera::cEditCamera()
    : mMatrix(gIdentityMatrix),
      mRoll(0.0f),
      mbActive(0) {
    if (!sCameras[0]) {
        sCameras[0] = this;
    } else if (!sCameras[1]) {
        sCameras[1] = this;
    }
}

cEditCamera::~cEditCamera() {
}

// (after the __sinit): cEntity::onLevelLoaded, cEntity.h's inline copy

// static initialiser
REFLECT_STATICS(cEditCamera, cReflect, cEditCamera::create, cTypeLink(0))

REFLECT_REGISTRAR(cEditCameraRegistrar, sEditCameraRegistrar)

inline cEditCameraRegistrar::cEditCameraRegistrar() {
    REFLECT_PROPERTY(cMatrix4x4PropertyDef, cEditCamera, "cMatrix4x4", mMatrix, 1, 0x40);
    REFLECT_PROPERTY(cSFloatPropertyDef, cEditCamera, "sFloat32", mRoll, 1, 4);
}

cEditCamera* cEditCamera::sCameras[2];
