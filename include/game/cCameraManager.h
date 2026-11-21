// The camera manager: switches a player's camera, fades the
// screen, and tells the camera mode.
#ifndef GAME_CCAMERAMANAGER_H
#define GAME_CCAMERAMANAGER_H

#include "game/gtypes.h"
#include "game/cObjectId.h"

class cCamera;

// What setCamera returns: the camera the
// player had before.
struct sPreviousCamera {
    sPreviousCamera() {}
    sPreviousCamera(const sPreviousCamera& other) : mPrevious(other.mPrevious) {}

  cObjectId mPrevious;
};

struct cCameraManager {
    cCameraManager();
    ~cCameraManager();
    static void operator delete(void*);                     // inline in the destructor

    sPreviousCamera setCamera(cObjectId, int);           // (SetCamera)
    bool switchCamera(cCamera*, cCamera*, int);
    bool setMode(int);                                      // the mode of the player 0 camera
    bool isMode6();                                         // the player 0 camera is in mode 6
    void fadeOut(f32);                                      // (CameraFade 1): gCameraFade.fadeOut
    void fadeIn(f32);                                       // (CameraFade 0): gCameraFade.fadeIn

  u32 mCurrentCameraId;
  u16 mFlags;                                  // bit 0: setCamera switched the camera
  u32 mPreviousCameraId;
  u32 mMode;
  u8 mbSwitching;
  f32 mFadeInSpeed;                                  // the constructor sets 1.0f
  f32 mFadeOutSpeed;                                  // the constructor sets 1.0f
};
extern cCameraManager gCameraManager;
extern cObjectId gCurrentCameraIds[2];                           // the current camera of each player (indexed by cCamera::mPlayer); [0] is the object PlayerAngleToTarget measures

#endif
