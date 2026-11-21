// Reflected class. The members are the registered properties.
#ifndef GAME_CGROUNDVEHICLEBASE_H
#define GAME_CGROUNDVEHICLEBASE_H

#include "game/cSurfaceVehicleBase.h"
#include "game/cGroundVehicleSoundBase.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"

class cGroundVehiclePhysicsBase;
class cGroundVehicleSoundBase;

class cGroundVehicleBase : public cSurfaceVehicleBase {
public:
    cGroundVehicleBase();
    virtual void onLevelLoaded();
    virtual ~cGroundVehicleBase();                              // (inline, cGroundVehicle.h)
    virtual cSurfaceVehicleSoundBase* getSoundBase();           // (inline, cGroundVehicle.h)
    virtual cSurfaceVehiclePhysicsBase* getPhysicsBase(int engine);
    virtual cGroundVehicleSoundBase* getGroundVehicleSoundBase();     // (inline, cGroundVehicle.h)
    REFLECT_DECLARE(cGroundVehicleBase)

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

    // names: the unit's property registration
  cGroundVehiclePhysicsBase* mPhysicsBase;                // "mPhysicsBase"; getPhysicsBase returns it for any engine but 1
  cGroundVehiclePhysicsBase* mPhysicsBaseNewEngine;       // "mPhysicsBaseNewEngine"; getPhysicsBase (engine 1); onLevelLoaded sets it to mPhysicsBase when it is 0
  cGroundVehicleSoundBase* mpGroundVehicleSoundBase;      // "mpGroundVehicleSoundBase"; getSoundBase and getGroundVehicleSoundBase return it
  u8 pad_44C[4];
};

#endif
