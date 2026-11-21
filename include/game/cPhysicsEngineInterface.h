// Interface of the physics engine wrapper cAgeiaEngine: six pure virtuals, then the
// destructor.
#ifndef GAME_CPHYSICSENGINEINTERFACE_H
#define GAME_CPHYSICSENGINEINTERFACE_H

#include "game/gtypes.h"
#include "game/sVector3.h"

// The engine description: the gravity, then the settings.
struct sSettingTriple {
    f32 a;
    f32 b;
    f32 c;
    sSettingTriple() : a(0.0f), b(1.0f), c(1.0f) {}
};

struct sPhysicsHead : sVector3 {
    sPhysicsHead() {
        x = 9.81f;
        y = 0.001f;
        z = 0.0f;
    }
};

struct sPhysicsSettings {
    sPhysicsSettings() {}
    sSettingTriple mTriple[8];
};

class cPhysicsEngineInterface {
public:
    cPhysicsEngineInterface() {}
    virtual void* createScene() = 0;
    virtual void destroyScene() = 0;
    virtual void init() = 0;
    virtual void step(f32 step) = 0;
    virtual void drawDebug() = 0;
    virtual int isSupported() = 0;
    virtual ~cPhysicsEngineInterface() {}

  void* mpHeightTilePool;
  void* mpObjectPool;
  class cPhysicsStepper* mpStepper;
  sPhysicsHead mHead;              // the description's first three floats
  sPhysicsSettings mSettings;      // the description's 0x60 bytes of settings
};

#endif
