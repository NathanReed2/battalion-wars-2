// Rigid-body parameters of a vehicle.
#ifndef GAME_CREFLECTEDPHYSICSPARAMS_H
#define GAME_CREFLECTEDPHYSICSPARAMS_H

#include "game/cEntity.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"

// The reflection system's sVector4 member as this class stores it: four floats, no constructor.
struct sVec4Member {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
};

struct sParamsFlagWord {
    u32 mParamFlags;
};

// The rigid-body parameters, as the vehicle code takes them (cSurfaceVehiclePhysics::driveActor).
struct sRigidBody {
  f32 mTurnRate;
  f32 mSmallAngleTurnRate;
  f32 mSmallAngle;
  f32 mTurnDamp;
  f32 mTurretMass;
  f32 mChassisMass;
  f32 mBarrelMass;
  f32 mWheelMass;
  u32 mUseGeomInertia;
  u8 pad_3C[4];
  sVec4Member mInertiaBox;
  sVec4Member mCMOffset;
  s32 mSteeringMode;
  f32 mMaxTotalTorque;
  f32 mSuspensionSpringStiffness;
  f32 mSuspensionSpringDamping;
  f32 mSuspensionSpringTravel;
  f32 mSuspensionStopBounce;
  f32 mFriction;
  f32 mLongSlip;
  f32 mLatSlip;
  u32 mEnableRighting;
  f32 mRightingForce;
  f32 mAntiRoll;
  f32 mAntiPitch;
  f32 mFireImpulse;
  f32 mTrackLinkSize;
  f32 mTrackThickness;
    f32 mBlastForceModifier;
    f32 mTurnSpeedDeductionGradient;
    f32 mTurnGenMiniumAngle;
    u32 mSolverAccuracy;
    f32 mSideSlideGripFactor;
};

class cReflectedPhysicsParams : public cEntity, public sParamsFlagWord, public sRigidBody {
public:
    REFLECT_DECLARE(cReflectedPhysicsParams)
    static cTypeList sBaseTypes;

    cReflectedPhysicsParams();
    virtual ~cReflectedPhysicsParams();
    virtual void onPropertyChanged(const cFxString& name, int index);
    virtual void onLevelLoaded();

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

    s32 mRevision;
    s32 mMaterialIndex;
    u8 pad_BC[4];
};

#endif
