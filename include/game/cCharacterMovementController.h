// A unit's movement controller (base cMovementController): aims at a target position, steers, and keeps
    // the unit's speed.
#ifndef GAME_CCHARACTERMOVEMENTCONTROLLER_H
#define GAME_CCHARACTERMOVEMENTCONTROLLER_H

#include "game/cMovementController.h"
#include "game/cMatrix4x4.h"

class cMovingUnit;
struct sBounds;
struct sContactNode;
struct sMatrix;
struct sVector4;
struct sVectorXZ;

struct sAxisBox {
  sVector4 mMin;
  sVector4 mMax;
};

class cUnit;
struct sShapeData;                             // a collision shape's data (testShape hands it to boundsNearestPointXZ)
struct sCollisionShape;

    // The move query (queryMove) as the world's sphere query hands it to its callback
struct sContactRecord {
  cMovingUnit* mpUnit;
  u8 pad_04[4];
  f32 mCentre[3];                  // with mRadius the unit's sphere: the shape tests take mCentre as one
  f32 mRadius;                     // added to the other unit's radius for the distance test
  sVector4 mVelocity;              // the velocity asked for
  sVector4 mCorrectedVelocity;                 // the velocity the contacts correct
};

class cCharacterMovementController : public cMovementController {
public:
    cCharacterMovementController(cMovingUnit* unit);
    ~cCharacterMovementController();                                        // (not virtual)
    virtual void updateSteering();
    virtual void applyMovement();
    virtual f32 stepTurnRate(f32 arg);
    virtual int isSwimming();                                    // (cCharacter); tests the result
    virtual int isJumping();                                    // (cCharacter)
    virtual void onMoveQueryHit(sVector4* hitSphere, sContactRecord* query);
    virtual f32 getSpeed();
    virtual f32 getMinSlopeNormalY() = 0;                                  // returns a float: the probe reach: steerProbe passes it to moveProbeTerrainFlags
    virtual int recordInBoundsPosition();
    virtual int hasArrivedAtTarget();
    virtual f32 getPushLengthSq();
    virtual void stopMotion();
    virtual void setUnitPlacement(const sMatrix* placement);
    virtual void resetMovement();
    virtual void requestVelocity(const sVector4* velocity);          // (cCharacter); cCharacter::onUpdate passes the velocity it asks for
    virtual void onStopped();
    virtual void standOnGround() = 0;
    virtual void probeGround() = 0;
    virtual int updateJump();
    virtual void startJump(int arg, cMovingUnit* value);
    virtual void endJump(int enable);
    virtual int getJumpKind();                                   // (cCharacter): returns mJumpKind
    virtual void turnInPlace();                                  // (cCharacter)
    virtual void touchTroop(cMovingUnit* other, sContactRecord* contact, f32 distanceSquared, int push, int test);
    virtual void touchCharacterBox(cMovingUnit* other, sContactRecord* contact, f32 distanceSquared, int push, int test);
    virtual void followOrderPath();

    void testBoxPlain(cMovingUnit* other, const sAxisBox* box, const cMatrix4x4* matrix, int unused);
    void testBox(cMovingUnit* other, const sAxisBox* box, const cMatrix4x4* matrix, int unused);
    void applyTurnRate();
    void moveWithoutPhysics();
    void queryMove(const sVector4* velocity, f32 margin);
    void testShape(cMovingUnit* other, const sShapeData* shape, const cMatrix4x4* matrix, int unused);
    void pushApart(cMovingUnit* other, sContactRecord* contact, f32 distanceSquared, int push, int test);
    bool steerToHeading(f32 speed);
    void avoidUnit(const cMovingUnit* other);
    void touchShape(cMovingUnit* other, sCollisionShape* shape, sContactRecord* contact, int push, int test);
    void ignored(int arg);
    int getUnitKind(cUnit* unit);
    int isNearTarget(const sTargetNode* target, const sVector4* push);
    void updateArrival(const sTargetNode* target, const sVector4* push);
    void setTurnRateAndVelocity(f32 value, const sVector4& vector);
    void aimAtTarget(sVector4* direction, f32* heading, f32* speed);
    void announceContact(cMovingUnit* other, sContactRecord* contact, f32 distanceSquared);

  f32 mDesiredTurnRate;
  u8 pad_254[4];
  sVector4 mDesiredVelocity;
  u8 mbJumping;
  u8 mbJumpAirborne;
  u8 mJumpKind;
  u8 mbJustLanded;
  u8 mbLandedOnDock;
  u8 mbTouchedVehicle;
  u8 mbTouchedStructure;
  u8 mbPlacingOutOfSight;
  u8 mbCanPlaceOutOfSight;
  f32 mTurnRate;
  sVector4 mMoveVelocity;
  f32 mSpeedLimit;
  u8 pad_28C[4];
  sVector4 mAvoidancePush;
  sVector4 mGoalPush;
  sVector4 mRouteAhead;
  f32 mProbeBlocked[8];
  u8 mProbeIndex;
  u8 mbAvoidingUnit;
  u8 pad_2E2[6];
  sVector4 mFlatToGoal;
  f32 mBlockedTime;
  u8 pad_2FC[4];
  f32 mAvoidMargin;
  int mbNotArrived;
  int mSwimState;
  u8 mbWaterTransition;
  u8 pad_30D[3];
  sVector4 mSwimVelocity;
  u8 mbSurfaced;
  u8 pad_321[7];
  f32 mHeadingDirection[4];
};

    // sets the turn value and the velocity
extern "C" void characterControllerSetVelocityAndTurn(cCharacterMovementController* controller, const sVector4* vector, f32 value);

int pushOutOfBox(const sVector4* sphere, const sBounds* box, const sMatrix* matrix, sVector4* push, int unused);

extern "C" {
int boundsMoveCrossesSide(u32 state, u32 flags);
int boundsPushSphereOut(const sVector4* sphere, const sBounds* box, const sMatrix* matrix, sVector4* push, int standOn, int keepOnTop, const sVector4* normal, u32 clamp);  // cCharacterMovementController
int contactTreePushSphereOut(cCharacterMovementController* controller, const sVector4* sphere, cMovingUnit* other, sContactNode* body, sVector4* push, int flat, int ownerFlag, int heavy, const sVector4* away);
int sphereResolveAgainstFixedSphere(const sVector4* sphere, const sVector4* centre, const f32* radius, sVector4* push, int unused);
void boundsNearestPointXZ(const sVector4* centre, const sBounds* box, int* flags, sVectorXZ* nearest);
void steerPlaceUnitOutOfSight(cCharacterMovementController* controller);
void steerPushAwayFromSphere(cCharacterMovementController* controller, cMovingUnit* other, const sVector4* sphere, int unused);
void steerTouchAirVehicle(cCharacterMovementController* controller, cMovingUnit* other, sContactRecord* query, int push, int test);
void steerTouchDestroyableOrBuilding(cCharacterMovementController* controller, cMovingUnit* other, sContactRecord* query, int push, int heavy);
void steerTouchSurfaceVehicle(cCharacterMovementController* controller, cMovingUnit* other, sContactRecord* query, f32 distanceSquared, int push, int test);
void steerTowardsAimPosition(cCharacterMovementController* controller, sVector4* direction, f32* heading, f32* distance);
void steerTowardsCurrentWaypoint(cCharacterMovementController* controller, sVector4* direction, f32* heading, f32* distance);
}

#endif
