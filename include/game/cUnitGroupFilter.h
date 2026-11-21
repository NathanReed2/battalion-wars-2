#ifndef GAME_CUNITGROUPFILTER_H
#define GAME_CUNITGROUPFILTER_H

#include "game/sUnitGroup.h"

class cUnit;

// The units of a group that a script picks by army, type and health; a unit that does not
// match is added to the other group when there is one.
class cUnitGroupFilter {
public:
    cUnitGroupFilter(sUnitGroup* others, u32 armies, u32 type, f32 minHealth, f32 maxHealth)
        : mpOthers(others), mArmies(armies), mType(type), mMinHealth(minHealth), mMaxHealth(maxHealth) {}
    virtual bool matches(cUnit* unit);

  sUnitGroup* mpOthers;
  u32 mArmies;                                         // a mask of armies
  u32 mType;                                           // the unit's type value; 0 is any
  f32 mMinHealth;
  f32 mMaxHealth;
};

#endif
