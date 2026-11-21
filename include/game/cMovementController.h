// Base of a unit's control state machine.
#ifndef GAME_CMOVEMENTCONTROLLER_H
#define GAME_CMOVEMENTCONTROLLER_H

#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/sVectorXZ.h"
#include "game/sTileRef.h"
#include "game/cPoolItem.h"
#include "game/cGrowPoolListBase.h"
#include "game/fastSqrt.h"
#include "game/cGroundProbe.h"
#include "game/sTargetNode.h"
#include "game/cPathWorldQuery.h"

class cCharacterMovementController;

struct sVector4;

class cMovingUnit;
class cPhysicsObject;
struct sContact;
struct sContactRecord;
struct sMatrix;
struct sGroundSurface;
struct sControlOrder;

// The movement watch block of the controller: move flags, a position and counters, followed by the
// controller's own ground data.
struct sMoveWatch {
    sMoveWatch();
    ~sMoveWatch();
  u32 mFlags;                      // moveWatchSetFlags sets bits, moveWatchClearFlags clears them, moveWatchTestFlags tests them
  int mStopFrames;
  sVector4 mLastPosition;
  f32 mAccumulated;
  u8 mFramesLeft;
  u8 mStepCount0;
  u8 mStepCount1;
  u8 mStepCount2;
  f32 mStuckTime;
  u8 mObstacleContactCount;
  u8 mVehicleContactCount;
  u16 mFramesSinceContact;
  sVector4 mInBoundsPosition;                 // the unit's position, kept by recordInBoundsPosition
  int mGroundLayer;                      // the four outputs of pathWorldProbeGround
  int mWaterLayer;
  sVector4 mProbedPosition;                 // the position pathWorldProbeGround was last asked about
  sTileRef mGroundTile;             // copied as two words
  u32 mpGroundEdge;                      // compared unsigned
};

struct sOrderFollower;
extern "C" {
void moveGoalReset(int* state);
void orderFollowerReleaseOrders(sOrderFollower* follower);
}

// The goal state of the controller. The callers pass the address of mState.
struct sMoveGoal {
    sMoveGoal() {
        moveGoalReset(&mMode);
    }

  int mMode;                       // 0 none, 2 go to a position, 4 turn to a position
  u8 pad_04[4];
  sVector4 mDestination;
  sVector4 mCurrentTarget;
  f32 mStopRadius;
  f32 mSpeed;
  u8 mbFaceDestination;
  u8 pad_31[7];
  sVector4 mFacePosition;
  u8 mbFacePending;
  u8 pad_49[3];
  int mSteerMode;
  int mpTargetObject;
  u8 mbPreferWaypointLinks;
  u8 pad_55[3];
    union {
  int mTarget;                  // moveGoalSetTarget's argument; moveGoalSetModeFromTarget tests it
  sTargetNode* mpTargetNode;        // read as the waypoint the controller follows
    };
  u8 pad_5C[4];
  sVector4 mTargetPosition;
  f32 mReachSq;
};

// The follower of the controller's orders.
struct sOrderFollower {
    sOrderFollower();

  sControlOrder* mpOrders[2];
  u8 mbOrderEnding[2];                    // cleared when an order is set, set by orderFollowerFlagKind2Order for a kind 2 order
  u8 pad_0A[2];
  int mCurrent;                    // index into mpOrders, -1: none
  cPathWorldQuery mQuery;          // orderFollowerRenewSlotOrder hands it to pathWorldRequestOrder
  u8 mbHasQuery;                       // orderFollowerReleaseOrders clears it
  u8 pad_91[3];
  int mRequestArg;                      // the argument of pathWorldRequestOrder
};

extern "C" {
void orderFollowerReleaseOrders(sOrderFollower* follower);
void orderFollowerFlagKind2Order(sOrderFollower* follower);
}

class cMovementController {
public:
    cMovementController(cMovingUnit* unit);
    cMovingUnit* getUnit();
    int getState();
    void setStopDistance(f32 value);
    f32 getStopDistance();
    ~cMovementController();
    virtual int goToPosition(const sVector4* position, int, int, int, int, f32, f32, f32, f32);   // 1 when it set a new goal
    virtual void turnTowardsPosition(const sVector4* position);
    virtual void stop();
    virtual void updateSteering() = 0;
    virtual void updateGroundContact() = 0;
    virtual void applyMovement() = 0;
    virtual f32 stepTurnRate(f32 arg);
    virtual void updateTurning();
    virtual int isSwimming();
    virtual int isJumping();
    virtual int hasReachedFinalGoal();
    virtual int hasReachedGoal();
    virtual int hasReachedGoalWithSize();
    virtual void endOrder();
    virtual void resolveContact(cPhysicsObject* unit, cPhysicsObject* other, int, sContact* contact);
    virtual void onMoveQueryHit(sVector4* hitSphere, sContactRecord* query);   // moveQueryHitCallback passes the move query's hits
    virtual int getMinWaterDepth();
    virtual int getMaxWaterDepth();
    virtual int getMaxGradient();
    virtual f32 getSpeed() = 0;
    virtual f32 getMinSlopeNormalY();                                   // returns 0.0
    virtual int recordInBoundsPosition();
    virtual int hasArrivedAtTarget();
    virtual f32 getPushLengthSq();
    virtual void stopMotion() = 0;
    virtual void resumeGoalMode();
    virtual void goalChanged();                             // empty here: called after each new goal
    virtual void setUnitPlacement(const sMatrix* placement);          // sets the unit's placement
    virtual void resetMovement();
    virtual int getNextPathPosition(sVector4* position);
    virtual int getLegDirections(u16 leg, f32* before, f32* after);   // the leg and the two directions go on to orderGetLegDirections (the travel order)
    virtual void resetPathProgress();

