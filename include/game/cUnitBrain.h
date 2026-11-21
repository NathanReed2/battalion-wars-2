// A unit's command centre. It owns the unit's action stack and the parts the orders work through: the movement
// command, the animation command, the weapons and the table of registered objects. The decisions
// (brainEngageThreat, brainReactToThreat, brainPushAttackOrder, brainCheckPickupsAndMarkers) take it as `brain`.
#ifndef GAME_CUNITBRAIN_H
#define GAME_CUNITBRAIN_H

#include "game/net/cActionStack.h"
#include "game/net/cOrder.h"
#include "game/cUnitAnimationCommand.h"
#include "game/cUnitMovementCommand.h"
#include "game/cUnitObjectTable.h"
#include "game/cUnitBrainCommand.h"
#include "game/cWeaponTable.h"

class cOrderUnit;
class cOrder;
class cOrder;
class sTargetRef;

// A part held as raw storage, built in place in the constructor and never destroyed.
template <class T> struct sPart {
    T* get() { return reinterpret_cast<T*>(mBytes); }
    u8 mBytes[sizeof(T)];
};

class cUnitBrain {
public:
    cUnitBrain(cOrderUnit* owner);
    inline virtual ~cUnitBrain();

  cOrderUnit* mpOwner;
  cActionStack mActions;
  cUnitMovementCommand mMovement;
  cUnitAnimationCommand mAnimation;
  cWeaponTable mWeapons;
  sPart<cUnitObjectTable> mObjects;
  sPart<cUnitBrainCommand> mCommand;
  u8 mbActive;
  f32 mCreationTime;                    // the game time (gGameTime) at construction; the brain does not act until a short delay has passed
};

// What a brain decision did (brainEngageThreat, brainCheckPickupsAndMarkers, brainReactToThreat return it as an int,
// 0 / 1).
enum eBrainResult { BRAIN_NOTHING, BRAIN_STARTED_ACTION };

extern "C" {
void unitStartAction(cUnitBrain* brain, cOrder* action);
void unitUpdateActions(cUnitBrain* brain);
void unitRestartActions(cUnitBrain* brain);
void unitRestartActionsForRemote(cUnitBrain* brain);
int brainEngageThreat(cUnitBrain* brain, sActionData* action, sTargetRef* target);
int brainPushAttackOrder(cUnitBrain* brain, cOrderUnit* object, sTargetRef* target, int mode);
int brainCheckPickupsAndMarkers(cUnitBrain* brain, sActionData* action);
int brainReactToThreat(cUnitBrain* brain);
int unitChooseSubmarineDiveOrSurface(cUnitBrain* brain, cReflect* other);
}

#endif
