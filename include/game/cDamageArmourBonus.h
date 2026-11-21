// Reflected class (cLevelSettings). Damage and armour factors of the
// player's units, the player's race, the allies and the enemy.
#ifndef GAME_CDAMAGEARMOURBONUS_H
#define GAME_CDAMAGEARMOURBONUS_H

#include "game/cEntity.h"

class cTypeList;
struct cObjectCreateArgs;

class cDamageArmourBonus : public cEntity {
public:
    REFLECT_DECLARE(cDamageArmourBonus)

    cDamageArmourBonus();
    virtual ~cDamageArmourBonus();
    virtual void onLevelLoaded();

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    float getArmourBonus(void*);
    float getDamageBonus(void*);

    static cTypeList sBaseTypes;

  f32 mPlayerDamageBonus;
  f32 mPlayerArmourBonus;
  f32 mPlayerRaceDamageBonus;
  f32 mPlayerRaceArmourBonus;
  f32 mAlliedDamageBonus;
  f32 mAlliedArmourBonus;
  f32 mEnemyDamageBonus;
  f32 mEnemyArmourBonus;
};

#endif
