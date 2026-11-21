// Reflected class. Base cWorldObject.
#ifndef GAME_CCAMERA_H
#define GAME_CCAMERA_H

#include "game/cWorldObject.h"
#include "game/cWaypointFollower.h"
#include "game/cMatrix4x4.h"

class cReflect;

class cCharacter;
class cClassDescriptor;
class cGame;
struct cObjectId;
class cSceneryCluster;
class cUnit;
class cWorld;
class cWorldObject;
struct sBounds;
struct sCollisionShape;
struct sContactNode;
struct sSphere;
struct sVector4;

class cCameraBase;
class cWaypoint;
struct sCameraSubject;
struct cObjectIdRef;
struct sMatrix;
class cPlayerControllerView;
class cTypeList;
struct cObjectCreateArgs;

// The view the camera drives.
struct sCameraView {
  u8 pad_000[0x2C0];
  sVector4 mPlacement[4];         // right, up, forward, position: copies the camera's here
  u8 pad_300[0x5C0 - 0x300];
  f32 mDistance;                  // x 0.5 is how far ahead the fade's world area reaches
  f32 mFogStart;                    // mDistance - (renderParamsScaledFarClip - renderParamsScaledFogDistance) of the render parameters
  u8 pad_5C8[4];
  f32 mAlphaFadeStart;                    // mDistance - (renderParamsScaledFarClip - renderParamsScaledAlphaDistance) of the render parameters
  f32 mFov;                       // the current field of view
  u8 pad_5D4[8];
  f32 mDetailScale;                    // cCharacter::onUpdate scales its detail distances by it (the nearest camera's view)
  u8 pad_5E0[0x60C - 0x5E0];
  f32 mLodBias;                   // the camera's mLodBias while its mInstanceFlags test 0x82, else 0
};

// One position of the camera's trail: a ring of 128
struct sCameraTrailNode {
  sVector4 mPosition;
  sCameraTrailNode* mpNext;
  sCameraTrailNode* mpPrev;
};

// The camera's trail of positions: a ring of 128 nodes
struct sCameraTrail {
    void reset();                                           // the camera's constructor inlines it

  sCameraTrailNode* mpFirst;
  sCameraTrailNode* mpLast;
  f32 mTailSegmentLeft;
  u8 pad_0C[4];
  sCameraTrailNode mNodes[128];
  sVector4 mPointBehind;
  f32 mLagFraction;                            // above 0: a position joins the trail only when it moved; 0.3 at start
};

// What cameraShakeFromSource shakes the camera for (an explosion: cExplosion passes it)
struct sCameraShakeSource {
  sVector4 mPosition;
  f32 mDamage;                     // the explosion's first damage amount; cameraShakeFromSource does not read it
  f32 mInnerRadius;                // full strength inside it (times the settings' mExpMagnifier)
  f32 mOuterRadius;                // no shake beyond it
  f32 mStrength;
};

// mCamType: the enum type "eCameraType"
enum eCameraType {
    eCAMTYPE_STATIC,
    eCAMTYPE_CHASETARGET,
    eCAMTYPE_LOOKAT,
    eCAMTYPE_ISOMETRIC,
    eCAMTYPE_CIRCLECAM,
    eCAMTYPE_WAYPOINTCAM
};

// mInstanceFlags' bits: the flags type "eCamInstanceFlag"
enum eCamInstanceFlag {
    eCINST_FIRSTCAM = 0x1,
    eCINST_CUTCAM = 0x2,
    eCINST_SCREEN_1_CAM = 0x4,
    eCINST_SCREEN_2_CAM = 0x8,
    eCINST_PLAYER_CAM = 0x10,
    eCINST_SCREEN_3_CAM = 0x20,
    eCINST_SCREEN_4_CAM = 0x40,
    eCINST_FORCELODBIAS = 0x80
};

class cCamera : public cWorldObject {
public:
    REFLECT_DECLARE(cCamera)                                // writeProperties

