// The controller behaviour of a surface vehicle; the order
// cSubmarineDiveControlOrder derives from it. Its one message handler starts a submarine's dive or surfacing.
#ifndef GAME_CSURFACEVEHICLECONTROLORDER_H
#define GAME_CSURFACEVEHICLECONTROLORDER_H

#include "game/gtypes.h"
#include "game/net/cPadControlOrder.h"

class cPhysicsObject;
class cPlayerAim;
class cPlayerController;
class cSurfaceVehicleController;
class cOrderUnit;
struct sVector4;

class cSubmarineDiveMessage;

extern cMsgClassId gSurfaceVehicleControlOrderMsgClassId;                    // handler list of this class (parent: gPadControlOrderMsgClassId)

class cSurfaceVehicleControlOrder : public cPadControlOrder {
public:
    cSurfaceVehicleControlOrder(cOrderUnit* owner, int kind);
    virtual ~cSurfaceVehicleControlOrder();
    virtual void* getClassId();
    virtual bool update(f32);
    virtual void updateWeapons(cPlayerController*, int);
    virtual int handleActionButton(cPlayerController*);

    bool onSubmarineDiveMessage(cSubmarineDiveMessage* msg);

    // the dive order derived from this class adds its own members after it
    static void* operator new(u32) {
        return actionHeapAlloc(0x58);
    }

  f32 mDirectionHysteresis;                          // pi / 4
};

extern "C" {
cOrderUnit* aimGetPickedObject(cPlayerAim* aim);  // cSurfaceVehicleControlOrder
const sVector4* unitGetAngularVelocity(cPhysicsObject* unit);
const sVector4* unitGetRotationAngles(cPhysicsObject* unit);
void vehicleSteerFromControllerInput(cSurfaceVehicleControlOrder* self, cPlayerController* controller, cOrderUnit* owner, cSurfaceVehicleController* steer);
}

#endif
