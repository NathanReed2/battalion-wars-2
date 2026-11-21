// The controller behaviour of an air vehicle.
#ifndef GAME_CAIRVEHICLECONTROLORDER_H
#define GAME_CAIRVEHICLECONTROLORDER_H

#include "game/gtypes.h"
#include "game/net/cPadControlOrder.h"

class cAirVehicleController;
struct cObjectId;
class cPhysicsObject;
class cPlayerController;
class cAttachedWeapon;

class cAirVehicleControlOrder : public cPadControlOrder {
public:
    cAirVehicleControlOrder(cOrderUnit* owner);
    virtual ~cAirVehicleControlOrder();
    virtual bool update(f32);
    virtual void updateWeapons(cPlayerController*, int);
    virtual void applyAimInput(cPlayerController*);
    virtual int handleActionButton(cPlayerController*);
};

extern "C" {
bool gameAreAllViewsReady();
bool weaponUsesReticuleTarget(cAttachedWeapon* weapon);
int objectIdIsSet(const cObjectId* id);
void airSetFlightInputs(cAirVehicleControlOrder* self, cPlayerController* controller, cAirVehicleController* flight);
void unitSetFlagBits(cPhysicsObject* unit, u32 mask);
}

#endif
