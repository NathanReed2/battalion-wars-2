// A unit's movement state machine: a table of 13 states gives each four callbacks: enter,
// update, decide (picks the next state) and exit.
#ifndef GAME_CSURFACEVEHICLECONTROLLER_H
#define GAME_CSURFACEVEHICLECONTROLLER_H

#include "game/cVehicleController.h"
#include "game/sSteerState.h"
#include "game/sU8ColorAligned.h"

class cHitHandler;

class cNetMotionMessage;
class cUnitNetSender;
struct sVector4;

// The target block of the controller: the start values the controller hands out.
struct sSteerTarget {
    void restart(f32 weight);

  f32 mSpeedLimit;                   // set to 1000.0f when the unit is handed to the physics
  u8 pad_04[4];
  sVector4 mPush;
  u8 pad_18[0x59 - 0x18];
  u8 mFlag;
  u8 pad_5A[0x70 - 0x5A];
  f32 mWeight;
};

class cSurfaceVehicleController;
struct sActionQuery;

// One state of the table; the
// third word is zero in every entry.
typedef void (*StateFunction)(cSurfaceVehicleController*);
struct sStateEntry {
    sStateEntry(StateFunction enter, StateFunction update, StateFunction lateUpdate, StateFunction decide, StateFunction exit);

  StateFunction mEnter;
  StateFunction mUpdate;
  StateFunction mLateUpdate;              // zero in every entry; called when set
  StateFunction mDecide;
  StateFunction mExit;
};

class cSurfaceVehicleController : public cVehicleController {
public:
    cSurfaceVehicleController(cMovingUnit* unit);
    ~cSurfaceVehicleController();
    f32 getTurnRate() {
        f32 rate = mTurnRate;
        return rate;
    }
    virtual void updateSteering();
    virtual void updateGroundContact();
    virtual f32 stepTurnRate(f32 arg);
    virtual int hasReachedGoal();
    virtual f32 getSpeed();
    virtual f32 getMinSlopeNormalY();                                   // returns a constant
    virtual f32 getPushLengthSq();
    virtual void stopMotion();
    virtual void goalChanged();
    virtual void setUnitPlacement(const sMatrix* placement);
    virtual void resetMovement();
    virtual int getNextPathPosition(sVector4* position);
    virtual void resetPathProgress();
    virtual void tiltToGround();
    virtual void updateWaterContact() = 0;

    // Callbacks of the 13 states; the number is the state id.
    void state0Enter();
    void state0Update();
    void state0Decide();
    void state0Exit();
    void state1Enter();
    void state1Update();
    void state1Decide();
    void state1Exit();
    void state2Enter();
    void state2Update();
    void state2Decide();
    void state2Exit();
    void state3Enter();
    void state3Update();
    void state3Decide();
    void state3Exit();
    void state4Enter();
    void state4Update();
    void state4Decide();
    void state4Exit();
    void state5Enter();
    void state5Update();
    void state5Decide();
    void state5Exit();
    void state6Enter();
    void state6Update();
    void state6Decide();
    void state6Exit();
    void state7Enter();
    void state7Decide();
    void state7Exit();
    void state8Enter();
    void state8Update();
    void state8Decide();
    void state8Exit();
    void state9Enter();
    void state9Update();
    void state9Decide();
    void state9Exit();
    void state10Enter();
    void state10Update();
    void state10Decide();
    void state10Exit();
    void state11Enter();
    void state11Update();
    void state11Decide();
    void state11Exit();
    void state12Enter();
    void state12Update();
    void state12Decide();
    void state12Exit();

    int wantsReverse();                                     // the steering input points behind the unit
    int wantsReverse2();
    int wantsForward();
    int wantsForward2();
    int isAtTarget(const sTargetNode* target);
    int isAwayFromTarget(const sTargetNode* target);
    void resetAim();
    void resetMove();
    void resetDrive();

