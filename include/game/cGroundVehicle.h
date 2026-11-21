// Reflected class.
#ifndef GAME_CGROUNDVEHICLE_H
#define GAME_CGROUNDVEHICLE_H

#include "game/cSurfaceVehicle.h"
#include "game/cGroundVehicleBase.h"
#include "game/cGroundVehicleController.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"

class cGroundVehicle : public cSurfaceVehicle {
public:
    REFLECT_DECLARE(cGroundVehicle)
    virtual cGroundVehicleController* getGroundController() { return &mMovement; }
    virtual ~cGroundVehicle();                              // (inline, cGroundVehicleImpl.h): mMovement, then ~cSurfaceVehicle
    virtual cSurfaceVehicleBase* getSurfaceVehicleBase() const { return mBase; }    // the registered base
    virtual cUnitBase* getInfo() { return mBase; }
    virtual cUnitCarrierBase* getCarrierBase() { return mBase; }
    virtual cSurfaceVehiclePhysicsBase* getCurrentPhysicsBase() { return getSurfaceVehicleBase()->getPhysicsBase(1); }
    virtual cUnitSensor* getNavigationController() { return (cUnitSensor*)&mMovement; }
    virtual cUnitSensor* getMoveController() { return (cUnitSensor*)&mMovement; }
    virtual cMovementController* getMovementController() { return &mMovement; }
    virtual cSurfaceVehicleController* getSurfaceController() { return &mMovement; }
    virtual cGroundVehicleController* getGroundVehicleController() { return &mMovement; }
    virtual cSurfaceVehiclePhysics* getSurfacePhysics() { return (cSurfaceVehiclePhysics*)mpPhysics; }
    virtual cSurfaceVehiclePhysics* getPhysicsController() { return (cSurfaceVehiclePhysics*)mpPhysics; }

    cGroundVehicle();
    virtual void onLevelLoaded();
    virtual int getTargetClassMask();
    virtual void revive(int);
    virtual void setLightColour(u8* colourData, f32, f32);

    static cReflect* create(const cObjectCreateArgs* args);

    static cTypeList sBaseTypes;

  cGroundVehicleController mMovement;            // the movement controller, destroyed as a member
  void* mpPhysics;                  // the physics controller (a cGroundVehiclePhysics, made by onLevelLoaded)
  cGroundVehicleBase* mBase;      // registered member mBase
};

inline cSurfaceVehicleSoundBase* cGroundVehicleBase::getSoundBase() { return mpGroundVehicleSoundBase; }
inline cGroundVehicleSoundBase* cGroundVehicleBase::getGroundVehicleSoundBase() { return mpGroundVehicleSoundBase; }

// the bases have nothing to undo; cReflect's destructor is called out of line
inline cGroundVehicleBase::~cGroundVehicleBase() {
}

#endif