    cCamera();
    virtual ~cCamera();
    virtual void onLevelLoaded();                                  // sets the camera up for its type and target
    virtual int onUpdate();                                   // the per-frame update (1 = went on)
    virtual int getUpdateKey();                                   // a type mask

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    void takeLagFrom(cWorldObject*);                         // the lag data of the unit (or of mBase)
    void aimAt(sVector4*);                                   // turns the placement towards the point
    void aimAlong(const sVector4*);                          // turns the placement along the direction
    bool updateView();                                      // field of view and placement into the view; 0 without a view

    static cTypeList sBaseTypes;

  cCameraBase* mBase;                          // property mBase: the settings (field of view, lag, shake)
  sCameraView* mpView;                         // 0 while the camera has no view
  u32 mPlayer;                                 // index into gCurrentCameraIds, the current camera of each player
  u32 mPlayerId;                                  // -1 for camera flag 2; else 0-3 from the flags 0x6C
  s32 mCamType;                                // property mCamType (eCameraType); 0 none; CameraSetTarget sets 2 then, CameraSetWaypoint 5
  cWorldObject* mTarget;                       // property mTarget (registered as cEntity)
  s32 mStepState;                              // 0 idle (onLevelLoaded, at mStepLimit), 2 started by cameraStartStep, 1 counting
  s32 mStepLimit;                              // cameraStartStep: cameraStepsToTarget's result times the argument, truncated
  s32 mStepCount;                              // cameraUpdateStep adds 1 per call; at mStepLimit the player's flag (aimSetFrozen) is cleared and mStepState set to 0
  sVector4 mSavedPlacement[4];                 // cameraStartStep copies the placement here
  f32 mSavedYaw;                               // vectorCalcHeadingAndPitch of the saved forward row (atan2 of x, z)
  f32 mSavedPitch;                             // same call: -atan2 of y against the horizontal length
  u8 pad_F0[8];
  sVector4 mFocusOffset;
  cWaypointFollower mFollowerA;
  cWaypointFollower mFollowerB;
  cMatrix4x4 mPreviousPlacement;                         // starts as the identity (gIdentityMatrix)
  sVector4 mCurrentLagFactor;                  // starts as mLagFactor; interpolates it from mInitialLagFactor towards mLagFactor over mLagInterpolationTime, picks one of the two
  sVector4 mTargetPosition;                           // puts the target's position here
  sVector4 mVelocity;
  sVector4 mShakeAngles;                      // shake phase per axis (rad); advances by mShakeRates, wraps at 2 pi
  sVector4 mShakeRates;                       // shake speed per axis; sets it from the base mRotFreq (random, 0.5x to 1.5x), grows it
  f32 mShakeAmount;                           // shake strength: adds to it, decays it and zeroes it below the base mMinShakeRot; its sine-scaled rotation turns the view
  f32 mLagTimeLeft;                           // seconds left of the blend from mInitialLagFactor to mLagFactor
  f32 mElapsedTime;
  f32 mFov;                                   // the base's mFov at setup; gives it to the view
  f32 mFovAccel;
  cWaypoint* mCurrentWP;                      // property mCurrentWP
  u16 mFlags;                                 // bit 2: cCameraFade shows only the score bar of the HUDs
  u8 pad_2B2[2];
  f32 mFovScale;
  f32 mFollowFractionLow;
  f32 mFollowFractionHigh;
  f32 mFollowFractionMid;
  f32 mTimeSinceFallback;
  sVector4 mPlacement[4];                     // the placement as last gave it to the view
  u8 mbAltChase;
  u8 pad_309[3];
  f32 mAltChaseBlend;
  f32 mAltChaseTime;
  u8 pad_314[4];
  sCameraTrail mTrail;
  f32 mMaximumCameraSpeed;
  f32 mCurrentSpeed;
  u32 mInstanceFlags;                         // property mInstanceFlags: 2 / 0x10 / 8 / 0x6C / 1 / 0x11 are tested
    s32 mLodBias;                               // property mLodBias
    f32 mSpeedBoost;
    f32 mCameraSlide;                                // compared with kCameraSlideThreshold
    f32 mTransitionStartPitch;
    f32 mTransitionStartYaw;
    u8 pad_F5C[4];
    sVector4 mTransitionStartPosition;
    f32 mTransitionDuration;
    f32 mTransitionTime;
    f32 mTransitionDistance;
    u8 mTransitionFlags;
    u8 pad_F7D[3];
    f32 mTravelYaw;
    f32 mTravelTransition;
    f32 mEaseInTime;
    f32 mEaseOutTime;
    f32 mTransitionLift;
    f32 mSpeed;
    f32 mMinLagFraction;
    cPlayerControllerView* mpPlayer;                     // the player object that views through this camera (it points back)
    sVector4 mRelativeOffset;                         // camera type 7: the offset turned by the three angles and the target's heading
    f32 mRelativePitchOffset;                              // camera type 7: the third turn (about x)
    f32 mRelativeYaw;                              // camera type 7: the first turn (about y)
    f32 mRelativePitch;                              // camera type 7: the second turn (about x)
    u8 pad_FBC[4];
    sVector4 mLagFactor;                         // the base's "Lag data" group, or the unit's
    sVector4 mInitialLagFactor;
    f32 mLagInterpolationTime;
    f32 mTurnRate;
    u8 pad_FE8[0x1028 - 0xFE8];
  f32 mClampHeight;                          // lowest top of the destroyable objects found over the target, minus a margin; FLT_MAX when none
  f32 mClampBlend;                           // 0..1: moves it 0.1 per frame towards 1 while mClampFound, else towards 0
  u8 mClampFound;                            // found a destroyable object whose sDestroyBase::mCameraClampHeight applies
  u8 pad_1031[3];
  f32 mObstructionPull;
  f32 mObstructionPullRate;
  u8 mbHasLastFrame;
  u8 pad_103D[3];
  sVector4 mLastFramePosition;                         // the position of the last frame: takes 0.25 of it into the new position (x 0.75), then stores the new one here
  sVector4 mLastFrameDirection;                         // and the new forward direction here
  sVector4 mFreeLookOffset;                         // the free-look offset (x clamped to -0.5..0.2) while the camera follows another unit
};

