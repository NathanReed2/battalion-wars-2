// The physics scene's two engines and the parameter block each one holds.
#ifndef GAME_CPHYSICSENGINE_H
#define GAME_CPHYSICSENGINE_H

#include "game/sVector4.h"
#include "game/cPhysHandle.h"

class cAgeiaEngine;                             // the engine wrapper (cAgeiaEngine.h)

// Surface values of one material, in the order cPhysicsGlobalParams::fillSceneTable writes them.
struct sMaterialRow {
    f32 mRestitution;
    f32 mMuStatic;
    f32 mMuDynamic;

    sMaterialRow() {
        mRestitution = 0.0f;
        mMuStatic = 1.0f;
        mMuDynamic = 1.0f;
    }
};

struct sMaterialTable {
    sMaterialRow mRows[8];
};

// What fillSceneTable fills (27 floats).
struct sEngineParams {
    f32 mGravity;
    f32 mMassScale;
    f32 mInvHalfSteps;
    sMaterialTable mMaterials;

    sEngineParams(f32 gravity, f32 massScale, f32 invHalfSteps) : mGravity(gravity), mMassScale(massScale), mInvHalfSteps(invHalfSteps) {}
};

class cPhysicsEngine {
public:
    virtual ~cPhysicsEngine();
    virtual void update();
    virtual void applyParams();

    void setParams(const sEngineParams& params) {
        mGravity = params.mGravity;
        mMassScale = params.mMassScale;
        mInvHalfSteps = params.mInvHalfSteps;
        mMaterials = params.mMaterials;
    }

  u8 pad_04[0xC];
  f32 mGravity;
  f32 mMassScale;
  f32 mInvHalfSteps;
  sMaterialTable mMaterials;
};

// One of the two engines of the scene: the engine wrapper (cPhysicsEngine above is the same object
// seen through three of its virtuals) and whether it is switched on
struct sEngineSlot {
    sEngineSlot() : mpEngine(0), mActive(0) {}
  cAgeiaEngine* mpEngine;
  u8 mActive;
  u8 pad_05[3];
    bool isActive() const { return mpEngine && mActive; }
};

// The physics scene: the worlds the engines step and the two engines.
struct sPhysicsScene {
    sPhysicsScene(const void*, u32);                        // (desc, heap bytes)
    ~sPhysicsScene();
    static void* operator new(u32);
    static void operator delete(void*);

    virtual void beginStep();                                   // empty
    virtual void drawDebug();                                   // hands the debug colour to each active engine's pool
    virtual void preStep();                                   // empty
    virtual void postStep();                                   // empty

  s32 mStepCount;
  s32 mFrameCount;
  u8 pad_0C[4];
  s32 mActiveWorld;
  s32 mVehicleCount;
  s32 mPlainCount;
  s32 mContactCount;
  s32 mPairCount;
  s32 mShapeCount;
  s32 mJointCount;
  u8 pad_2C[4];
  cVehiclePhysHandle mVehicles[10];
    cPlainPhysHandle mWorlds[50];
  u8 mbPaused;
  u8 mbDebugDraw;
  u8 mbStepping;
  u8 mbContactsReady;
  s32 mSubSteps;
  void* mpShapeHitCallback;             // the shape hit callback
  void* mpCallbackObjectA;             // its two objects
  void* mpCallbackObjectB;
  f32 mCosAngleA;               // cos of the first angle
  f32 mCosAngleB;               // cos of the second angle
  f32 mStepStamp;               // the stamp of the step
  f32 mWaterLevel;             // copies the world's water level here
  s32 mEngineMode;
  sEngineSlot mSlots[2];
};

#endif
