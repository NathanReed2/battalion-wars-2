// Reflected class: the physics data of an air vehicle type: its flight model and the falling accelerations
// and mass.
#ifndef GAME_CAIRVEHICLEPHYSICSBASE_H
#define GAME_CAIRVEHICLEPHYSICSBASE_H

#include "game/cEntity.h"

class cFlightData;
class cTypeList;
struct cObjectCreateArgs;

class cAirVehiclePhysicsBase : public cEntity {
public:
    REFLECT_DECLARE(cAirVehiclePhysicsBase)

    cAirVehiclePhysicsBase() {                      // inline
        mFlightMode = 0;
        mFallingSpinAcc = 0.0f;
        mFallingVertAcc = 0.0f;
        mMass = 0.0f;
    }
    virtual void onPropertyChanged(const cFxString& name, int index);   // the falling accelerations per frame
    virtual void onLevelLoaded();                          // empty

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

  cFlightData* mFlightMode;
  f32 mFallingSpinAcc;
  f32 mFallingVertAcc;
  f32 mMass;
};

#endif
