// Reflected class.
#ifndef GAME_CARMYALLEGIANCE_H
#define GAME_CARMYALLEGIANCE_H

#include "game/cBase.h"

struct cObjectCreateArgs;
class cTypeList;

class cArmyAllegiance : public cBase {
public:
    REFLECT_DECLARE(cArmyAllegiance)

    cArmyAllegiance(int army, int allegiance);
    virtual void onLevelLoaded();                                  // empty

    static cReflect* create(const cObjectCreateArgs* args); // the factory, (-1, 0)
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

  s32 mArmy;
  s32 mAllegiance[7];                              // eArmyAllegiance per army (0 ALLEGIANCE_ALLY, 1 _NEUTRAL, 2 _ENEMY), registered as
                                                                // mWesternFrontierAllegiance .. mAngloIslesAllegiance; the neutral army's (5) is not
  u32 mMask;                                       // the enemy armies' masks (allegianceSetArmy); copies it to the object list
  u32 mMask38;                                     // the allied armies' masks (allegianceSetArmy); or-ed into the army kinds
  u32 mNeutralMask;                                // the neutral armies' masks
};

extern "C" {
u32 armyGetMask(int army);
bool armiesAreEqualOrArmy5(int army, int other, int neutral);
int armyHasLocalPlayer(int army);
void allegianceSetArmy(cArmyAllegiance* allegiance, int army);  // sets the allegiance's army
bool armiesAreAllied(int army, int other);
int armyFromMask(u32 mask);
int armyIsHostile(int army, int other);
}

#endif
