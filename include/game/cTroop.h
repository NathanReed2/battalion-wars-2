#ifndef GAME_CTROOP_H
#define GAME_CTROOP_H

#include "game/cCharacter.h"
#include "game/cFxString8.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"
#include "game/cTroopMovementController.h"
#include "game/cTroopAnimationController.h"

class cNetSurfaceVehicleStateMessage;
class cVehicleNetState;

class cTroop : public cCharacter {
public:
    REFLECT_DECLARE(cTroop)

    cTroop();
    virtual ~cTroop();
    static cReflect* create(const cObjectCreateArgs* args);
    static cTypeList sBaseTypes;

    // overrides
    virtual void onLevelLoaded();
    virtual int getDrawKey();
    virtual int getUpdateKey();
    virtual bool hitsSegment(const sSegment*, const void*, bool, sVector4*);
    virtual cUnitSensor* getMoveController();
    virtual cUnitSensor* getNavigationController();
    virtual cTroopAnimationStateMachine* getAnimationStateMachine();
    virtual int getSpecialState();
    virtual cUnitBase* getInfo();
    virtual int getUnitSortKey();
    virtual f32 getFollowDistance();
    virtual int getTargetGroupType(class cWorldObject* other);
    virtual cUnitSensor* getMovementSensor();
    virtual cUnitSensor* getSteeringSensor();
    virtual struct sUnitTypeData* getTypeData() const;
    virtual f32 getCollisionSphereRadius();
    virtual f32 getCollisionSphereOffsetY();
    virtual const u32* getDamageTypes(int cover);
    virtual const f32* getDamageFactors(int cover);
    virtual f32 getDefaultDamageFactor(int cover);
    virtual cFxString8 getName();
    virtual cTroopMovementController* getTroopController();
    virtual cTroopMovementController* getActiveTroopController();

  class sTroopBase* mBase;
  cFxString8 mName;
    u8 pad_4AC[4];
  cTroopMovementController mController;
  cTroopAnimationController mAnimation;
};

extern "C" {
void unitStateFillMessage(cVehicleNetState* state, cNetSurfaceVehicleStateMessage* message);  // fills in the message from the object
}

#endif
