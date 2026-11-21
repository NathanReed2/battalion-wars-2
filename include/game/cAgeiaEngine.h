// The physics engine wrapper: it holds the engine objects it creates in init() and sets the engine
// parameters on mpEngine.
#ifndef GAME_CAGEIAENGINE_H
#define GAME_CAGEIAENGINE_H

#include "game/cPhysicsEngineInterface.h"

// The engine object (mpEngine)
struct sWorldDesc;
struct sHeightFieldDesc;
class cEngineWorld;
class cEngineHeightField;
class NxPhysicsSDK {
public:
    virtual void destroySDK();
    virtual void release();
    virtual void setParameter(int parameter, f32 value);
    virtual void getParameter();
    virtual cEngineWorld* createScene(const sWorldDesc* desc);                    // makes the world
    virtual void releaseScene();
    virtual void getNbScenes();
    virtual void getScene();
    virtual cEngineHeightField* createHeightField(const sHeightFieldDesc* desc);        // makes a height field
    virtual void releaseHeightField(cEngineHeightField* field);
};

struct sPhysicsSceneDesc {
  sVector3 mGravity;
  sPhysicsSettings mSettings;
};

class cAgeiaEngine : public cPhysicsEngineInterface {
public:
    cAgeiaEngine();
    virtual void* createScene();                      // makes an engine object that registers itself
    virtual void destroyScene();
    virtual void init();                       // creates the engine objects
    virtual void step(f32 step);               // steps the engine by step * the time scale
    virtual void drawDebug();                       // releases them
    virtual int isSupported();
    virtual ~cAgeiaEngine();
    static void* operator new(u32 size);
    static void operator delete(void* p);

    void setDefaults();
    void setParameters();

  f32 mTimeScale;                  // multiplies the step by it
  NxPhysicsSDK* mpEngine;
};

// What the stepper object understands: stepSimulation steps by the time given.
class cPhysicsStepper {
public:
    virtual void createBody();
    virtual void releaseBody();
    virtual void createRevoluteJoint();
    virtual void releaseRevoluteJoint();
    virtual void createD6Joint();
    virtual void releaseD6Joint();
    virtual void createBoxShape();
    virtual void createSphereShape();
    virtual void createCapsuleShape();
    virtual void releaseShape();
    virtual void stepSimulation(f32 step);
};

extern cAgeiaEngine* gAgeiaEngine;              // the one engine wrapper

#endif