  sSteerTarget mSteerState;
  u8 pad_2C4[4];
  sVector4 mLastSteering;               // set to the origin when goalChanged picks the state
  f32 mDriveDirX;
    f32 mDriveDirZ;
  u8 mbAddHeadingOffset;                     // adds mSeatIndex to the heading
  u8 pad_2E1[3];
  f32 mHeadingOffset;
  u8 mbTurretAimGiven;                     // 1: the turret and barrel targets are given (mTurretTarget / mInputDown)
  u8 mbTurretAimPending;
    u8 pad_2EA[2];
    f32 mTurretTarget;
  f32 mBarrelTarget;
  f32 mDriveSpeed;
  f32 mHeadingX;
    f32 mHeadingZ;
  u8 mbAvoiding;
  u8 pad_301[3];
  f32 mAvoidTime;
  u8 mbAvoidLeft;
  u8 mbAvoidRight;
  u8 pad_30A[2];
  f32 mAvoidDirX;
  f32 mAvoidDirZ;
  f32 mWantedSpeed;
  u8 mbHadSteerTarget;
  u8 mbHadLegs;
  u16 mNextLegIndex;
  u8 mbPassedLegPoint;
  u8 mbHasLegs;
  u8 pad_31E[2];
  f32 mCrossTrackDistance;
  f32 mAngleToLegOut;
  f32 mAngleToLegIn;
  f32 mHeadingError;
  f32 mDistanceToTarget;
  u8 mbFollowOrderLeg;
  u8 mbInsideSceneryCluster;
  u8 pad_336[0x338 - 0x336];
  f32 mBendSpeedLimit;                    // mInputLeft is kept below it
  f32 mLegFractionLeft;
  f32 mLegPointX;
  f32 mLegPointZ;
  int mStuckFrames;
  s16 mProbeCountdown;                    // frames to the next ground probe
  u8 pad_34E[2];
  f32 mMaxPitchStep;                    // a turn rate per frame
  u8 mbBraking;                     // sets it when the throttle is released (1) or opposes the speed
  u8 pad_355[0x358 - 0x355];
  f32 mTurnRate;                  // damped by turnDamping, clamped to maxTurnRate, the matrix turned by it
  f32 mCommandedSpeed;
  f32 mRollAngle;                    // the roll angle moveKinematic gives the matrix
  f32 mSteer364;                  // cSurfaceVehicle::onKilled stores the other unit's local x and z (negated) here, cSurfaceVehiclePhysics::tumble reads their signs
  f32 mSteer368;
  int mEnteredState;                    // the state whose enter function ran last; mStateId is the one asked for
  int mStateId;
  u8 mbPathClear;
  u8 pad_375[3];
  f32 mCommandedSpeedRatio;
  f32 mActualSpeedRatio;
  f32 mThrottle;
  f32 mSpeedErrorRate;
  f32 mSpeedErrorIntegral;
  f32 mSpeedError;                    // the speed error of the last frame
  f32 mEngineScale;                    // 100 at construction
  f32 mEngineDamping;
  f32 mEngineError;
  f32 mThrottleMin;
  f32 mThrottleMax;
  u8 mbDrivingOffCarrier;
  u8 mbRemoteOrderSteering;
  u8 pad_3A6[0x3A8 - 0x3A6];

    static sStateEntry sStates[13];
};

// The state machine's own functions; the controller is the first argument.
extern "C" {
void steerSeekStopped(cSurfaceVehicleController*);                        // steers to mGoal.mDestination, then steerSumPushes
void steerSeekTarget(cSurfaceVehicleController*, int);
void steerFaceTarget(cSurfaceVehicleController*);
void steerFollowWaypoint(cSurfaceVehicleController*, int);
void steerSumPushes(cSurfaceVehicleController*, const sVector4* axis);
void steerTurnTowardsHeading(cSurfaceVehicleController*);
void steerMeasureOrderLeg(cSurfaceVehicleController*);
void steerProbeTerrainBehind(cSurfaceVehicleController*);
void steerStop(cSurfaceVehicleController*);
void steerSeekMoving(cSurfaceVehicleController*);
void steerFollowWaypointStopped(cSurfaceVehicleController*);
void steerFollowRoute(cSurfaceVehicleController*);
void vectorScaleLimited(cSurfaceVehicleController*, sVector4*, const sVector4*, f32, f32);
void steerDebugDrawHeading(cSurfaceVehicleController*, const u8*, const u8*, f32);   // empty
void steerStopTurnWhenStill(cSurfaceVehicleController*);
void steerDebugDrawState(cSurfaceVehicleController*);
int steerIsNearlyAtRest(cSurfaceVehicleController*);
void moveStopOrEndOrder(cSurfaceVehicleController*);
f32 mathSolveQuadraticScaled(cSurfaceVehicleController*, f32, f32, f32, f32);
void steerKeepBelowLimit(cSurfaceVehicleController*);
void steerClearTerrainFlags(cSurfaceVehicleController*);
void steerSetTerrainFlagsAt(cSurfaceVehicleController*, f32, f32);
void steerDebugDrawLeg(cSurfaceVehicleController*);
void debugPrintStripped(int, sVector4, sU8ColorAligned, f32, const char*, ...);
void steerEnterNewState(cSurfaceVehicleController*);
void steerRaiseQueryHeight(cSurfaceVehicleController*, sActionQuery*);
void steerSetDrive(cSurfaceVehicleController*, int, int, f32, f32, f32);
void steerSetDriveSpeed(cSurfaceVehicleController*, f32);
void steerSetTurretAim(cSurfaceVehicleController*, int, f32, f32);
void steerRequestTurretAim(cSurfaceVehicleController*, f32, f32);
f32 steerBendSpeedLimit(cSurfaceVehicleController* controller);
f32 steerGroundAboveOffset(cSurfaceVehicleController* controller, sVector4* offset);
f32 steerNextSpeed(cSurfaceVehicleController* controller, f32 speed);
f32 steerStopsBeforeGoal(cSurfaceVehicleController* controller, f32 speed);
f32 steerUpdateSpeedControl(cSurfaceVehicleController* controller);
void unitStateFillMotionMessage(cUnitNetSender* state, cNetMotionMessage* message);
void steerLiftOutOfGround(void* object);
void steerSettleAfterTumble(cHitHandler* handler);
void steerFollowGround(cSurfaceVehicleController* controller);
}

#endif
