// Reflected class.
#ifndef GAME_CAMPHIBVEHICLE_H
#define GAME_CAMPHIBVEHICLE_H

#include "game/cSurfaceVehicle.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"
#include "game/cAmphibVehicleController.h"

class cAmphibVehicleBase;

class cAmphibVehicle : public cSurfaceVehicle {
public:
    REFLECT_DECLARE(cAmphibVehicle)
    virtual ~cAmphibVehicle();                                        // the controller, then ~cSurfaceVehicle
    virtual cUnitBase* getInfo();
    virtual cUnitCarrierBase* getCarrierBase();
    virtual cSurfaceVehicleBase* getSurfaceVehicleBase() const;       // the registered base
    virtual cUnitSensor* getNavigationController();                                   // the movement controller
    virtual cUnitSensor* getMoveController();
    virtual cMovementController* getMovementController();
    virtual cSurfaceVehicleController* getSurfaceController();
    virtual void* getAmphibController();                              // (new, after writeProperties 412):
    virtual void* getAmphibController() const;                        // (new):
    virtual cSurfaceVehiclePhysics* getSurfacePhysics();                        // no physics controller
    virtual cSurfaceVehiclePhysics* getPhysicsController();

    cAmphibVehicle();
    virtual void onLevelLoaded();
    virtual int getTargetClassMask();
    static cReflect* create(const cObjectCreateArgs* args);

    static cTypeList sBaseTypes;

  cAmphibVehicleController mController;   // the movement controller: ctor, destructor
    u8 pad_after_controller[0x9F8 - 0x650 - sizeof(cAmphibVehicleController)];
  cAmphibVehicleBase* mBase;      // registered member mBase
  u8 pad_9FC[0xA00 - 0x9FC];
};

#endif
