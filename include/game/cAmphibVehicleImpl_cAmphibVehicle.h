// cAmphibVehicle's and cAmphibVehicleBase's inline virtuals
// and cAmphibVehicleBase's destructor (~cAmphibVehicle: cAmphibVehicleImpl_dtor.h). Included by cAmphibVehicle.cpp only.
#ifndef GAME_CAMPHIBVEHICLEIMPL_CAMPHIBVEHICLE_H
#define GAME_CAMPHIBVEHICLEIMPL_CAMPHIBVEHICLE_H

// cAmphibVehicle has no physics controller
inline cSurfaceVehiclePhysics* cAmphibVehicle::getPhysicsController() {
    return 0;
}

inline cSurfaceVehiclePhysics* cAmphibVehicle::getSurfacePhysics() {
    return 0;
}

// the movement controller
inline void* cAmphibVehicle::getAmphibController() {
    return &mController;
}

inline void* cAmphibVehicle::getAmphibController() const {
    return (void*)&mController;
}

inline cSurfaceVehicleController* cAmphibVehicle::getSurfaceController() {
    return (cSurfaceVehicleController*)&mController;
}

inline cMovementController* cAmphibVehicle::getMovementController() {
    return (cMovementController*)&mController;
}

inline cUnitSensor* cAmphibVehicle::getMoveController() {
    return (cUnitSensor*)&mController;
}

inline cUnitSensor* cAmphibVehicle::getNavigationController() {
    return (cUnitSensor*)&mController;
}

// the registered base
inline cSurfaceVehicleBase* cAmphibVehicle::getSurfaceVehicleBase() const {
    return mBase;
}

inline cUnitCarrierBase* cAmphibVehicle::getCarrierBase() {
    return mBase;
}

inline cUnitBase* cAmphibVehicle::getInfo() {
    return mBase;
}

// no sound base, no physics base
inline cSurfaceVehicleSoundBase* cAmphibVehicleBase::getSoundBase() {
    return 0;
}

inline cSurfaceVehiclePhysicsBase* cAmphibVehicleBase::getPhysicsBase(int) {
    return 0;
}

inline cAmphibVehicleBase::~cAmphibVehicleBase() {
}

#endif
