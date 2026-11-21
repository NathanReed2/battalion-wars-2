// Reflected class (cLevelSettings). Per side (player, allies, enemy) and
// per kind of vehicle (air, ground): the health at which the crew bails out and the chances of burning and smouldering.
#ifndef GAME_CBAILOUTDATA_H
#define GAME_CBAILOUTDATA_H

#include "game/cEntity.h"

class cTypeList;
struct cObjectCreateArgs;

class cBailOutData : public cEntity {
public:
    REFLECT_DECLARE(cBailOutData)

    cBailOutData();
    virtual ~cBailOutData();
    virtual void onLevelLoaded();

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    bool rollBurn(cReflect*);
    bool rollSmoulder(cReflect*);

    static cTypeList sBaseTypes;

  u8 mPlayerArmy_Air_BailOutHealth;
  u8 mPlayerArmy_Air_BurnChance;
  u8 mPlayerArmy_Air_SmoulderChance;
  u8 mPlayerArmy_Ground_BailOutHealth;
  u8 mPlayerArmy_Ground_BurnChance;
  u8 mPlayerArmy_Ground_SmoulderChance;
  u8 mAlliedArmy_Air_BailOutHealth;
  u8 mAlliedArmy_Air_BurnChance;
  u8 mAlliedArmy_Air_SmoulderChance;
  u8 mAlliedArmy_Ground_BailOutHealth;
  u8 mAlliedArmy_Ground_BurnChance;
  u8 mAlliedArmy_Ground_SmoulderChance;
  u8 mEnemyArmy_Air_BailOutHealth;
  u8 mEnemyArmy_Air_BurnChance;
  u8 mEnemyArmy_Air_SmoulderChance;
  u8 mEnemyArmy_Ground_BailOutHealth;
  u8 mEnemyArmy_Ground_BurnChance;
  u8 mEnemyArmy_Ground_SmoulderChance;
};

#endif