extern cCamera* gLocalCameras[2];   // the camera of each local player; mFlags bit 2 is tested by the HUD code
// read through an inline: its result colours above the loop's pointer
inline cCamera* cameraOfLocalPlayer(u32 player) { return gLocalCameras[player]; }

extern "C" {
bool cameraSetTypeIfAllowed(cCamera*, int);  // returns it
void cameraAddShake(cCamera*, f32);              // adds the intensity (-1..1) to the shake
void cameraSetTarget(cCamera*, cReflect*, int, int);
void cameraShakeFromSource(cCamera*, const sCameraShakeSource*);   // shakes the camera by the distance to the source
void cameraStartTransition(cCamera*, int flags);         // 0x8 in mTransitionFlags when the running one is cut short, keeps bits 0xC, ors the flags, restarts the 0.3 s timer
void matrixRotateZ(sMatrix*, f32);                       // rotates rows 0 and 1 about Z by the angle, clears their w
f32 cameraNearestDistance(const sVector4*, cCamera**, int);
// cCamera's helpers that the per-type updates of cameraUpdate call
void cameraUpdateFollowFractions(cCamera* camera);
void cameraUpdateStep(cCamera* camera);
void cameraTakeSubjectSpeedAndLag(cCamera* camera, const sCameraSubject* subject);
void cameraLerpPoints(cCamera* camera, const sCameraSubject* subject, const sVector4* point, sVector4* first, sVector4* second,
                      sVector4* third);
void cameraSetPlacementFromFrame(cCamera* camera, const sMatrix* frame, const sMatrix* focusFrame, const sVector4* wanted, const sVector4* target,
                 const sVector4* fallback, const sVector4* altFrom, const sVector4* focus, const cObjectIdRef* ignore, f32 pitchOffset);
void cameraApplyTilt(cCamera*, sMatrix* placement, f32* tilt);
sVector4 cameraBlendByWeight(cCamera* camera, const sVector4* a, const sVector4* b);
cCameraBase* cameraGetBase(cCamera* camera);
bool cameraIsSlideAboveThreshold(cCamera* camera);
// the per-type updates (cameraUpdate), by mCamType: cCamera::onUpdate calls them
void cameraUpdateChaseTarget(cCamera* camera);
void cameraUpdateCircle(cCamera* camera);
void cameraUpdateType8(cCamera* camera);
void cameraUpdateTargetRelative(cCamera* camera);
void cameraUpdateIsometric(cCamera* camera);
void cameraUpdateLookAt(cCamera* camera);
void cameraUpdateFree(cCamera* camera, int usePad);
void cameraUpdateWaypoint(cCamera* camera);
bool cameraIsStepping(cCamera* camera);
bool cameraDetachView(cCamera* camera);
bool cameraMakeCurrent(cCamera* camera);
bool cameraSphereHitsContactTree(cCamera* owner, sSphere* sphere, sContactNode* node, sVector4* hit);
bool worldSegmentIsClear(cCamera* owner, const sVector4* from, const sVector4* to, const cObjectId* ignoreId, bool flag);
cUnit* playerGetLocalUnit(cPlayerControllerView* player);
cWorld* worldGetInstance();
const cClassDescriptor* destroyableObjectGetClass();  // &cDestroyableObject::sClass
const cClassDescriptor* sceneryClusterGetClass();  // &cSceneryCluster::sClass
f32 cameraAtan2Float(f32 y, f32 x);
f32 cameraCosFloat(f32 angle);
f32 cameraLiftedHeight(cCamera* camera, f32 height, f32 blend, f32* pitch, sVector4* previous);
f32 cameraSinFloat(f32 angle);
f32 cameraWrapAngle(cCamera*, f32 angle);
f32 mathAsinFloat(f32 x);  // as script_calls.h
f32 mathFastSqrt(f32 x);
f32 unitGetBlurAmount(cUnit* unit);
f32 unitGetBlurSpeed(cUnit* unit);
f32 worldGetWaterLevel(cWorld* world);
int cameraStepsToTarget(cCamera* camera, cWorldObject* target);
int gameIsFrontEnd(cGame* game);
sCollisionShape* collisionShapeIdentity(sCollisionShape* shape);
sContactNode* collisionShapeGetSolid(sCollisionShape* shape);
sMatrix* viewGetPlacement(sCameraView* view);
sVector4 cameraTrailAddPosition(sCameraTrail* trail, const sVector4* position);
sVector4 cameraTrailPointBehind(sCameraTrail* trail);
u8 mathFloatToU8(f32 x);
void boundsCopy(sBounds* dst, const sVector4* src);
void cameraBlendLagFactor(cCamera* camera);
void cameraComputeFov(cCamera* camera, f32* fov);
void cameraFadeSetEye(const sVector4* sphere);
void cameraFadeSetLookPoint(const sVector4* point);
void cameraLimitViewDistanceToWorld(cCamera* camera);
void cameraSelectFovAndAccel(cCamera* camera, f32* fov, f32* accel);
void cameraStepViewFov(cCamera* camera, f32 fov);
void cameraTrailPushPosition(sCameraTrail* trail, const sVector4* position);
void cameraTrailReset(sCameraTrail* trail);
void cameraUpdateScreenEffect(cCamera* camera);
void characterSetCameraFadeAlpha(cCharacter* character, u8 value);
void sceneryClusterSetCameraFadeAlpha(cSceneryCluster* cluster, u8 value);
void vec3DivideInPlace(sVector4* v, f32 divisor);
void vec4DefaultConstruct(sVector4*);
void viewSetPlacement(sCameraView* view, const sMatrix* placement);
void* playerViewsGetFirst();  // gPlayerViews
cCamera* cameraFindNearestToPosition(const sVector4* position, int needView);
void vec4CopyConstruct(sVector4* out, const sVector4* in);  // copy constructor (sphere)
int cameraGetWaypointCount(cCamera* camera, int first);
void cameraSetFov(cCamera* camera, f32 fov);  // the target field of view
void cameraSetFovAccel(cCamera* camera, f32 accel);
void cameraSetViewFov(cCamera* camera, f32 fov);
// cCamera
// cameraSetTypeIfAllowed, cameraAddShake and cameraSetTarget are declared in cCamera.h
void cameraSetWaypoint(cCamera* camera, cReflect* waypoint);
void cameraCopyPlacementFrom(cCamera* __restrict camera, cCamera* other);
sVector4* vectorCross(const sVector4* a, const sVector4* b, sVector4* out);
}

#endif
