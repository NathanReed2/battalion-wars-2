// cCameraManager: the camera manager.
#include "game/cCameraManager.h"
#include "game/cCamera.h"
#include "game/findObject.h"
#include "game/cCameraFade.h"
#include "game/sHeapArena.h"

extern u32 kColourByteBlack;                // the clear colour

// the initialiser is at the end of the file
cCameraManager gCameraManager;

cCameraManager::cCameraManager() {
    mCurrentCameraId = 0;
    mFlags = 0;
    mPreviousCameraId = 0;
    mMode = 0;
    mbSwitching = 0;
    mFadeInSpeed = 1.0f;
    mFadeOutSpeed = 1.0f;
}

inline void cCameraManager::operator delete(void* block) {
    heapReleaseNoop(block, sizeof(cCameraManager), 1, 10);
}

cCameraManager::~cCameraManager() {
}

sPreviousCamera cCameraManager::setCamera(cObjectId camera, int arg) {
    bool switched = false;
    cCamera* newCamera = static_cast<cCamera*>(findObject(camera));
    sPreviousCamera result;
    result.mPrevious = gCurrentCameraIds[newCamera->mPlayer];
    if (newCamera) {
        cCamera* previous = static_cast<cCamera*>(findObject(result.mPrevious));
        if (previous) {
            switched = switchCamera(newCamera, previous, arg);
        } else {
            switched = cameraMakeCurrent(newCamera);
        }
        cameraStartTransition(newCamera, 4);
    }
    if (switched) {
        mFlags |= 1;
    }
    return result;
}

bool cCameraManager::switchCamera(cCamera* camera, cCamera* previous, int copyState) {
    bool ok = false;
    if (cameraDetachView(previous) && cameraMakeCurrent(camera)) {
        if (copyState) {
            cameraCopyPlacementFrom(camera, previous);
        }
        ok = true;
    }
    return ok;
}

bool cCameraManager::setMode(int mode) {
    cObjectId id = gCurrentCameraIds[0];
    cCamera* camera = static_cast<cCamera*>(findObject(id));
    return camera ? cameraSetTypeIfAllowed(camera, mode) : false;
}

bool cCameraManager::isMode6() {
    cObjectId id = gCurrentCameraIds[0];
    cCamera* camera = static_cast<cCamera*>(findObject(id));
    if (camera && camera->mCamType == 6) {
        return true;
    }
    return false;
}

void cCameraManager::fadeOut(f32 seconds) {
    u32 colour = kColourByteBlack;
    gCameraFade.fadeOut(reinterpret_cast<const sU8Color*>(&colour), seconds);
}

void cCameraManager::fadeIn(f32 seconds) {
    u32 colour = kColourByteBlack;
    gCameraFade.fadeIn(reinterpret_cast<const sU8Color*>(&colour), seconds);
}
