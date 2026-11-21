// Reflected class.
// The boats and submarines: two physics controllers (surfaced and submerged), the dive and surface state, the air of a submarine.
#ifndef GAME_CWATERVEHICLE_H
#define GAME_CWATERVEHICLE_H

#include "game/cSurfaceVehicle.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"
#include "game/cWaterVehicleController.h"

struct sTreeNode;
struct sVector4;

class cWaterVehicleBase;
class cWaterVehicleSounds;
class cModelNode;
class cSimpleTequilaTaggedEffect;
class cTaggedEffectBase;
class cObject;

class cWaterVehicle : public cSurfaceVehicle {
public:
    // cUnit overrides
    virtual cUnitBase* getInfo();
    virtual int getTargetClassMask();
    virtual bool isTransferable();
    virtual void updateDead();
    virtual int getMovementState(int);
    virtual void onModelSet();
    REFLECT_DECLARE(cWaterVehicle)
    virtual void* getWaterController();                                          // the water movement controller
    virtual void* getWaterMovementController();
    virtual f32 getAirAlarmPulse();                                          // the alpha of the HUD air bar
    virtual void animateJoints();                                             // also the rig's joint update; called each update
    virtual void updateTaggedEffects(cObject*, int);
    virtual void attachTaggedEffects(cObject*, cModelNode*, cTaggedEffectBase**, int);
    virtual void clearTaggedEffects();

    cWaterVehicle();
    virtual ~cWaterVehicle();
    static cReflect* create(const cObjectCreateArgs* args);
    static cTypeList sBaseTypes;

    // cSurfaceVehicle and cUnit overrides
    virtual void onLevelLoaded();
    virtual int onUpdate();
    virtual cUnitSensor* getMoveController();
    virtual cUnitSensor* getNavigationController();
    virtual f32 getFollowDistance();
    virtual f32 getExtraRadius();
    virtual void applyBlast(cReflect* source, f32 strength, sVector4* blast);
    virtual bool isOutOfAir();                                           // no air left
    virtual f32 getAir();                                             // mAir
    virtual f32 getDrownFraction();                                            // 1 - mAir
    virtual f32 getInvisibilityAlpha();
    virtual cOrder* createDefaultOrder(int);
    virtual int toggleDive();
    virtual int goInvisible();                                            // dives
    virtual int goVisible();                                            // surfaces
    virtual cUnitCarrierBase* getCarrierBase();
    virtual cSurfaceVehicleController* getSurfaceController();
    virtual cMovementController* getMovementController();
    virtual cSurfaceVehicleBase* getSurfaceVehicleBase() const;
    virtual cSurfaceVehiclePhysicsBase* getCurrentPhysicsBase();
    virtual cSurfaceVehiclePhysics* getPhysicsController();
    virtual cSurfaceVehiclePhysics* getSurfacePhysics();
    virtual f32 getDraft();
    virtual void updatePlacement();
    virtual void drawJoints();

    void clearSubmergeEffects();                                      // mSubmergeEffects = 0
    bool isSubmerged() { return mSubmerged > 0.9f; }
    int getBeachState();
    void setBeachState(u32 value);
    f32 getSubmerged();
    cSurfaceVehiclePhysics* getPhysics();
    cWaterVehicleBase* getBase();

  cWaterVehicleController mMovementController;          // the movement controller
  cSurfaceVehiclePhysics* mpPhysics;        // the surfaced controller (a cWaterVehiclePhysics), made from the base's physics base when the level loads
  cSurfaceVehiclePhysics* mpDivePhysics;    // the submerged one, when the base has an alternative physics base (mAltPhysicsBase)
  cWaterVehicleBase* mBase;       // "mBase"
  f32 mSubmerged;                 // over 0.9 the submarine is submerged
  f32 mAir;                       // 1.0 at the start; falls by a frame over mOxygenTime while submerged, refills over mOxygenRechargeTime
  f32 mAlarmTime;                 // the next low-air alarm (game seconds)
  f32 mAirAlarmPulse;                    // 255; pulsed while the air is low
  f32 mAlarmPeriod;
  f32 mAlarmStart;
  f32 mSprayLeft;                    // read by the spray-left reader
  f32 mSprayRight;                    // the spray-right reader
  u8 mPropellerCount;                     // the count of mpPropellerNodes
  u8 pad_A3D[3];
  f32 mPropellerAngle;
  f32 mPropellerSpeed;
  cModelNode* mpPropellerNodes[4];         // the propeller nodes
  u8 mRadarCount;                     // the count of mpRadarNodes
  u8 pad_A59[3];
  cModelNode* mpRadarNodes[4];         // the radar nodes
  f32 mRadarAngles[4];
  u8 mScopeCount;                     // the count of mpScopeNodes
  u8 pad_A7D[3];
  cModelNode* mpScopeNodes[4];         // the periscope nodes
  f32 mScopeAngles[4];
  f32 mScopeTargetAngles[4];
  f32 mScopeTimers[4];
  u8 mRudderCount;                     // the count of mpRudderNodes
  u8 pad_AC1[3];
  cModelNode* mpRudderNodes[2];         // the rudder nodes
  u8 mAileronCount;                     // the count of mpAileronNodes
  u8 pad_ACD[3];
  cModelNode* mpAileronNodes[2];         // the aileron (diving plane) nodes
  u8 mWasSubmerged;               // the submerged state the last update saw
  u8 mDiveFlag;                   // 1 while the dive behaviour (cSubmarineDiveOrder) submerges it, 0 while it surfaces
  u8 pad_ADA[2];
  f32 mViewAlliedTarget[2];                 // per local view, 255 when the view's player is allied, else 0
  f32 mViewAlliedFade[2];                 // eased towards mViewAlliedTarget
  f32 mCurrentViewFade;                    // the current view's mViewAlliedFade
  u8 mSavedAlphaLevel;
  u8 pad_AF1[3];
  u32 mBeachState;
  s32 mDiveAnimState;
  u8 mbBeached;                     // sent with mDiveFlag by cWaterVehicleNetState::sendState
  u8 pad_AFD[3];
  f32 mSinkTilt;                    // cSurfaceVehicle::updateDying clears it for a wreck
  cSimpleTequilaTaggedEffect* mSubmergeEffects[2];   // the base's mSubmergeChannelFXSlots effects
  u8 pad_B0C[4];
};

extern "C" {
int waterVehicleCanDive(cWaterVehicle* vehicle);  // cWaterVehicle: the submarine can go under here (terrain probe)
int waterVehicleCanSurface(cWaterVehicle* vehicle);  // cWaterVehicle
f32 waterVehicleGetWakeMotion(cWaterVehicle* vehicle);  // the wake motion scaled by the waterline distance
f32 waterVehicleGetWakeSpeed(cWaterVehicle* vehicle);  // the wake speed scaled by the waterline distance
bool waterVehicleDrawJointFilter(sTreeNode* node, cWaterVehicle* vehicle);
f32 waterVehicleGetSideSpray(cWaterVehicle* vehicle, const sVector4* side);
void waterVehicleFindSubmergeEffects(cWaterVehicle* vehicle);
void waterVehicleRefreshInvisDetection(cWaterVehicle* vehicle);
void waterVehicleSwapPhysics(cWaterVehicle* vehicle);
void waterVehicleUpdateSpray(cWaterVehicle* vehicle);
void waterVehicleUpdateSubmergeEffects(cWaterVehicle* vehicle);
void waterVehicleUpdateViewFade(cWaterVehicle* vehicle);
}

#endif
