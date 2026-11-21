// The base of the interaction states: eight virtuals that take the interaction part of a
// controller. The two controller sets share the first six, and the others share three, so they are modelled as derived
// classes (cPointerInteractionState and cStickInteractionState override what differs).
#ifndef GAME_CINTERACTIONSTATE_H
#define GAME_CINTERACTIONSTATE_H

#include "game/net/cPlayerController.h"

struct cObjectId;
class cUnit;
class cOrderUnit;
struct sInteraction;
struct sVector4;

class cInteractionState {
public:
    virtual int isCommandPressed(sInteraction*);               // the controller's item 0x2E is down
    virtual void releaseCursorEntity(sInteraction*);
    virtual void showTargetOnFollow(sInteraction*);              // on the cursor's target
    virtual int getFollowOrderMode(sInteraction*);
    virtual void showTargetOnCommand(sInteraction*);              // as showTargetOnFollow
    virtual int getCommandKind(sInteraction*);
    virtual int isTargetAllied(sInteraction*);
    virtual cOrderUnit* getTargetObject(sInteraction*);
};

// Controller set 2's interaction state: targets the timer's unit
class cControllerSet2InteractionState : public cInteractionState {
public:
    virtual int isTargetAllied(sInteraction*);
    virtual cOrderUnit* getTargetObject(sInteraction*);
};

extern "C" {
bool interactionIsValueAboveLimit(sInteraction* self);
cUnit* interactionFindBestSelectedTroop(sInteraction* self, cOrderUnit* object, f32 (*score)(cUnit*, f32));
f32 interactionComputeReachStrength(cUnit* unit, f32 distanceSq);
int interactionIsIdle(sInteraction* self);
int interactionIsBoardingKind(sInteraction* self, cOrderUnit* unit);
int interactionCallAirVehicle(sInteraction* self, cOrderUnit* unit, cOrderUnit* object, int a, int b);
int interactionCallBuilding(sInteraction* self, cOrderUnit* unit, cOrderUnit* object, int, int b);
int interactionCallCharacter(sInteraction* self, cOrderUnit* a, cOrderUnit* b, int, int);
int interactionCallObjectById(sInteraction* self, const cObjectId* id, int a, int b);
int interactionCallSurfaceVehicle(sInteraction* self, cOrderUnit* unit, cOrderUnit* object, int a, int b);
int interactionHandleUnitCall(sInteraction* self);
int interactionOrderUnitAttackTarget(sInteraction* self, cOrderUnit* unit, cOrderUnit* target, int flags);
int interactionOrderUnitToPointWithSeat(sInteraction* self, cOrderUnit* unit, sVector4* position, int a);
int interactionOrderUnitToTarget(sInteraction* self, cOrderUnit* unit, cOrderUnit* target, int a);
int interactionSendSelectedToAim(sInteraction* self, int a, int sendPrompt);
void interactionCallCursorUnit(sInteraction* self);
void interactionCallSelectedUnits(sInteraction* self, int mode);
void interactionCallUnit(sInteraction* self, cOrderUnit* unit, int a, int b);
void interactionDismissSelectedUnits(sInteraction* self);
void interactionHandleUnitSend(sInteraction* self);
void interactionSendSelectedToTarget(sInteraction* self, cOrderUnit* object);
void interactionSendSelectedUnits(sInteraction* self, int mode, bool* out);
void interactionSendToAimedObject(sInteraction* self);
void interactionSendUnitToTarget(sInteraction* self, cOrderUnit* object, cOrderUnit* unit);
void interactionUpdateCanUseCursor(sInteraction* self);
int commandBarCountUnits(void* commandBar, int id);
}

#endif
