// Message telling a behaviour about an enemy.
// The behaviours' base handler hands its two words to the order.
#ifndef GAME_CENEMYNOTIFICATIONMESSAGE_H
#define GAME_CENEMYNOTIFICATIONMESSAGE_H

#include "game/gtypes.h"

class cOrderUnit;

class cEnemyNotificationMessage {
public:
    cEnemyNotificationMessage(cOrderUnit* target, int value) : mpTarget(target), mpEnemy(value) {}
    virtual void dispatch(void* queue);

  cOrderUnit* mpTarget;
  int mpEnemy;
};

#endif
