// Physics controller of a water vehicle.
// cWaterVehicle::onLevelLoaded creates two of them. Its mpParams is a cWaterVehiclePhysicsBase.
// The actor floats on four points (front and back, left and right): driveActor keeps where each one was.
#ifndef GAME_CWATERVEHICLEPHYSICS_H
#define GAME_CWATERVEHICLEPHYSICS_H

#include "game/cSurfaceVehiclePhysics.h"

struct cProbeHit;
struct sVector4;

struct sMatrix;

class cWaterVehiclePhysicsBase;

// What the physics scene is given to build a water vehicle's actor.
struct sWaterActorDesc {
  int mHandle;
  f32 mChassisMass;
  f32 mTurretMass;
  f32 mBarrelMass;
  sVec4Member mCMOffset;
  sVec4Member mInertiaBox;
  f32 mFriction;
  f32 mLongSlip;
  f32 mLatSlip;
  f32 mGroundFriction;
  int mTeam;
  int mRevision;
  u32 mUseGeomInertia;
  f32 mGlobalForceFactor;
  u32 mSolverAccuracy;
};

class cWaterVehiclePhysics : public cSurfaceVehiclePhysics {
public:
    cWaterVehiclePhysics(cSurfaceVehiclePhysicsBase* params, int handle);
    virtual ~cWaterVehiclePhysics();

    virtual void updateState();
    virtual void driveActor(f32 dt, f32 turretRate, f32 barrelRate, const sRigidBody* body);
    virtual void release();
    virtual void createActor();

  sVec4Member mFloatPoints[4];                             // where each float point was (createActor: the unit's position)
  sVec4Member mFloatMoves[4];                             // how far it moved since
  s32 mAgroundFloatCount;                                            // 0; cWaterVehicle::isTransferable compares it with 4
  u32 mProbeMask;                                            // the constructor sets its low byte
};

void matrixInvertRigid(sMatrix* inverse, const sMatrix* m);

f32 terrainHeightBelow(const sVector4* point, cProbeHit* hit);

#endif