  u8 pad_04[4];
  sMoveGoal mGoal;                 // the goal state: mMode the state, mpUpdateTail the waypoint followed
  u8 pad_7C[4];
  f32 mStopDistance;                      // distance the unit needs to stop: speed squared over twice the braking
  u8 pad_84[0x88 - 0x84];
  cGroundProbe mProbe;             // the ground probe
  f32 mPathTimer;
  f32 mLastDistanceSq;                    // the squared distance measured last
  u8 mbHasSteerTarget;
  u8 pad_109[7];
  sVector4 mSteerTarget;               // the position the controller steers to
  u16 mLegIndex;
  u8 pad_122[2];
  int mStepAheadMode;                    // 2 at construction; moveProbeStepAhead returns at once when it is 0
  f32 mStepAheadDistance;
  u8 pad_12C[4];
  sOrderFollower mOrderFollower;
  cMovingUnit* mpDockUnit;          // the unit being docked with
    cMovingUnit* mpPassThrough;          // an object whose contacts do not push the unit
  cMovingUnit* mpUnit;
  cMovingUnit* mpTouchedUnits[6];      // the units the move query touched
    u32 mTouchedCount;                    // how many
  sMoveWatch mMoveWatch;
  s8 mGroundProbeResult;                  // pathWorldProbeGround's result
  u8 pad_24D[3];
};

extern "C" {
bool sphereQueryCountPathObstacles(sVector4* sphere, void* user);  // cMovementController
void moveGoToOwnPositionZMinus10(cMovementController* controller);
void moveSetPlacement(cMovementController* controller, const sMatrix* placement);  // cMovementController
bool moveQueryHitCallback(sVector4* hitSphere, void* user);  // cMovementController: the callback of the move query
f32 mathRemapRange(int clamp, f32 x, f32 inLow, f32 inHigh, f32 outLow, f32 outHigh);  // range remap, clamped to the output range when clamp != 0
int moveIsUpdateFrame(cMovementController* controller);  // cMovementController
int moveWatchNextStep(sMoveWatch* block);
int moveWatchTestFlags(sMoveWatch* block, int id);
u32 moveProbeTerrainFlags(cMovementController* controller, f32 x, f32 z, f32 reach, f32* height);
u32 moveWatchGetFlags(sMoveWatch* block);
void moveEndCurrentOrder(cMovementController* controller, int arg);
void moveGoalSetGoToPosition(int* state, const sVector4* position, int flag30, int flag54, int targetObject, int steerMode, f32 value28, f32 value2C);
void moveGoalSetMode0(int* state);
void moveGoalSetMode1(int* state);
void moveGoalSetModeFromTarget(int* state);
void moveGoalSetTarget(int* state, int arg, const sVector4* position, f32 value);
void moveGoalSetTurnTowards(int* state, const sVector4* from, const sVector4* to);
void moveQueryTravelFromOwnPosition(cMovementController* controller);
void moveWatchClearAll(sMoveWatch* block);
void moveWatchClearCounters(sMoveWatch* block);
void moveWatchClearFlags(sMoveWatch* block, u32 mask);
void moveWatchCountFramesOfController(sMoveWatch* block, cCharacterMovementController* controller);
void moveWatchSetFlags(sMoveWatch* block, u32 mask);
int moveIsCurrentOrderTravel(cMovementController* controller);
int moveWatchIsExpired(sMoveWatch* block);
void moveQueryTravelToPosition(cMovementController* controller, const sVector4* position, s8 a, s8 b, s8 c);
void moveRequeryTravel(cMovementController* controller);
void moveSetGoalAndEnterState3(cMovementController* controller, int arg, const sVector4* position, f32 value);
void moveWatchAccumulate(sMoveWatch* block, f32 value);
void moveWatchCountFrames(sMoveWatch* block, cMovingUnit* unit);
void moveWatchReset(sMoveWatch* block);
int moveFindClearPositionAlongOrder(cMovementController* controller, sVector4* position, f32 radius, f32 maxDistance);
int moveProbeStepAhead(cMovementController* controller, f32 radius);
int moveRequeryTravelToAim(cMovementController* controller, const sVector4* position, const sVector4* aim, u8 arg1, u8 arg2, u8 arg3);
int moveWatchCountersExceeded(const sMoveWatch* block);
int moveWatchUpdate(sMoveWatch* block, cMovementController* controller);
void moveUnitListAppend(cMovementController* controller, cMovingUnit* other);  // cMovementController (base class)
void moveUnitListClear(cMovementController* controller);  // cMovementController (base class)
}

#endif
